# GPIO budget — ESP32-P4-WIFI6-Touch-LCD-3.4C

Source of truth for which P4 pins are claimed, free, or reserved.
Derived from the vendor schematic
(`waveshare-reference/hardware/schematics/ESP32-P4-WIFI6-Touch-LCD-XC-Schematic.pdf`,
sheet 1 + the layout silkscreen), the BSP headers, and `sdkconfig`.
Update this table whenever a pin gets claimed.

## Claimed by the board / firmware — do not touch

| GPIO | Used by | Notes |
|---|---|---|
| 0, 1 | 32.768 kHz RTC crystal | |
| 6 | ESP32-C6 IO2 strap line | |
| 7, 8 | I2C (GT911 touch + ES8311/ES7210 codecs) | SDA=7, SCL=8; also on the header + J6 |
| 9–13 | I2S audio (codec + mics) | |
| **14–19** | **SDIO link to the ESP32-C6** | **This is BLE/WiFi. Touching these kills the radio.** |
| 23 | GT911 touch reset | |
| 26 | LCD backlight PWM | |
| 27 | LCD reset | |
| 33 | LCD TE (display block) | |
| 35 | BOOT strap + auto-download circuit | Header-exposed; leave alone |
| 37, 38 | UART0 console via CH343P (TXD/RXD) | The header's "RXD/TXD" holes |
| 39–44 | microSD slot | 4-bit SDMMC (CLK 43, CMD 44, D0-3 39-42) on **slot 0**. Used by the ride log (`CONFIG_VROD_RIDE_LOG`). The C6 radio (esp_hosted SDIO) is on slot 1 of the same controller; the mount stubs `host.init` to share it (see the Phase 2 plan ride-log section). |
| 45 | microSD power switch | SD IO power is via the P4 on-chip LDO (channel 4), per the vendor 05_sdmmc example. |
| 53 | Audio PA enable | |
| 54 | ESP32-C6 reset (esp_hosted) | |

## 40-pin header (J8) silkscreen legend

As printed on the board (two rows of 20):

```
GND 47 52 48 32 51 24 GND 50  2  3 3V3 28 20 21 GND 29 SCL SDA 3V3
 30 46 31 GND 34 GND 25 49 36 35 GND  4  5 GND 22 RXD TXD GND 5V  5V
```

## Claimed by the cluster (Phase 2+)

| GPIO | Used by | Where set |
|---|---|---|
| 20 | J1850 RX (divider node) | `CONFIG_VROD_J1850_RX_GPIO` |
| **22** | **RESERVED: fuel-level sender ADC (Phase 3)** | — |
| **24** | **J1850 TX** (Q1 gate via R3) | `CONFIG_VROD_J1850_TX_GPIO` (`main/Kconfig.projbuild:301` default 24, `sdkconfig:1353`); **on-bike validated 2026-07-24** |

GPIO 21 is the **GPS NMEA RX** again (`VROD_GPS_RX_GPIO`) — the optional NEO-6M
map-position module reads on it when `CONFIG_VROD_GPS_UART` is enabled (see
`gps-module.md`). Free / ADC-capable when that option is off.

Why 22 is reserved: P4 ADC1 channels sit on GPIO 16–23 *only*. 16–19
are SDIO, 23 is touch reset — with 20 on J1850 RX and 21 now free, GPIO
22 is kept for the fuel sender, the one analog signal in the plan;
nothing digital gets to squat on 22.
(Note: the 2009 VRSC sender is **ultrasonic** — powered, but with an
ohmic output emulating a resistive sender, so ADC remains the right
interface; calibration/temp-comp/motion-gating must be reimplemented.
Details in the roadmap's Phase 3 fuel-sender caveat.)

> **Resolved trap (July 2026):** linking `esp_adc` used to crash-loop
> this firmware before `app_main`. Root cause was ~2 KB of
> pre-scheduler internal-heap margin on rev<v3 silicon (the SRAM above
> 0x4ff3afc0 joins the heap late; esp_hosted's WiFi-sized SDIO queues
> ate the rest) — fixed by `CONFIG_ESP_HOSTED_SDIO_TX/RX_Q_SIZE=6` in
> `sdkconfig.defaults`. **Phase 3's fuel ADC is unblocked.** Full story
> + regression canary (`CONFIG_VROD_ADC_REPRO`) in the
> `ble-bringup-bisect.md` addendum; re-run the canary after
> IDF/toolchain bumps.

## Free on the header (Phase 3 discrete inputs, etc.)

2, 3, 4, 5, 25, 28, 29, 31, 32, 34, 36, 49, 50, 51
(21 is GPS RX again when the NEO-6M module is fitted).

**Removed from this pool:** GPIO 24 (J1850 TX, claimed above), and **30, 46, 47,
48, 52** — now bound to five discrete lanes in
`firmware/sdkconfig.onbike-discretes` (table below). GPIO 31 returns to the pool:
it was a candidate for the ignition lane, which is no longer being assigned a
digital pin (see below).

Still unallocated and worth keeping free: the **VSS pulse input** (IM pin 8) has
no pin and no path on the v4 board — see the unrouted-pins note below.

### Six discrete lanes — pin confirmation table

**Five lanes are ASSIGNED** in `firmware/sdkconfig.onbike-discretes`; the sixth
is not. J8 columns 1–4 are the tightest cluster of free holes on the header, so
the comb loom is short, and two GND holes (row A col 1, row B col 4) sit inside
the same block for the comb's GND pin.

**Assigned is not confirmed.** Each lane still needs a
`CONFIG_VROD_PIN_WIGGLE_GPIO` signature in the last column before its reading is
trusted — the test now verifies the **built loom**, not the choice of number.
The Kconfig defaults stay `-1` (not fitted); the on-bike profile is what binds
them. A compile-time `_Static_assert` in `discrete_inputs.c` re-checks every lane
against the claimed-pin tables above on each build, so a mistyped pin fails the
build instead of failing on the bike.

| Lane | Comb hole | IM pin | GPIO | J8 position | Wiggle-confirmed (date / initials) |
|---|---|---|---|---|---|
| turn L | (15,12) | 3 (Violet) | **47** | row A, col 2 | |
| turn R | (15,14) | 4 (Brown) | **52** | row A, col 3 | |
| high beam | (15,16) | 2 (White) | **48** | row A, col 4 | |
| neutral | (15,20) | 10 (Tan) | **30** | row B, col 1 | |
| oil | (15,22) | 9 (GN/Y) | **46** | row B, col 2 | |
| ignition | (15,24) | 6 (Grey) | **unassigned** | — | — (see below) |


**Why G6 (ignition) has no GPIO.** IM pin 6 is the board's own power feed under
split point S2, so the lane can only ever read "on" while the board is running —
it carries no information. The standing proposal is to repurpose the lane for the
**fuel-level sender (IM pin 11, Y/W)**, which has no path on the v4 board at all.
That **forces** the pin rather than freeing it: fuel is analog, and P4 ADC1
channels sit on **GPIO 16–23 only** (which is why 22 is reserved above) — so if
G6 becomes fuel, comb hole (15,24) must land on **GPIO 22** (J8 row B col 15),
not on anything from the columns 1–4 block. The earlier "31" candidate is
dropped. Blocked on a measurement nobody has taken:

    MEASURE: fuel sender resistance curve, empty -> full (ohms)

No divider values are proposed for it — there is no ohm range to size them
against. Direction and open question: `../../docs/phases/phase3-cluster.md`.

Kconfig: `CONFIG_VROD_DISCRETE_<LANE>_GPIO` under "Discrete inputs (12V lanes)".
Polarity is a separate per-lane option and is **not** part of this table — see
`CONFIG_VROD_DISCRETE_<LANE>_ACTIVE_LOW`.

### IM pins with no path on the v4 signal board

Three of the twelve IM connector pins have **no conductor on the v4 board** and
therefore no GPIO, whatever this table says:

| IM pin | Signal | Status |
|---|---|---|
| 8 | VSS (vehicle speed) | No path. See the contradiction below. |
| 11 | Fuel level (Y/W) | No path. Would need GPIO 22 (ADC) — see the G6 note above. |
| 12 | Accessories (O/W) | No path. A 12V accessory **power feed**, not a signal. |

`../../docs/reference/J1850-BUS.md` promises a P4 connection for pins 8 and 11,
which the board does not have. Pin 12 is unused there too.

> **⚠ Unresolved contradiction — do not silently pick a side.** `J1850-BUS.md`
> lists pin 8 as "→ GPIO input (pulse counter)", but speed is already decoded
> from the J1850 bus (`speed_raw`, divisor 188, locked Ride 2). If bus speed is
> sufficient, VSS needs no wire and the promise is stale; if VSS is wanted for
> redundancy or resolution, the board needs a conductor it does not have.
> **One of the two is wrong.** Flagged, not resolved.

## Physically confirming a pin

Enable the bench wiggle test, flash, and probe the header with a DMM:

```
idf.py menuconfig  ->  V-Rod cluster  ->  Bench pin-wiggle test GPIO
```

The chosen GPIO toggles 0V ↔ 3.3V every 2.5 s (slow enough for a DMM
to settle) and logs each transition to serial. The hole that swings is
your pin. Set it back to -1 afterwards — it's compiled out by default.
