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
| 24, 25 | USB data lines | On the header too. 24 is still J1850 TX on the perfboard; rev A moves it to 50 |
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
| **22** | **Fuel-level sender ADC (Phase 3)** — lane confirmed 2026-08-05 | — |
| **24** | **J1850 TX** (Q1 gate via R3) | `CONFIG_VROD_J1850_TX_GPIO` (`main/Kconfig.projbuild:301` default 24, `sdkconfig:1353`); **on-bike validated 2026-07-24** |

GPIO 21 is the **GPS NMEA RX** again (`VROD_GPS_RX_GPIO`) — the optional NEO-6M
map-position module reads on it when `CONFIG_VROD_GPS_UART` is enabled (see
`gps-module.md`). Free / ADC-capable when that option is off.

Why 22 is the fuel pin: P4 ADC1 channels sit on GPIO 16–23 *only*. 16–19
are SDIO, 23 is touch reset — with 20 on J1850 RX and 21 now free, GPIO
22 is the only remaining analog-capable hole, and fuel is the one analog
signal in the plan; nothing digital gets to squat on 22.

Fuel is confirmed analog, not a bus message: on 2026-08-05 IM pin 11 read
1.4258 V in key position ACC while the J1850 bus was silent (0.0013 V mean) and
the stock gauge still read correctly. See
`captures/SESSION-2026-08-05-im-survey.md` §2e.

The level is **ratiometric to IM pin 12**, not absolute: 1.376 V engine stopped
versus 1.575 V running on an unchanged tank. Over five points the ratio to IM-12
holds to 0.69 %, against a reported 2.40 % when referenced to IM-1. Firmware must therefore
compute `level = f(V_IM11 / V_IM12)`, which means the supply rail has to be
measured too — otherwise the gauge moves on throttle.

(Note: the 2009 VRSC sender is **ultrasonic** — powered, but with an
active analog output; ADC remains the planned
interface; calibration/temp-comp/motion-gating must be reimplemented.
Details in the roadmap's Phase 3 fuel-sender caveat.)

> **Resolved trap (July 2026):** linking `esp_adc` used to crash-loop
> this firmware before `app_main`. Root cause was ~2 KB of
> pre-scheduler internal-heap margin on rev<v3 silicon (the SRAM above
> 0x4ff3afc0 joins the heap late; esp_hosted's WiFi-sized SDIO queues
> ate the rest) — fixed by `CONFIG_ESP_HOSTED_HOST_SDIO_TX/RX_Q_SIZE=6` in
> `sdkconfig.defaults`. **Phase 3's fuel ADC is unblocked.** Full story
> + regression canary (`CONFIG_VROD_ADC_REPRO`) in the
> `ble-bringup-bisect.md` addendum; re-run the canary after
> IDF/toolchain bumps.

## Carrier PCB rev A (ordered 2026-12-26) — firmware not adapted yet

The tables in this file describe today's firmware and the perfboard. Rev A:

| GPIO | Rev A use | Today |
|---|---|---|
| 32 / 52 / 51 | turn L / turn R / high beam | 47 / 52 / 48 |
| 30 / 49 | neutral / oil | 30 / 46 |
| 31 / 2 / 3 | key on / accessory (IM-12) / spare (IM-8) | free |
| 20 / **50** | J1850 RX / **TX** | 20 / 24 |
| 22 / 21 | fuel ADC / battery ADC | 22 reserved / GPS RX |
| 28 / 29 | serial or GPS, in / out | free |

**Avoid 46, 47 and 48 for inputs.** GPIO39-48 are powered from VDD_IO_5, which
this board feeds from the chip's LDO4 only while the SD card is mounted: no card,
no input. **24 and 25** are the display board's USB data lines. Source:
[`../../hardware/pcb/rev-a/README.md`](../../hardware/pcb/rev-a/README.md).

## Free on the header (Phase 3 discrete inputs, etc.)

2, 3, 4, 5, 28, 29, 31, 32, 34, 36, 49, 50, 51
(21 is GPS RX again when the NEO-6M module is fitted).

**Removed from this pool:** GPIO 24 (J1850 TX, claimed above), and **30, 46, 47,
48, 52** — now bound to five discrete lanes in
`firmware/sdkconfig.onbike-discretes` (table below). GPIO 31 returns to the pool:
it was a candidate for the ignition lane, which is no longer being assigned a
digital pin (see below).

~~Still unallocated and worth keeping free: the **VSS pulse input** (IM pin 8)~~
**The VSS pulse input reservation is CANCELLED (2026-09-12).** IM pin 8's 3-pin
sub-connector is physically present on this motorcycle but **blanked with a red
plug and carries no wires**, so there is no speed pulse to read at the
instrument connector at any price. Nothing needs to be kept free for it. See
the unrouted-pins note below.

### Six discrete lanes — pin confirmation table

**Five lanes are BOUND** in `firmware/sdkconfig.onbike-discretes`; the sixth has
a decided GPIO (22) but no Kconfig binding and no front end yet. J8 columns 1–4 are the tightest cluster of free holes on the header, so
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
| fuel (analog) | (15,24) | 11 (Y/W) | **22** | row B, col 15 | — front end not sized yet, see below |


**Why the sixth lane is fuel and not ignition (decided 2026-08-05).**
IM pin 6 (Grey, ignition) is alive on this bike — 0 V in OFF and ACC,
12.28–12.56 V in ON, 13.93 V at idle. An earlier note in this repo claimed the
Grey wire was absent; that was a bad probe T-tap and is **withdrawn**. A second
earlier claim — that pin 6 is the board's own power feed under split point S2 and
therefore always reads "on" — is also **not** the reason the lane is free.

The real reason: pin 6's only job would be to distinguish key position **ACC**
from **ON**, and the J1850 bus already does that with no wire at all. Measured
2026-08-05: bus mean 0.0013 V in ACC versus 0.4472 V in ON — three orders of
magnitude apart. So the ignition lane carries no information the firmware cannot
already get, **and this holds regardless of which IM pin the board is powered
from.**

That frees comb hole (15,24) for the **fuel-level sender (IM pin 11, Y/W)**,
which has no path on the v4 board at all. The repurpose **forces** the pin rather
than freeing it: fuel is analog, and P4 ADC1 channels sit on **GPIO 16–23 only**
— so (15,24) must land on **GPIO 22** (J8 row B col 15), not on anything from the
columns 1–4 block. The earlier "31" candidate is dropped.

The lane is decided; the **front end is not**. The measurement that used to
block it is **void, not outstanding**:

    ~~MEASURE: fuel sender resistance curve, empty -> full (ohms)~~

**There is no resistance curve.** Measured 2026-08-17 with the cluster
unplugged: IM-11 ↔ IM-5 reads **5.895 kΩ at ~1/8 tank and 5.9 kΩ at full**,
unchanged at those two levels. **Correction 2026-09-13:** the restored primary
records lead reversal only at ~1/8, explicitly not at full; the earlier symmetry
claim covered too much.
**The sender is an active module that drives IM-11 itself** — cluster
unplugged, key ON, full tank **0.6866 V**; cluster plugged **0.8540 V**.

Two claims in the old wording are withdrawn with it. The 1.4 V is **not**
equally consistent with a resistive sender pulled up inside the cluster. And
the "pattern already proven for IM pins 9 and 10" is one pin, not two:
measured 2026-09-12, **IM-10 is driven by the harness** at ~11 Ω of source
impedance, and only **IM-9** has its pull-up inside the cluster.

Divider values are still not proposed — but for the opposite reason. It is not
that the range is unknown; it is that a divider of this geometry is the wrong
part. **Correction 2026-09-13:** powered source impedance is unmeasured; the
off-state ~5.9 kΩ is not that impedance. `VERIFY:` loading/error budget; do not
connect a 12.7 kΩ (or 14.7 kΩ) discrete lane. Fuel needs its **own
high-impedance front end**: divider or unity-gain buffer, RC corner ~10 Hz,
mandatory 3V3 clamp, firmware ~1 s moving average, continuous ADC ≥ ~1 kHz,
filter first and ratio second. Direction:
`../../docs/phases/phase3-cluster.md` Stage 2.

Kconfig: `CONFIG_VROD_DISCRETE_<LANE>_GPIO` under "Discrete inputs (12V lanes)".
Polarity is a separate per-lane option and is **not** part of this table — see
`CONFIG_VROD_DISCRETE_<LANE>_ACTIVE_LOW`.

### IM pins with no path on the v4 signal board

Three of the twelve IM connector pins have **no conductor on the v4 board** and
therefore no GPIO, whatever this table says:

| IM pin | Signal | Status |
|---|---|---|
| 8 | VSS (vehicle speed) | **No path, and none possible** — the sub-connector is blanked with a red plug, no wires (inspected 2026-09-12). |
| 11 | Fuel level (Y/W) | No path yet. **Lane decided** — GPIO 22 via comb hole (15,24); front end unsized. The sender is an **active module**, not a rheostat (2026-08-17), so the front end must be high-impedance — the 10k/2k7 discrete divider would load it. |
| 12 | Accessories (O/W) | No path. A 12V **power feed**, not a signal — and the pin the OEM cluster actually runs on (measured 2026-08-05). Candidate supply tap, see `../../docs/schematics/j1850_signal_board.md`. |

`../../docs/reference/J1850-BUS.md` now withdraws the pin-8 pulse connection.
Fuel still needs its own front end; pin 12 has no ADC path.

> **Contradiction RESOLVED 2026-09-12 — by inspection, not by argument.**
> `J1850-BUS.md` previously listed pin 8 as "→ GPIO input (pulse counter)". That promise is
> not merely stale, it is **impossible on this motorcycle**: the pin-8
> sub-connector is blanked and has no wires in it. The redundancy option does
> not exist either — there is nothing at this connector to be redundant with.
>
> Speed therefore comes from the **J1850 bus** (`speed_raw`, divisor 188,
> locked Ride 2), which already works, and the GPS module
> ([`reference/gps-module.md`](reference/gps-module.md)) stays **optional**
> rather than becoming the fallback.
>
> **Done:** the pin-8 line in `../../docs/reference/J1850-BUS.md` is corrected.

## Physically confirming a pin

Enable the bench wiggle test, flash, and probe the header with a DMM:

```
idf.py menuconfig  ->  V-Rod cluster  ->  Bench pin-wiggle test GPIO
```

The chosen GPIO toggles 0V ↔ 3.3V every 2.5 s (slow enough for a DMM
to settle) and logs each transition to serial. The hole that swings is
your pin. Set it back to -1 afterwards — it's compiled out by default.
