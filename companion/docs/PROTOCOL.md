# Companion ↔ cluster BLE protocol

The wire format between the Zeppl Android app and the cluster firmware. The
firmware side is the **ground truth** — `firmware/main/connectivity/phone/phone_protocol.c`
(inbound) and `telemetry_codec.c` (outbound) — with host tests
(`test_phone_protocol.c`, `test_telemetry_codec.c`) as the canonical fixtures.
The Kotlin side (`ble/Protocol.kt`, `ble/TelemetryCodec.kt`) mirrors them
byte-for-byte and `ProtocolTest.kt` / `TelemetryCodecTest.kt` cross-check the
same shapes. **Touch one side, touch both, re-run both suites.**

## GATT

The cluster advertises as `Zeppl` and exposes the **Nordic UART Service** layout
(borrowed so generic BLE explorers label the characteristics "RX/TX" for free —
the payload bytes are our own):

| Role | UUID | Direction |
|---|---|---|
| Service | `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` | — |
| RX (write) | `6E400002-…` | **phone → cluster** |
| TX (notify) | `6E400003-…` | **cluster → phone** |

Pairing is **LE Secure Connections** with numeric-comparison bonding; the
foreground service holds the link and re-arms `connectGatt(autoConnect=true)` on
loss (see [ARCHITECTURE.md](ARCHITECTURE.md)).

## Framing

Every message is a TLV frame:

```
u8  type
u16 payload_len   (little-endian)
u8  payload[payload_len]
```

Strings are UTF-8, truncated to the cluster's fixed buffers on the *sender* side
so the receiver never sees padded/undelimited bytes:
`NOTIF_SENDER_MAX = 48`, `NOTIF_MSG_MAX = 128`, `MEDIA_FIELD_MAX = 48`.

## Phone → cluster (RX characteristic)

`type` values mirror `phone_event_type_t`:

| Type | Name | Payload |
|---|---|---|
| `0x01` | NOTIF | id (u32) + kind (u8: call/sms/app) + iconId (u8) + sender + message |
| `0x02` | NOTIF_DISMISS | id (u32) |
| `0x03` | MEDIA | state (u8: stopped/paused/playing) + title + artist |
| `0x04` | CONFIG | cluster config write-back (e.g. speed divisor) → NVS |
| `0x05` | ICON | app-icon bitmap: **48×48 RGB565, opaque** (`ICON_BYTES = 4608`), keyed by iconId; NOTIF then references the cached icon |
| `0x06` | CALL_ACTIVE | in-call state |
| `0x07` | CALL_END | call ended |
| `0x08` | LOCATION | phone GPS fix: lat (i32, 1e-7 deg) + lon (i32) + heading (u16, 0.01 deg; `0xFFFF` = stationary/unknown) + speed (u16, cm/s; absent from older apps) |
| `0x0A` | LINK_TEST | op (u8: 1 start, 2 data, 3 end) + filler on data; Developer-screen speed test |
| `0x0B` | MAP_TILE | zoom (u8) + x (u32) + y (u32) + total (u16) + offset (u16) + up to 200 bytes of the tile; see [Map tiles](#map-tiles) |
| `0x0C` | NAV_ROUTE | id (u8) + total (u16) + offset (u16) + x (u32) + y (u32) + n x (dx (i16) + dy (i16)); see [Navigation](#navigation) |
| `0x0D` | NAV_GUIDANCE | state (u8) + maneuver (u8) + exit (u8) + route id (u8) + points passed (u16) + metres to the turn (u32) + metres left (u32) + seconds left (u32) + arrival (u16, minutes of the day) + street (u8 length + UTF-8) |

## Cluster → phone (TX characteristic)

**Telemetry frame** — `type = 0x40`, payload 34 bytes (frame length 37),
mirroring the `vehicle_data_t` fields the cluster streams at ~4 Hz:

```
speedRaw, speedMph, rpm, gear, engineTempC(signed), fuelLevel, lamps,
odometerM, trip1M, trip2M, trip1FuelTicks, trip2FuelTicks,
clockHours, clockMinutes, status
```

- **lamps** — bitfield of the warning lamps (mirror `TELEMETRY_LAMP_*`).
- **status** — bitfield: `MAP_SUPPORTED` (bit0), `LAYOUT_MAP` (bit1),
  `MAP_AVAILABLE` (bit2).
- u16/u32 wire fields widen to Kotlin `Int`/`Long` to preserve the unsigned
  range; `engineTempC` stays signed.

**Commands** — cluster-issued commands (the rider acting on the gauge) come back
over the same notify characteristic and are dispatched by `ble/CommandHandler`
into Android `TelecomManager` (call accept / reject / end) and media transport
(prev / play / pause / next), plus notification dismiss.

**Raw-sniff frame** — `type = 0x50`, payload = `u32 LE t_ms` + verbatim J1850
bytes (header + payload + CRC). Streamed by the cluster's capture build
(`CONFIG_VROD_J1850_RAW_SNIFF`) for the multi-V-Rod adaptive layer's guided
capture; decoded by `ble/RawFrameCodec` (mirrors the firmware
`raw_sniff_encode`). High-rate — a capture-mode concern, not the normal stream.
See [`../../docs/multi-vrod-adaptive-layer.md`](../../docs/multi-vrod-adaptive-layer.md).

**Link-test result** — `type = 0x42`, payload = `u16 packets` + `u32 bytes` +
`u32 elapsed_ms`, sent once after LINK_TEST `end`. Counted on the cluster, so it
covers the whole path; `bytes` excludes the first packet, which only starts the
clock. Mirrors `firmware/main/connectivity/phone/link_test.h`.

## Map tiles

With `CONFIG_VROD_MAP_PHONE` the cluster holds no map of its own. It asks for the
tiles it lacks around the rider, nearest first:

**Map request** - `type = 0x43`, payload = `u8 zoom` (16) + `u8 count` (1-16) +
`count` x (`u32 x` + `u32 y`), in the usual web-map tile numbering.

The phone answers with MAP_TILE chunks, each tile's in order. The cluster drops a
tile with a gap and asks again after 3 s without a new tile, so the phone simply
skips what it can't get. Chunks wait in a second queue that only moves while
nothing else is waiting: a call never queues behind the map.

A tile is the `ZMT0` format of [`tools/maptiles`](../../tools/maptiles/README.md),
at most 32 KB. Lines and areas reach up to 128 units past its 0-4096 square, so that
a road along the border is whole on both sides. Mirrors: `firmware/main/display/map/map_tile_msg.h`,
`map/MapTileCodec.kt`.

## Navigation

The phone finds the route and follows it; the cluster only draws what it is told.

- **NAV_ROUTE** carries a line of up to 2048 points in chunks, in order. A point is
  `tile * 4096 + position in the tile` at zoom 16, each chunk's first in full and the
  rest as steps from the one before. A route too long for that goes out as the stretch
  ahead, and the next stretch, under a new id, when less than 3 km of it is left.
- **NAV_GUIDANCE** follows every position. It names the route it is about, and is
  ignored for the line until that route is complete. State: 0 off, 1 on, 2 finding a new
  route, 3 arrived. Without the phone the last guidance stays for 30 s.

While the rider is on the route, LOCATION is the position moved onto it, with the
route's direction as the heading.

Mirrors: `firmware/main/display/map/nav_msg.h`, `nav/NavCodec.kt`.

## Calibration collectors

Two collectors ride on top of the telemetry stream (they don't add wire types —
they sample `speedRaw` / fuel ticks from the frames):

- `ble/SpeedCalCollector` → `cal/SpeedCalibrator` (pairs `speedRaw` with phone
  GPS speed to solve the divisor, written back as a `CONFIG` message).
- `ble/RideCollector` / `RideRecorder` → fuel + distance windows for
  `cal/FuelEconomy`.

See [CALIBRATION.md](CALIBRATION.md).
