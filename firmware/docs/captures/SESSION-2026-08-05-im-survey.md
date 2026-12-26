# IM connector survey — 2026-08-05

Bench-free survey of the instrument-module (IM) connector on the bike, taken with
the cluster still plugged in unless noted. Purpose: settle what each conductor
actually does before the discrete divider board is wired to it.

**Instrument:** FNIRSI 2C53T, DCV mode, 4.5 digits / 20000 counts, true RMS.
DC accuracy +-(0.5 % + 3 counts) ~ +-65 mV at 12 V. Permanent MAX / MEAN / MIN
readout. No frequency mode.

**Reference:** all voltages are measured against **IM pin 5 (BK/GN, module
ground)**, not against the battery negative post. Differences between IM pins
taken in the same sitting are far more trustworthy than the absolute numbers,
because the +-65 mV absolute error is common-mode and cancels.

**Key positions:** this bike has a three-position switch, **ACC - OFF - ON**.
ACC was discovered during this session and was not in the previous model of the
harness.

---

## 1. Supply candidates

| Key state | IM-1 (R/O, constant) | IM-6 (Grey, ignition) | IM-12 (O/W, accessories) | Stock cluster |
|---|---|---|---|---|
| OFF | 12.805 V | 0 V | 0 V | dead |
| ACC | 12.780 V | 0 V | 12.774 V | partially alive: fuel, backlight, clock |
| ACC (second sitting) | 12.980 V | 0 V | 12.950 V | same |
| ON, engine stopped | 12.436 V | 12.280 V | 12.450 V | fully alive |
| ON, engine stopped (other sitting) | - | 12.561 V | - | - |
| Engine idling | 14.108 V | 13.932 V | 14.077 V | fully alive |

Same-sitting differences (these are the meaningful numbers):

| Sitting | IM-12 - IM-1 | IM-6 - IM-1 | IM-6 - IM-12 |
|---|---|---|---|
| ACC #1 | -6 mV | (IM-6 dead) | - |
| ACC #2 | -30 mV | (IM-6 dead) | - |
| ON, engine stopped | +14 mV | - | -170 mV |
| Idle | -31 mV | -176 mV | -145 mV |

IM-12 tracks IM-1 to within a few tens of mV in every state. IM-6 sits
145-176 mV below both whenever it is alive. That gap cannot be I*R drop caused
by the meter, because a megohm-input voltmeter draws no meaningful current — so
it reflects a different feed point, a series semiconductor, or a more heavily
loaded branch upstream.

> Note: an earlier sitting recorded IM-6 as 0 V in every key position. That was a
> bad T-tap on the probe, not a dead conductor. The conclusion drawn from it
> ("the Grey wire is absent on this bike") is **cancelled**. IM-6 is alive and
> behaves exactly as an ignition-switched feed should.

## 2. Signal pins

### 2a. High beam (IM-2, White)

| Condition | IM-2 | Reference, same moment |
|---|---|---|
| Low beam only (high beam off) | 0.0423 V | - |
| High beam on | 11.880 V | IM-12 = 12.450 V, IM-6 = 12.280 V |

Clean two-level signal. The 0.0423 V rest level is leakage, not a dim running
mode. High beam ON sits ~570 mV below IM-12 at the same instant, consistent with
the lamp circuit rather than a direct tap.

### 2b. Turn signals (IM-3 Violet left, IM-4 Brown right)

| Condition | MAX | MEAN | MIN | MEAN/MAX |
|---|---|---|---|---|
| Engine off, left off | 0.0028 V | - | - | - |
| Engine off, left on | 12.332 V | 6.1660 V | 0 V | 0.50000 |
| Engine off, right off | 0.0028 V | - | - | - |
| Engine off, right on | 12.415 V | 6.2075 V | 0 V | 0.50000 |
| Engine off, hazard (probed on left) | 12.312 V | 6.1441 V | 0 V | 0.49903 |
| Engine on, left off | 0 V | - | - | - |
| Engine on, left on | 14.182 V | 7.0580 V | 0 V | 0.49768 |
| Engine on, right on | 14.182 V | 7.0580 V | 0 V | 0.49768 |
| Engine on, hazard (probed on left) | 14.182 V | 7.0580 V | 0 V | 0.49768 |

Conclusions:

1. **No running-light mode.** The off level is 0-0.0028 V, i.e. the lane is a
   clean logic signal, not a dimmed lamp.
2. **No PWM inside the flash.** MEAN/MAX lands on 0.5000 four times
   independently. A PWM-dimmed lamp would drag MEAN well below half of MAX. The
   flasher is electronic and produces clean DC at 50 % duty.
3. **The lane never exceeds the supply.** MAX equals the IM-12 level of the same
   sitting within meter error, so no boost or inductive DC offset is present at
   DC-average level. The inductive turn-off spike is still unmeasured — it needs
   a scope, not a DMM.
4. **Hazard drives both lanes together**, at the same amplitude and duty as a
   single indicator.

### 2c. Hazard at key OFF (important for board safety)

Hazard can be left switched on and the key turned to OFF; the flashers keep
running. In that state the stock cluster stays completely dark, but its turn
arrows still blink. Therefore the arrows are lamps wired directly between
IM-3 / IM-4 and ground, and the cluster itself is unpowered — the mirror image
of the oil / neutral pattern, where a cluster lamp acts as a pull-up to +12 V.

Consequence for the Zeppl board: **IM-3 and IM-4 can be at ~12 V while the board
has no supply at all.** See section 3d.

### 2d. J1850 bus (IM-7, LGN/V)

| Key state | IM-7 |
|---|---|
| ACC | 0.0013 V (MEAN) |
| ON | 0.4472 V (MEAN) |

Three orders of magnitude apart. **Bus activity alone distinguishes ACC from ON**
with no additional wire.

### 2e. Fuel sender (IM-11, Y/W)

| Condition | IM-11 | IM-12 same moment | IM-11 / IM-12 |
|---|---|---|---|
| ACC | 1.4258 V | 12.950 V | 0.11010 |
| (four further points from earlier sittings) | - | - | 0.11063, 0.11040, 0.11086, 0.11011 |

Mean ratio to IM-12 = **0.11042**, peak-to-peak spread **0.69 %** over five points.
**Recomputed 2026-09-13:** `(0.11086−0.11010)/0.11042×100 = 0.688281%`;
0.69% is the rounded calculated spread, not 0.68%.
Referenced to IM-1 instead, the same five points reportedly spread **2.40 %**.
`VERIFY:` the four earlier voltage pairs and the IM-1 ratio series are not
listed here, so that comparison cannot be independently recomputed.

The signal is live in ACC while the bus is silent and the stock gauge reads
correctly, so **fuel level arrives as an analog level, not over J1850.**

The absolute level moves with the supply: 1.376 V with the engine stopped versus
1.575 V running, tank unchanged. Firmware must therefore compute
`level = f(V_IM11 / V_IM12)` and not `f(V_IM11)`, or the gauge will move on
throttle.

### 2f. Oil pressure and neutral (IM-9 GN/Y, IM-10 TN)

Both read 0 V in ACC. The earlier inference that both pull-ups live in the
cluster is withdrawn: September 12 measured neutral driven with the cluster
out; only oil is inferred to need the replacement cluster's pull-up.

---

## 3. CALCULATED arithmetic through the proposed option-B divider

Breadboard candidate measured 2026-08-02; not installed on the signal board.
Proposed option B, per lane: `Ra` to node, `Rb` node to ground,
`D_p` node to 3V3, `D_n` GND to node, one `R_bleed` per board.

Measured components: Ra = 9.792 kOhm, Rb = 4.572 kOhm, ratio **0.318296**.
Rail: 3.327 V (P4). 1N5819 forward fit `V_F[mV] = 62.38*log10(I[mA]) + 184.32`,
valid 0.1-1.0 mA only. ESP32-P4 limits: ABS_MAX 3.600 V, VIH 2.475 V,
VIL 0.825 V.

### 3a. Highs — every measured high clamps, with margin

| Source | V_in | Node | I through D_p | Margin to 3.600 V |
|---|---|---|---|---|
| High beam on | 11.880 V | 3.4506 V | 0.106 mA | +149 mV |
| Turn L max, engine off | 12.332 V | 3.4598 V | 0.149 mA | +140 mV |
| Turn R max, engine off | 12.415 V | 3.4612 V | 0.157 mA | +139 mV |
| Hazard max, engine off | 12.312 V | 3.4595 V | 0.147 mA | +141 mV |
| Turn max, engine on | 14.182 V | 3.4814 V | 0.331 mA | +119 mV |
| IM-6 idle | 13.932 V | 3.4793 V | 0.306 mA | +121 mV |
| IM-1 idle | 14.108 V | 3.4808 V | 0.324 mA | +119 mV |

All are well above VIH = 2.475 V and all stay under ABS_MAX with at least
119 mV to spare. Clamp current stays inside the 0.1-1.0 mA validity window of
the diode fit in every case.

### 3b. Lows — every measured low is a solid logic zero

| Source | V_in | Node | VIL = 0.825 V |
|---|---|---|---|
| Turn lane off | 0.0028 V | 0.0009 V | pass |
| High beam off | 0.0423 V | 0.0135 V | pass |

### 3c. Fuel through the standard divider is wasteful

| Condition | V_in | Node via standard divider | Share of 3.3 V scale |
|---|---|---|---|
| Engine stopped | 1.376 V | 0.4380 V | 13.3 % |
| ACC | 1.4258 V | 0.4538 V | 13.8 % |
| Running | 1.575 V | 0.5013 V | 15.2 % |

These three same-tank operating points occupy ~13–15 % of a nominal 3.3 V scale;
they do not establish the whole fuel range. `VERIFY:` sender loading and ADC range. A dedicated
front end would use 41-48 % instead. **This is a proposal, not a decision** —
see the open item in section 5.

### 3d. Back-feed with the board unpowered, hazard on

Current path: IM-3 -> Ra -> D_p -> dead 3V3 rail -> R_bleed -> GND.

| R_bleed | Lanes driven | Resulting 3V3 rail |
|---|---|---|
| 470 Ohm | 2 (hazard) | 0.867 V |
| 470 Ohm | 1 (single indicator) | 0.490 V |
| 200 Ohm | 2 (hazard) | 0.425 V |
| 200 Ohm | 1 | 0.225 V |

The bleeder is **mandatory**, not optional: without it the rail floats up to the
clamp voltage and partially powers the P4 through its protection structures. The
numbers are also a concrete argument for 200 Ohm over 470 Ohm.

---

## 4. Conclusions

1. **IM-6 is alive** and is a normal ignition-switched feed: 0 V in OFF and ACC,
   12.28-12.56 V in ON, 13.93 V at idle. The earlier "no Grey wire" finding is
   withdrawn — it was a probe fault.
2. **IM-12 is what the OEM instrument runs on.** In ACC, IM-6 is dead, IM-12 is
   at 12.95 V, and the stock cluster is partially alive. IM-12 also regulates
   better: it tracks IM-1 within 6-31 mV, where IM-6 sits 145-176 mV low.
3. **IM-6 does not need a GPIO.** Its only job would be to tell ACC from ON, and
   J1850 bus activity already does that (0.0013 V versus 0.4472 V). This holds
   regardless of which pin the board is powered from.
4. **The freed sixth divider lane goes to fuel** on GPIO 22 (P4 ADC1 covers
   GPIO 16-23 only).
5. **Fuel is analog and ratiometric to IM-12**, not a bus message. Firmware must
   normalise by the measured IM-12 voltage.
6. **Turn lanes carry clean 50 %-duty DC**, no PWM, no running-light level.
7. **Hazard survives key OFF**, so the divider inputs can be hot while the board
   is dead. The bleeder resistor is therefore a safety component.
8. **All measured levels are safe through the candidate divider**, with >=119 mV
   of headroom to ABS_MAX at the worst case (14.18 V).
9. **Turn the hazard off before unplugging the connector**, and note that the
   harness-side connector carries permanent +12 V on IM-1 at all times.

---

## 5. Open items — reviewed and closed out 2026-09-12

Most of this list is answered. It is kept rather than deleted so the original
uncertainty and what resolved it stay visible.

### Closed

- ~~`MEASURE:` fuel sender resistance curve, empty -> full (ohms).~~ **VOID
  2026-08-17 — there is no curve.** With the cluster unplugged IM-11 ↔ IM-5
  reads **5.895 kΩ at ~1/8 tank and 5.9 kΩ at full**. **Correction 2026-09-13:**
  restored August 17 §2.1 records reversed leads only at ~1/8, not full; the
  earlier symmetry claim overstated the test. The sender is an **active module** that drives
  IM-11 itself (cluster off, key ON, full tank **0.6866 V**; cluster on
  **0.8540 V**). The reading of 1.4 V as "equally consistent with a resistive
  sender pulled up inside the stock cluster" is **withdrawn**.
- ~~`MEASURE:` DC versus low-duty PWM on IM-11.~~ **ANSWERED 2026-08-17.**
  Neither: the line carries a DC level with a **~20.2 kHz carrier** riding on
  it, amplitude-modulated by an engine-speed-proportional source. It is not
  duty-coded, so there is no PWM to decode — but the carrier is why the front
  end needs an RC corner and the firmware needs averaging.
- ~~`MEASURE:` inductive turn-off spike on IM-3 / IM-4, with persistence.~~
  **ANSWERED 2026-09-12 — none found.** No excursion above **+16 V** or below
  **−5 V** over ~20 switching cycles on either line. Persistence turned out not
  to exist on the 2C53T at all; the method that replaced it was **Normal**
  trigger (the flasher re-arms it ~1.3 times a second) plus a **control pass at
  +6 V** proving the channel was live — without that control, "the screen never
  updated" would have been worthless.
- ~~`MEASURE:` P4 power-on-reset threshold and board quiescent 3V3 sink —
  decides R_bleed 470 Ω versus 200 Ω.~~ **DECIDED 2026-08-05.** Conduction
  onset measured at **1.6 V**; with a **200 Ω** bleeder the back-fed rail sits
  at **0.44 V** with two lanes live. Record in
  `../../../docs/schematics/j1850_signal_board.md` ("DECIDED 2026-08-05").
- ~~`MEASURE:` where the IM-9 / IM-10 pull-up physically lives.~~ **ANSWERED
  2026-09-12, and the two pins differ.** **IM-10 is driven by the harness** —
  loading it with 9.822 kΩ moved it 13 mV, i.e. a source impedance of ~11 Ω.
  **IM-9 is not driven at all**: with the cluster unplugged and the engine
  running it floats, and a 9.822 kΩ pull-up takes it to the full charging rail.
  **The oil pull-up lived inside the stock cluster and our board must supply
  it.** This was the one real schematic change the whole B2 block found.
- ~~`VERIFY:` whether the IM-8 VSS sub-connector physically exists on this
  bike.~~ **ANSWERED 2026-09-12 — it exists and is EMPTY.** The 3-pin housing
  is present but **blanked with a red plug, no wires**. There is no speed pulse
  at this connector at any price; speed comes from the bus (`speed_raw`,
  divisor 188).

### Still open, and neither gates assembly

- `MEASURE:` cranking dip on IM-1 / IM-12. **Demoted.** A cranking dropout on
  the discrete lanes is an accepted behaviour, not a fault, and our own board
  will log the rail through a start the first time it runs. No bench or bike
  work is planned for it.
- `VERIFY:` 2C53T DCV input impedance (absent from the manual in all four
  languages). **Demoted** — the on-bike measurement programme is closed
  (2026-09-12), so this now only affects how old readings are re-interpreted.
- `VERIFY:` fuse rating and shared load on the accessory circuit, from the
  service manual. **Conditional** — it only matters if the board's feed is ever
  moved to IM-12. It is on IM-6 and staying there.

---

## 6. Method notes

- **Battery drift is larger than the differences being measured.** In one sitting
  IM-12 read 12.450 V while IM-1 read 12.436 V, i.e. accessories apparently above
  the constant feed — impossible. It is sag between two sequential readings, not
  meter error. Fix: read 1 -> 6 -> 12, then immediately 12 -> 6 -> 1, and average
  each pin. Linear drift cancels. Mandatory for any difference under ~50 mV.
- **Absolute accuracy is +-65 mV; relative accuracy inside one sitting is far
  better.** Never compare numbers across sittings when the difference matters.
- **A zero is not proof of a dead wire.** Five consecutive 0 V readings on IM-6
  came from a bad T-tap. Continuity-check the tap before declaring a conductor
  absent.
