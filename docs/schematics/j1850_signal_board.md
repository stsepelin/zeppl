# Signal board v4 — perfboard build (18x24 pad-per-hole, bike build)

> ## DECIDED 2026-12-25 — optocoupler inputs; divider lanes stay unconnected
>
> **Same day, later: the ready-made modules are dropped.** The owner chose to go
> straight to a factory-assembled custom PCB (rev A). The lane mapping and the
> reasoning below carry over to it; the DFR0911 part itself does not.
> **Ordered 2026-12-26:** [`../../hardware/pcb/rev-a/`](../../hardware/pcb/rev-a/README.md).
> Three GPIOs in the table changed there: turn L 32, beam 51, oil 49.
>
> Owner delegated the design decisions and asked for the safest build for
> someone new to electronics. **NOT BOUGHT, NOT BUILT.** Everything below about
> options A/B, D_p/D_n, R_BLEED, Rpu and the 3V3 conductor is history, not build
> instructions.
>
> The five discretes go through two DFRobot
> [DFR0911](https://wiki.dfrobot.com/dfr0911/) 4-channel 12 V → 3.3 V modules.
> This board keeps only its transceiver and 12 V transit roles.
>
> | Lane | IM pin | Module + | Module − | GPIO |
> |---|---|---|---|---|
> | turn L | 3 | A 1+ | GND | 47 |
> | turn R | 4 | A 2+ | GND | 52 |
> | high beam | 2 | A 3+ | GND | 48 |
> | neutral | 10 | A 4+ | GND | 30 |
> | oil | 9 | B 1+ = fused +12 V | B 1− = IM 9 | 46 |
>
> - **Why:** no conductor joins a 12 V lane to a P4 pin, so the VIH margin, the
>   3.6 V maximum and the dark-board back-feed stop being design problems, and no
>   divider rework is needed. The oil channel is its own pull-up, like the stock lamp.
> - **470 Ω 1 W in each lane at the harness end** limits a chafed-wire short to
>   about 31 mA at 14.5 V (calculated, 0.45 W).
> - `MEASURE:` module output at 9 / 11 / 14.5 V in with 470 Ω in series, and its
>   off level. The vendor page gives no input threshold or resistor value.
> - **Fuel is in scope for the custom PCB rev A:** 100k / 100k divider, 330 nF,
>   input protection. `MEASURE:` settling time after key-on and the
>   cluster-removed calibration, both from ride logs; neither changes the circuit.
> - **Deferred:** RX R2 on this board.

Soldering map and check-out procedure for the **full bike signal board**: the
J1850 transceiver (RX bare divider + high-side TX) **plus the six 12V discrete
dividers**, all landing on one P4 comb. Top / component-side view. Coordinates
are **(column, row)**, col 1 at the left, row 1 at the top.

Layout image: `j1850_signal_board.svg` (regenerate: `python3
j1850_signal_board.py`, needs matplotlib — this drawing is NOT schemdraw).
Electrical source of truth stays `j1850_rx.py` / `j1850_tx.py` /
`discrete_divider.py`; this file only fixes the physical placement and the
check-out.

Board: 18 columns x 24 rows at 2.54 mm pitch. Both conventions are given,
labelled, so nobody reconciles them by guessing:

| Convention | Size |
|---|---|
| outline (N x pitch) | **~45.72 x 60.96 mm** |
| hole-field span ((N-1) x pitch, centre-to-centre) | **43.18 x 58.42 mm** |

Arithmetic from the 2.54 mm pitch, **not** a measured board outline.

Bare-wire rails:

| Rail | Run | Net |
|---|---|---|
| **+12V** | row 1, cols 1→18 | +12V |
| **GND (transceiver)** | row 11, cols 1→18 | GND |
| **GND (right edge)** | col 18, rows 11→24 | GND |

The two GND runs meet at (18,11) — they are one net. **Rpd is omitted** (the
bench bus pull-down is bench-only; on the bike the other nodes hold recessive
— see the bench-test caveat at the end).

The power chain lives on a **separate board**. This board only transits +12V/GND
through to it.

## As-built / in-service status

**This board is fitted to the bike and is the transceiver that carries every
logged on-bike result.** Owner-confirmed. Dates are given only where the log
records them.

| Gate | Status |
|---|---|
| DMM ring-out (pre-power) | **PASS** — date unrecorded |
| Diode-test, all seven zeners (D1 + six Dz) | **PASS** — date unrecorded. Independently corroborated by the 312 clean sends below: a reversed D1 would forward-conduct and jam the bus, and nothing would decode. |
| Bench self-sniff | **PASS 2026-07-19** — watchdog trigger + all four IM keep-alive frames CRC OK, tally 32/0 |
| On-bike, engine-off / engine-on / two cold-start cranks | **PASS 2026-07-24** — 312 consecutive clean sends, 0 watchdog faults, stock cluster attached, no DTCs |
| Ridden | **NOT YET** — the only remaining gate. See [`../../firmware/docs/rides/ride-3-plan.md`](../../firmware/docs/rides/ride-3-plan.md) |

Current intermediate state:

- **Transceiver half in service.** The six divider lanes are **populated but
  unconnected at both ends** — no input wire at the screw terminals, no comb pin
  wired to the P4. Nothing live is floating. **Five of the six now have GPIOs**
  assigned in `firmware/sdkconfig.onbike-discretes` (not yet wiggle-confirmed);
  the sixth lane, comb hole (15,24), is **repurposed from ignition to fuel**
  (decided 2026-08-05). See the P4 comb table below.
- **F1 is INSTALLED (2026-07-31).** The 2 A blade fuse in its inline holder is
  fitted in the harness at the IM pin-6 tap, upstream of this board, as specified.
  The earlier unfused-tap deviation is closed — see
  [`../../firmware/docs/reference/bike-power-injection.md`](../../firmware/docs/reference/bike-power-injection.md).
- **The 1 A rail joint test PASSED (2026-07-31)** at **2 mV = 2 mΩ** across the
  whole (1,3) → (18,2) path — conductor, both jumpers and both screw joints —
  against a >20 mV reject threshold, a 10x margin. Nothing needs re-flowing.
  **Re-check once after the first heat cycle.**

## 12V feed — DECIDED (split point S2)

This is settled, not proposed. The row-1 rail **is** the split:

```
IM pin 6 (Grey, switched +12V)
  -> F1 2A blade, inline IN THE HARNESS, within a few cm of the tap
  -> signal board PWR/BUS terminal (1,3)
  -> row-1 rail, cols 1..18          [Q2 emitter taps off at (4,3)]
  -> signal board transit terminal (18,2)
  -> power board IN
  -> D2 SB560 -> TVS1 P6KE18A -> C_HOLD -> mini560 (5 V) -> D4 XL74610 -> P4 header 5V
     (P6KE18A and C_HOLD are proposed changes, not recorded as fitted.
      VERIFY the TVS argument after D2; see bike-power-chain.bom.md.)
```

- **(1,3) "12V" on the left PWR/BUS terminal = INPUT** — from the harness tap.
- **(18,2) "12V" on the right terminal = OUTPUT** — onward to the power board.
- Both sit on the **same net**. **Never wire both to a source** — that parallels
  two feeds on one rail.
- **The power board sources nothing back.** There is no wire from it to here.
- **F1 is not a part of either board.** It is a harness part.

> **Open decision (raised 2026-08-05): IM-6 or IM-12 as the feed?**
> The chain above is built and fused on **IM pin 6**, and IM-6 works: 12.28-12.56 V
> in key ON, 13.93 V at idle. But the survey in
> [`../../firmware/docs/captures/SESSION-2026-08-05-im-survey.md`](../../firmware/docs/captures/SESSION-2026-08-05-im-survey.md)
> found two things the earlier model did not have:
>
> 1. This bike has a third key position, **ACC**. In ACC, IM-6 is at **0 V** while
>    IM-12 is at 12.95 V — and the **stock cluster is partially alive** (fuel,
>    backlight, clock). The OEM instrument therefore runs on IM-12, not IM-6.
>    On IM-6 the Zeppl cluster is simply dark in ACC.
> 2. IM-12 regulates better. Same-sitting differences: IM-12 tracks IM-1 within
>    6-31 mV, while IM-6 sits **145-176 mV** below both whenever it is alive.
>    That gap is not meter loading (a megohm input draws no current), so it is a
>    different feed point, a series semiconductor, or a more loaded branch.
>
> **Not changed here.** Moving the tap is a hardware change to an already-built,
> already-fused harness, and it needs
> `VERIFY:` the fuse rating and shared load on the accessory circuit from the
> service manual first. Recorded as a decision to make, not a decision made.

> **Accepted trade-off — this board is FUSED but NOT reverse-protected.**
> Reverse-polarity protection (D2) lives on the power board, which is
> *downstream* of this one, so a reversed feed reaches Q2's emitter rail
> unprotected. Key the harness connector and verify feed polarity with a DMM
> before every connection.

Drawings were changed to make this true: F1 removed from the power board
(`bike_power_perfboard.py:71-72`) and the split now drawn in the source-of-truth
schematic (`bike-power-chain.py:19`).

### Row-1 rail — verified construction

**Physically inspected 2026-07-29:** the row-1 rail is a **single continuous
tinned solid wire through all 18 holes**, not a chain of solder bridges between
adjacent pads. User-confirmed fact, not inferred from the drawing.

Because of S2 this rail carries the **full power-board current** — ~0.5 A
continuous, ~1.0 A peak on the 12V side
(`../../firmware/docs/reference/bike-power-injection.md:49-52`). **Design current
for the checks below: 1 A.** Rail span cols 1 -> 18 = 17 pitches = **43.18 mm**
(arithmetic from the 2.54 mm pitch, not measured).

The conductor is **not** the risk. Wire diameter is **not recorded anywhere in
this repo** — the only wire specs are `../reference/HARDWARE.md:35` (T-taps,
22-18 / 18-14 AWG) and `:38` (18-22 AWG stranded silicone), and neither is this
wire.

    MEASURE: rail wire diameter = ___ mm  (micrometer)

CALCULATED drop over 43.18 mm at 1 A (copper, rho = 1.68e-8 ohm-m):

| Assumed diameter | Resistance | Drop at 1 A |
|---|---|---|
| 0.4 mm | 5.8 mohm | 5.8 mV |
| 0.6 mm | 2.6 mohm | 2.6 mV |
| 0.8 mm | 1.4 mohm | 1.4 mV |

Copper's +0.393 %/degC puts the thin-and-hot case (0.4 mm at 60 degC) at
**~6.7 mV**. That is why the 20 mV threshold below keeps ~3x margin and is
therefore diagnostic of **joints**, not of the conductor.

The **joints** are the risk: pad solder joints, and — on a motorcycle — the two
12V screw terminals working loose under vibration.

## Netlist

### Transceiver

| Net | Holes (col,row) | Members |
|---|---|---|
| **+12V** | rail row 1 | terminal 12V IN (1,3), Q2 E (4,3), R6 top (6,1), transit 12V OUT (18,2) |
| **GND** | rail row 11 + col 18 | terminal GND (1,7), Q1 S (7,8), Rg bottom (9,11), D1 anode (4,11), R2 bottom via (13,9) → (13,11) (`j1850_signal_board.py:109`), comb GND (15,11), transit GND (18,4), all 6 Rb returns |
| **BUS** | (4,9); via (5,9)→(5,6)→(10,6) | terminal BUS (1,5) via (3,5)→(3,9), R5 bottom, D1 cathode, R1 left → IM pin 7 |
| **NODE_A** | (6,4) | R6 bottom, R4 top, Q2 B (via (4,4)) |
| **DRAIN** | (6,7)+(6,8) | R4 bottom, Q1 D |
| **GATE** | (8,8)+(9,8) | Q1 G, Rg top, R3 left |
| **TX** | (12,8) | R3 right → comb TX (15,8) |
| **NODE_B / RX** | (13,6) | R1 right, R2 top → comb RX (15,6) |

### Divider lanes — five active lanes, one retired footprint

Each lane is identical. `rr` is the lane row, `gap` the adjacent empty row that
carries Rb horizontally:

| Lane | Signal | Input pin | Lane row `rr` | Gap row |
|---|---|---|---|---|
| G1 | turn L | (1,12) | 12 | 13 |
| G2 | turn R | (1,14) | 14 | 15 |
| G3 | high beam | (1,16) | 16 | 17 |
| G4 | neutral | (1,20) | 20 | 19 |
| G5 | oil | (1,22) | 22 | 21 |
| G6 | retired; fuel terminals RESERVED, DO NOT CONNECT | (1,24) | 24 | 23 |

Per lane: input (1,rr) → **Ra 10k** (8,rr)→(11,rr) → **node (11,rr)** → comb pin
(15,rr). From the node, (11,rr)→(11,gap) → **Rb 2k7** (11,gap)→(14,gap) →
(18,gap) on the GND rail. These are the **as-built 2k7** values. For proposed
option B, change **G1–G5 Rb to 4.7k** and add D_p, D_n and R_bleed per the
electrical diagram below; `VERIFY:` their physical routing is not assigned.
The old Dz positions (16,rr)→(18,rr) are **empty, not replacement clamp routes**.
Before using (1,24)/(15,24) for fuel, disconnect the legacy G6 divider and its
comb jumper, then ring out the isolation. `VERIFY:` the dedicated high-impedance
fuel front end and its layout. The drawing leaves this path open intentionally.

### Divider clamps — REJECTED by measurement (2026-07-31)

> **The six Dz 3V3 clamps do not work in this circuit and were removed.
> This is a design error, not a bad batch of parts.** Everything below is
> measured, not inferred.

**What was measured.** A lane fed from a bench supply, comb pin read against GND.
All six lanes behaved identically and Ra/Rb were confirmed at 10k/2k7:

| Input | Design expectation | Measured as built | Effective ratio |
|---|---|---|---|
| 9.0 V | 1.913 V | **1.8 V** | 0.200 |
| 12.0 V | 2.551 V | **2.16 V** | 0.180 |
| 14.0 V | 2.976 V | **2.3 V** | 0.164 |

The ratio **falls as the input rises**. A wrong resistor value cannot do that —
a divider's ratio is constant by construction. Back-calculating the current that
leaves the node without passing through Rb gives **53 µA at 1.8 V, 184 µA at
2.16 V, 318 µA at 2.3 V**: about one decade of current per 0.6 V, which is the
soft sub-knee conduction of a zener.

**The part itself is in spec.** One Dz was lifted and measured alone: **2.6 V at
~0.9 mA**. A 3V3 glass zener is specified as **3.1–3.5 V at 5 mA**, with dynamic
resistance **< 85 Ω at 5 mA but < 600 Ω at 1 mA** — so it legitimately sits
about a volt low when run at 1 mA instead of 5 mA. 2.6 V at 0.9 mA is correct
behaviour for a good 3V3, not a counterfeit or a mismarked reel.

**Why the circuit is wrong.** The 10k/2k7 divider delivers only ~1 mA into the
node — five times less than a 3V3 zener needs to reach its rated voltage. Below
that current the zener is not a clamp; it is a soft nonlinear shunt sitting at
2.2–2.6 V, i.e. **inside the useful signal range**. And that range is narrow:
these six lanes are logic inputs, and the ESP32-P4 datasheet gives
**VIH = 0.75 × VDD, so 2.475 V minimum at 3.3 V**. A clamp whose knee opens
below the logic threshold it is supposed to protect cannot work at any Ra/Rb.

**Consequence as built:** the clamps hold every lane at ~2.3 V or below at *any*
input voltage, so **there is no operating point at which these six discretes read
a guaranteed logic HIGH.** They are not dangerous — 2.3 V is far below the 3.6 V
pin maximum — they are simply non-functional.

**Confirmed by removal, 2026-07-31.** One Dz was desoldered and the same lane
re-measured. The divider now behaves exactly as designed:

| Input | Design expectation | Measured, clamp removed | Ratio |
|---|---|---|---|
| 9.0 V | 1.913 V | **1.91 V** | 0.2122 |
| 12.0 V | 2.551 V | **2.54 V** | 0.2117 |
| 14.0 V | 2.976 V | **2.97 V** | 0.2121 |
| 16.0 V | 3.402 V | **3.39 V** | 0.2119 |

The ratio is now **flat at 0.2120 ± 0.0003** across a 9–16 V sweep — the spread
is smaller than one DMM count at these readings, so it is constant within
measurement resolution. That is the signature of a plain resistive divider and it
closes the diagnosis: **the resistors were never the fault, the clamps were.**
Measured 0.2120 against the nominal 2.7/12.7 = 0.2126 is −0.3 %, i.e. the parts
are on value. Every measured point sits within 12 mV of its design expectation.

**What the confirmed ratio means for option A.** Using 0.2120 rather than the
nominal figure: VIH = 2.475 V is reached at **11.67 V of input**, the margin at
12.0 V is **69 mV**, the margin at 14.4 V is 547 mV below the pin maximum, and
3.6 V is not reached until **17.0 V**. Below ~11.7 V of lane input a HIGH is
not guaranteed; below VIH does not mean guaranteed LOW. `MEASURE:` cranking
minimum is not recorded, so a guaranteed cranking dropout is not established.

**The 16 V point sharpens the ratio-window argument.** Taking 16.0 V as the
highest input the lane must survive without exceeding the 3.6 V pin maximum, the
ratio must be **≤ 3.6/16.0 = 0.225**. Taking 11.0 V as the lowest input at which
a valid HIGH is still required, the ratio must be **≥ 2.475/11.0 = 0.225**. Those
two bounds meet at a single point. **An ideal ratio of exactly 0.225 satisfies both, with zero tolerance margin**, which is the engineering case for option B and not a matter of
taste. Option A is viable only because it deliberately abandons the low end.
`VERIFY:` 16.0 V survival and 11.0 V guaranteed-HIGH endpoints are assumed
design requirements, not measured vehicle extrema.

`MEASURE:` the resistors' tolerance class is not recorded anywhere in this
project, so the other five lanes must not be assumed to match this one. After all
six clamps are off, measure each lane at **12.0 V** and require **≥ 2.48 V**;
a lane below that has its Ra/Rb at the wrong end of tolerance and needs its own
decision.

~~`MEASURE:` the actual HIGH voltage present on each of the six discrete wires at
the IM connector on the bike.~~ **DONE 2026-09-12.** The concern was correct and
the numbers are worse than the "0.5 V drop" this paragraph feared: **high beam
loses 0.71–0.81 V and neutral 0.52–0.62 V** between IM-1 and the lane, and two
of the four measurable lanes land **below VIH** through the built ratio. Full
table and the A-versus-B verdict: "The lane voltages decide A versus B" further
down this document.

**That measurement was taken with the ignition ON and the engine NOT running —
the case that decides between A and B.** The 547 mV of headroom at 14.4 V is a
comfortable-looking number about the wrong operating point. Neutral and oil
pressure have to read correctly with the engine stopped, and hazards have to work
with the engine stopped, so a resting battery at 12.4–12.6 V *is* a normal
operating condition for these six lines, not an edge case. At 12.5 V the node
sits at 2.65 V, i.e. **about 175 mV above VIH before any upstream drop is
subtracted**. That, and not the charging case, is option A's real margin.

**Option B is not "option A plus a diode" — it is a different divider.** Adding a
Schottky while leaving Ra/Rb at 10k/2k7 buys transient protection and nothing
else; the 69 mV calculated margin is untouched, because a clamp on top does not change the
ratio underneath. The value of B appears only when Rb is re-valued *because* the
clamp has removed the upper constraint: with Rb 4.7k the ratio becomes 0.3197,
the node sits at 2.88 V even at a 9 V cranking dip, and everything above ~11 V
simply rests against the clamp — **measured at 3.494 V with a 16.00 V input**
(1N5819, the P4's real 3.327 V rail, 2026-08-02), not the ~3.45 V this paragraph
originally estimated. Clamp current at 16 V is ~0.5 mA per lane, ~3 mA for six —
nothing for the 3V3 rail to absorb.

**And B has a physical cost that the schematic hides: there is no 3V3 anywhere on
this board.** The comb is RX·GP20 / TX / GND plus the six divider outputs, and
the GND rail runs down the right edge; the rejected clamps went to *ground*, not
to a supply. Building B therefore means running a new 3V3 conductor from the P4
header onto the signal board — an extra wire in the inter-board loom and a new
place where 3V3 can meet 12 V during a mis-assembly. That is a real argument
against B, and it should be weighed against B's electrical superiority rather
than waved away.

Both options are drawn side by side, with these figures on the drawing, in
[`discrete_divider_options.py` / `.svg`](discrete_divider_options.svg).

#### Two options, both recorded; A is as-built, B is proposed

**Option A — remove the six Dz and fit nothing in their place.**
*(direction as of 2026-07-31; superseded by the September 12 proposal)*

- One operation, no new parts, no change to the board or the comb.
- Lane output returns to the design figures: 2.551 V @ 12 V, 3.061 V @ 14.4 V,
  1.913 V @ 9 V — all under the 3.6 V pin maximum.
- Overvoltage protection then rests on the 10 kΩ series Ra plus the P4's own
  input protection. At a 60 V harness transient that is (60 − 3.6)/10k ≈ 5.6 mA
  into the internal clamp: survivable for a millisecond-scale event, not for a
  sustained one.
- **Known weakness.** With the fixed 10k/2k7 ratio of 0.2126, VIH = 2.475 V is
  only reached at **11.64 V of input**, and at 12.0 V the margin is **76 mV**. A
  tired battery, or a lamp line sitting a few tenths below battery, puts the lane
  into the undefined region between VIL and VIH.

**Option B — remove the six Dz, bring 3V3 to this board, clamp with Schottky.**

- 3V3 **is** available on the P4's 40-pin header J8: the silkscreen legend in
  [`../../firmware/docs/PINS.md`](../../firmware/docs/PINS.md) shows `3V3` twice
  in the top row, at the 12th and 20th positions of that row. `MEASURE:` confirm
  the physical pin with a meter before wiring — the header's numbering
  convention is not recorded anywhere in this project and must not be guessed.
  So this is one extra wire in the comb, not a board redesign.
- A Schottky from each lane node to 3V3 conducts only above roughly VDD + 0.3 V
  and leaks microamps below that, so it does not load the divider at all — which
  is exactly what the zener failed to do. **Measured 2026-08-02: 1.49 µA of
  reverse leakage on the 1N5819 at ~3.3 V of reverse bias, which lifts an open
  lane's node by 7 mV against a VIL of 825 mV.**
- **It also fixes the ratio problem, which is the real argument for it.** With
  the top end handled by a clamp, Ra/Rb can be chosen for the low end alone. With
  a bare divider they cannot: reaching ≥ 2.475 V at an 11 V input needs a ratio
  ≥ 0.225, while staying under 3.6 V at a 15.5 V input needs ≤ 0.232 — **a
  window narrower than the tolerance of the resistors themselves.**
- **Back-feed evidence — 2026-08-05 voltages measured, currents calculated.**
  With 3V3 unpowered and 12 V live on the discretes, each Schottky forward-feeds
  the 3V3 rail through its 10 kΩ Ra. Measured on a breadboard at 12.8 V:
  **1.17 mA calculated for one lane**, and with a **200 Ω bleeder across 3V3** the back-fed
  rail sits at **0.44 V with two lanes live**, against a measured P4 conduction
  onset of 1.6 V. The premise of the old wording was also wrong: the hazard case
  — hazards flashing with the key at OFF, so IM-3 and IM-4 at battery with the
  board dark — is a **steady state**, not a power-up transient, so it has to be
  held down rather than waited out. Data, and why 200 Ω and not 470 Ω, in
  *DECIDED 2026-08-05* below.

**Was deliberately not decided here; now measured.** Whether 10k/2k7 stays at
all was left open because option A's 76 mV of VIH margin at 12 V could not be
judged without knowing the real lane voltages. **Those were measured on
2026-09-12 and two of four lanes fall below VIH** — see "The lane voltages
decide A versus B" further down this document. The direction is **option B**,
which also makes Rb 2k7 -> 4.7k part of the same change rather than a separate
question. Owner's call to accept.

#### DECIDED 2026-08-02 — option B's diode is the **1N5819**, not the BAT85S

This settles **which part** option B would use. It does **not** settle A versus
B; the September 12 IM-connector results now support B, pending owner acceptance.

Two candidates were bought and measured against each other on a breadboard at
**25 °C** with a bench supply and a hand meter. Nothing below is interpolated
from a datasheet, because **neither datasheet quotes a forward voltage anywhere
near the current this circuit actually uses.** That current is

    I_clamp = (16.0 − 3.6)/10k − 3.6/4.7k = 1.240 − 0.766 = 0.474 mA

BAT85's curve stops at 0.1 mA and 1N5819's starts at 1.0 A. Forward voltage was
therefore taken at five currents by swapping the series resistor
(4.7k/10k/22k/47k/100k, **each resistor measured**, current computed from
`V_R / R_measured` rather than read through a meter in series, so that the
meter's burden voltage does not change the current being measured):

| Part | V_F at 0.474 mA | fit over the five points |
|---|---|---|
| BAT85S | 251.4 mV | `V_F = 64.71·log10(I_mA) + 272.40` mV |
| **1N5819** | **164.1 mV** | `V_F = 62.38·log10(I_mA) + 184.32` mV |

Reverse leakage current was calculated on the divider with the lane input open, by
reading the node (`V_NODE = I_leak × Rb 4.7k`), with a **327.2 Ω ballast across
the 3V3 supply** — a bench supply sources but cannot sink, and the leakage flows
*out of* the 3.3 V rail into the node:

**Direction rechecked 2026-09-13:** cathode at powered 3V3, anode at the low
node means reverse leakage flows rail → node; positive clamp current flows
node → rail. The voltage readings, not a series current reading, are the measurements.

| Part | V_NODE, input open | I_leak at ~3.3 V reverse |
|---|---|---|
| BAT85S | 0.5 mV | 0.106 µA |
| 1N5819 | 7 mV | 1.49 µA |

Both beat their own datasheets badly — 19× for the BAT85S, 670× for the 1N5819 —
because the published I_R is quoted at 25–40 V of reverse bias and **this circuit
never exceeds ~3.3 V**. `MEASURE:`-grade caveat: one sample of each, at one
temperature. **Neither figure decides anything anyway**: VIL is 825 mV and the
worse of the two is 7 mV, so choosing on leakage would be choosing on noise.

Finally both parts were run in the real circuit — Ra 10k / Rb 4.7k, clamp to the
P4's own 3V3 pin, lane input at 16.00 V:

| Part | V_NODE at 16.00 V | margin to the 3.600 V absolute maximum |
|---|---|---|
| BAT85S | 3.579 V | 21 mV |
| **1N5819** | **3.494 V** | **106 mV** |

**Why the BAT85S is eliminated.** 21 mV is below the meter's own accuracy, so it
is not a margin at all. And it is not a bad sample: the P4's 3V3 rail measures
**3.327 V**, which is +0.8 % of nominal and an entirely ordinary regulator
spread. Against an exactly-3.300 V rail the BAT85S would have shown 3.552 V and
kept 48 mV — the real rail took 27 of those. The part fails on a tolerance the
design does not control, which is exactly why a margin that sits inside the
rail's own tolerance band cannot be believed.

**Why these numbers are trusted.** Back-solving the 3V3 rail from each part's
16 V node through its *own* forward-voltage fit gives 3.3272 V (BAT85S) and
3.3281 V (1N5819) — two independent parts agreeing within 0.9 mV — and the rail
then measured directly at **3.327 V**, within 1.1 mV of both. The bench supply
displays three decimals below 10 V and two at and above it, so the 16.00 V
setting carries ±5 mV; through the divider that is ±1.6 mV at the node, which is
irrelevant against 106 mV.

**Temperature envelope of the 1N5819 in this circuit.** The binding requirement
is not the same at both ends, and that is the whole point:

- **Cold end — bounded by the 3.600 V absolute maximum.** Forward voltage rises
  as it gets colder, so the clamped node rises with it. At a 16.0 V input the
  106 mV is consumed at **−84 / −48 / −29 / −19 °C** for an assumed tempco of
  1.0 / 1.5 / 2.0 / 2.5 mV/°C. At 14.4 V each figure moves ~6 °C colder.
  **Recorded limit: −30 °C.**
- **Hot end — bounded by leakage against VIL, not by the maximum.** The clamp
  side *improves* with heat (3.494 V at 25 °C → ~3.41 V at 80 °C on 1.5 mV/°C).
  What degrades is reverse leakage, which roughly doubles every 10 °C and lifts
  an **idle** lane's node toward VIL = 825 mV. From the measured 7.0 mV at 25 °C
  the node reaches 79 mV at 60 °C and 158 mV at 70 °C; VIL is not reached until
  **80 °C** (doubling every 8 °C), **94 °C** (every 10 °C) or **108 °C** (every
  12 °C). **Recorded limit: +80 °C**, and it is conservative — a rising node
  reduces the diode's own reverse bias and therefore its leakage, an effect
  deliberately ignored here.

**Qualification retained 2026-09-13:** the recorded −30…+80 °C envelope is not
a measured system rating. Its own pessimistic cold row is −19 °C, warmer than
−30 °C. `VERIFY:` temperature/part spread and regulator/P4 limits before using
those numbers as protection guarantees; the room-temperature fit cannot close them.

`MEASURE:` **both temperature limits rest on an *assumed* tempco, not on a
measurement.** No cold test was run, deliberately: this bike is not ridden in
winter, so the pessimistic end of the assumed range is accepted as the working
limit rather than paid for with a freezer test. If a genuinely cold morning ever
coincides with the bike assembled, measuring `V_3V3` and `V_NODE` in situ with
the ambient temperature recorded closes both this and the P4 regulator's own
drift for free.

`MEASURE:` **the ESP32-P4's own maximum operating temperature is not recorded
anywhere in this project and is deliberately not asserted here.** It very
probably binds before the diode does. Read it from the same datasheet already
cited for tables 5-1 and 5-4 before quoting +80 °C as a system limit.

**What this does not decide.** Not A versus B. Not transient behaviour. Not
part-to-part spread — one sample of each. If B is adopted, all six built lanes
must be checked against the 3.494 V figure. The back-powering path with 3V3 down
and 12 V live *was* left open here; it is closed by the next section, measured
2026-08-05.

#### DECIDED 2026-08-05 — R_bleed = 200 Ω, and the back-feed path is measured

This closes the back-feed caveat above. The path is no longer a calculation: it
was built on a breadboard and measured. Two parts that appear nowhere else in
this document come with it — a second Schottky **D_n** from GND to the node, and
a single **bleeder resistor R_bleed across 3V3**, shared by the whole board.

**The as-decided lane.**

```
   IM lane (12 V)
        |
      [Ra 10k]
        |
        *---------[D_p 1N5819]--->|--- 3V3      (cathode to 3V3)
        |
        *---<|----[D_n 1N5819]--------- GND     (cathode to node, anode to GND)
        |
        *-------------------------------> GPIO
        |
      [Rb 4.7k]
        |
       GND

   3V3 ----[R_bleed 200 ohm]---- GND     one per board, not per lane
```

D_n is the negative-going clamp, the mirror of D_p, for undershoot on an
inductive lamp line. R_bleed exists only for the back-feed case: with 3V3
unpowered and 12 V live on the discretes, the D_p diodes push current into a rail
that has nothing to sink it, and the bleeder is what holds that rail below the
voltage at which the P4 starts to wake.

**Test 1 — what the P4 does when its rail is raised from outside.** Measured by
raising 3V3 with a current-limited bench supply, the board otherwise unpowered:
conduction begins at **1.6 V**, reaches ~5 mA by 1.8 V, plateaus to 2.4 V, and at
**2.4 V** the supply hit its 20 mA limit and collapsed to 2.125 V. **V_wake =
2.4 V** is the hard ceiling; **1.6 V** is where the part begins to draw at all
and is the number the bleeder is sized against.

**Test 2 — the back-fed rail, four configurations.** Bench supply at **Vin =
12.8 V**, breadboard lanes built from the measured parts (**Ra = 9.792 kΩ,
Rb = 4.572 kΩ**, 1N5819), 3V3 floating except for the bleeder under test. Only
voltages were measured — the supply's 1 mA current resolution is useless at these
levels — so every current below is derived from the two node voltages and the
known resistors.

| Config | V_node | V_rail | I_Dp per lane | I_bleed | R implied at zero sink | V_F meas / model |
|---|---|---|---|---|---|---|
| 1 lane, 200 Ω | 0.419 V | 0.2323 V | 1.1728 mA | 1.1615 mA | **198.1 Ω** | 186.7 / 188.6 mV |
| 2 lanes, 200 Ω | 0.626 V | 0.437 V | 1.1063 mA | 2.1850 mA | **197.5 Ω** | 189.0 / 187.1 mV |
| 1 lane, 470 Ω | 0.680 V | 0.496 V | 1.0890 mA | 1.0553 mA | **455.5 Ω** | 184.0 / 186.6 mV |
| 2 lanes, 470 Ω | 1.050 V | 0.865 V | 0.9703 mA | 1.8404 mA | **445.7 Ω** | 185.0 / 183.5 mV |

**Both candidate values pass the case that was actually measured.** Two lanes is
the real hazard case — hazards keep flashing with the key at OFF, so IM-3 and
IM-4 sit at battery with the board dark. The rail lands at 0.437 V with 200 Ω
and 0.865 V with 470 Ω, against 1.6 V of conduction onset and 2.4 V of wake.
Neither value is disqualified by the measurement, which is why the decision below
rests on something else.

**The board's parasitic sink — CALCULATED from measured voltages (2026-08-05).** Both
bleeders were read with an ohmmeter after the fact: **199.2 Ω** and **462.7 Ω**.
With the resistors known, the sink is plain arithmetic —
`I_sink = n·I_Dp − V_rail/R`, where `I_Dp` follows from the two node voltages and
the measured Ra/Rb and needs no diode model at all.

| V_rail | Config | I_sink |
|---|---|---|
| 0.2323 V | 1 lane, 199.2 Ω | **6.6 µA** |
| 0.437 V | 2 lanes, 199.2 Ω | **18.9 µA** |
| 0.496 V | 1 lane, 462.7 Ω | **17.0 µA** |
| 0.865 V | 2 lanes, 462.7 Ω | **71.1 µA** |

**The cross-check that makes this trustworthy.** The 0.437 V and 0.496 V rows
come from *different bleeder resistors* at nearly the same rail voltage, and they
agree to **1.9 µA**. They share Ra/Rb values and the board, so their errors are not independent. The earlier consistency argument — which inferred the sink from
the gap between implied and nominal resistance — is confirmed rather than
replaced: an implied 445.7 Ω against a true 462.7 Ω is a 3.7 % gap on 1.94 mA,
and 3.7 % of 1.94 mA **is** 71 µA.

**Do not extrapolate the fit.** A power law through the four points gives
`I_sink[µA] = 79.2 · V^1.774` with residuals up to 10 µA, and it holds only over
the **0.23–0.87 V** it was fitted across. At 1.8 V it predicts 0.23 mA where
Test 1 measured **~5 mA**, so the curve knees hard somewhere above 0.9 V. More
importantly: **the sink must never be counted as protection, because the sink is
the P4 conducting.** Anywhere it is large enough to hold the rail down, the part
is already awake — which is the failure this bleeder exists to prevent.

`MEASURE:`-grade caveat on the two 199.2 Ω rows. The derived sink is severely
sensitive to the bleeder's true value: **±1 Ω of error moves it by about
±5.9 / ±11.0 µA at 199.2 Ω** (one / two lanes), against ±2.3 / ±4.0 µA at
462.7 Ω, and unzeroed test leads alone are
0.2–0.5 Ω. Read the 200 Ω rows as "single digits to about 20 µA"; the 470 Ω rows
are the solid ones. A 1 mV error in V_rail is worth 5.0 µA at 200 Ω and 2.2 µA
at 470 Ω, which sets the floor on all four.

**Independently recomputed 2026-09-13:**
`I_Dp=(12.8−V_node)/9792−V_node/4572`;
`I_sink=n·I_Dp−V_rail/R_bleed`. In table order this gives
**6.590 / 18.904 / 17.045 / 71.139 µA**; the middle rows differ by
**1.859 µA** but share resistor and board errors. Sensitivity is
`dI_sink/dR_bleed=V_rail/R_bleed²`: **5.854 / 11.013 / 2.317 / 4.040 µA/Ω**.
These reproduce the corrected rows, not independent current measurements.

**None of this moves the decision.** Re-solving the lane table below with the
extrapolated sink model instead of zero lowers every rail by 1–3 %: at six lanes 200 Ω
goes 1.082 → 1.069 V and 470 Ω goes 1.853 → 1.797 V. 470 Ω is still over the
1.6 V onset there; 200 Ω still holds ~1.5× of margin. The zero-sink table is
kept as written because it is the conservative one.

**Correction 2026-09-13:** the preceding paragraph previously called that
"measured sink". It extrapolates beyond the measured-voltage range despite the
warning above. `VERIFY:` extrapolation; do not use it to qualify protection.

**The diode model held outside the range it was fitted over.** The 2026-08-02 fit
`V_F[mV] = 62.38·log10(I[mA]) + 184.32` was made from points between 0.1 and
1.0 mA. These four sit at 0.97–1.17 mA and agree to within **2.6 mV**. No change
to that formula.

**Why 200 Ω — degradation with lane count, not the measured case.** Extrapolated
at 12.8 V with zero sink, which is the pessimistic direction (a real sink only
pulls the rail lower):

| Lanes back-feeding | 470 Ω: rail / margin to 1.6 V | 200 Ω: rail / margin |
|---|---|---|
| 2 (the measured hazard case) | 0.902 V — 1.77× | 0.442 V — 3.62× |
| 3 | 1.213 V — 1.32× | 0.628 V — 2.55× |
| 4 | 1.466 V — 1.09× | 0.795 V — 2.01× |
| 6 | 1.853 V — **onset crossed** | 1.082 V — 1.48× |

470 Ω passes the case that was measured, runs out of margin at four lanes and is
over the onset at six. **How many lanes are simultaneously live with the board
unpowered is not under this project's control** — it depends on the still-open
IM-6 versus IM-12 feed decision and on what the ACC key position energises. 200 Ω
buys independence from a decision that has not been made yet.

**What it costs, and what that cost actually touches.** The bleeder is a
permanent load whenever the board is powered. At the P4's measured 3.327 V rail,
using the measured resistor values: 462.7 Ω draws **7.19 mA / 23.9 mW**, 199.2 Ω
draws **16.70 mA / 55.6 mW**, and 100 Ω would draw **33.3 mA / 111 mW**. Choosing
200 Ω over 470 Ω therefore costs **9.5 mA and 32 mW on the 3V3 rail**, or about
**4 mA referred to the battery** once the LDO drop and the 12→5 V buck are
accounted for (buck efficiency assumed 85–90 %, and J8's 3V3 assumed to be the
on-board LDO output — itself a `VERIFY:` elsewhere in this document).

That cost lands in three places, and none of them binds:

- **Not on a parked battery.** The bleeder only conducts when 3V3 is up. With the
  board dead and hazards flashing, **D_p current** is 2.21 mA at 200 Ω against
  1.94 mA at 470 Ω. Battery current also includes Rb: using the measured nodes,
  `2·(12.8−0.626)/9.792k = 2.487 mA` versus
  `2·(12.8−1.050)/9.792k = 2.400 mA`, a **0.087 mA** difference.
  The bare divider's 0.891 mA/lane applies only without diode conduction;
  it is not a constant parallel load to add to the clamped-lane current.
- **On the 3V3 regulator's budget** — 9.5 mA of extra continuous load and about
  16 mW of extra dissipation in the LDO. `MEASURE:` **the board's total running
  current has never been measured in this project.** An earlier draft of this
  section said the extra 9.5 mA was "under 2 % of the board's running current";
  that was an assumption about a display board of this class, not a measurement,
  and it is **withdrawn**. Until a meter is put in series with the 5 V feed, the
  fraction is unknown — though 9.5 mA against a 3.4-inch LCD with backlight is
  very unlikely to be the binding constraint.
- **On the resistor itself.** 55.6 mW is **22 % of a 1/4 W part**, against 9.6 %
  at 470 Ω — comfortable at both. This is where the third candidate died: 100 Ω
  is 111 mW, **44 % of a 1/4 W rating**, close enough to need a 1/2 W part and a
  thermal argument nobody wanted to make for margin that was already sufficient
  at 200 Ω.

So the trade-off is named rather than binding. 200 Ω was not chosen because its
power draw was affordable — it was chosen because the margin scales with a lane
count this project does not yet control, and the power turned out not to object.

**Normal operation is unaffected by the bleeder.** With 3V3 up at 3.327 V the
D_p diodes carry 0.149 mA per lane at 12.33 V of input, 0.331 mA at 14.182 V,
0.513 mA at 16.0 V and 0.715 mA at 18.0 V — 0.89 / 1.99 / 3.08 / 4.29 mA for six
lanes.

**Still open on this path — confirmation after the 2026-09-13 decision below.**
**Bench first:** with the adopted supervision and bleeder implemented, feed two
lane inputs from a supply while 5 V is off, then bring up 5 V, ten repetitions.
`VERIFY:` clean cold starts from the partially raised rail; this bench version
can expose schematic defects. Then confirm on-bike with hazards flashing at key
OFF, key to ON, five to ten times. The ~0.44 V rail belongs to the 12.8 V bench
case, not a measured key-off rail on the motorcycle. Real flashing and key-on
ramp remain unexercised. Tracked in Phase 3 Stage 4 and ROADMAP; confirmation,
not a gate for choosing the architecture now that both mechanisms are adopted.

#### Owner decision 2026-09-13 — U_SUP AND R_BLEED

The earlier "supervisor or bleeder" framing is **corrected**: converter EN
control does not interrupt lane injection. **Both are adopted requirements**, not
physical rework. U_SUP controls clean 5 V startup/shutdown and cranking chatter;
R_BLEED holds the dark 3V3 rail down. U_SUP senses post-D2 and pulls the free
mini560 EN pad low, with release hysteresis. **Open drain/open collector only**:
MP1584 EN absolute maximum is −0.3…+6 V, never connect it to a 12 V high output.
`VERIFY:` topology, default-low behaviour, threshold above loaded 5 V dropout,
hysteresis and part ratings, as specified and cited in the [power BOM](bike-power-chain.bom.md).
The P4 reset is not exposed on J8; no soldering to the Waveshare board is needed.

**Back-feed is not established as an option-B-only cost.** Bare-divider estimate
`12.5 V × 0.2120 = 2.650 V` exceeds the **1.6 V rail-conduction onset** recorded
in Test 1. Injection through the chip's own input structure is therefore a
credible concern without external clamps too. **VERIFY: this is an inference,
not a measured bare-divider path.** The 2.650 V is a lane node, while 1.6 V was
measured by raising the supply rail, not a GPIO diode threshold. Bench-check one
bare lane fed from a supply, P4 unpowered, measuring 3V3 before stating that
path as fact. If confirmed, bleeding is the cost of live 12 V inputs with the
board dark, in both options, not a cost uniquely caused by Schottky clamps.

**R_BLEED is mandatory for all six lanes live at 16 V**, an owner-approved
worst-case envelope rather than this motorcycle's measured maximum. Six is a
conservative qualification count; fuel still must not use a discrete divider.
The existing zero-sink table above is explicitly **12.8 V**: six-lane
**1.853 V (470 Ω) / 1.082 V (200 Ω)**. It has no 16 V rows.
`VERIFY:` the existing **200 Ω / 1/4 W** candidate across the new 16 V envelope,
tolerance and temperature, holding comfortably below the measured 1.6 V onset.
Do not silently relabel that table or count the P4's own sink as protection.
Continuous cost at measured **199.2 Ω / 3.327 V: 16.70 mA, 55.6 mW** in the
resistor, **22% of 1/4 W**. It also loads the regulator; the regulator's heat
depends on its topology, not simply that resistor wattage. `VERIFY:` regulator
budget and resistor derating. This qualification is bench/design work, not a
new motorcycle meter session. Adoption does not certify arbitrary load dumps.

**As-built unchanged:** six old Rb 2.7k lanes, bare, no 3V3 conductor; old G6
must be isolated before fuel connection. **Option B remains proposed** for five
discretes with Rb 4.7k, D_p/D_n, oil Rpu and the new 3V3 conductor. Mandatory
supervision/bleeding does not assert that this rework has happened.

### `MEASURE:` **ANSWERED 2026-09-12** — the ground-switched lanes, measured

This section was the open question that gated the A-versus-B divider choice. It
is now closed by measurement. Source:
[`../../firmware/docs/rides/onbike-session-2026-09-12-findings.md`](../../firmware/docs/rides/onbike-session-2026-09-12-findings.md) §4, §5.

Conditions: stock cluster **unplugged**, ignition **ON**, engine **not
running** (except the oil row, which has no other engine-on state), black lead
on **IM-5**, load resistor **9.822 kΩ** ring-out confirmed. Battery was
**weak**: IM-1 read 11.90–12.00 V with the key on, against 12.805 V in July.

| Lane | IM pin | State A | State B | With 9.822 kΩ | Verdict |
|---|---|---|---|---|---|
| turn L | 3 | off **0 V** | on **0 … 11.995 V** flashing | not loaded — lamp | driven |
| turn R | 4 | off **0 V** | on **0 … 11.901 V** flashing | not loaded — lamp | driven |
| beam | 2 | low **0.0299 V** | high **11.190 V** | not loaded — lamp | driven |
| neutral | 10 | neutral **0 V** | in gear **11.380 V** | 11.378 → **11.365** → 11.378 V | **driven, R_source ≈ 11 Ω** |
| oil | 9 | engine off **0.000 V** | engine running **floats** | see below | **FLOATS — needs a pull-up** |
| ignition | 6 | — | — | — | lane retired; (15,24) is fuel |

The lamp lanes were deliberately **not** loaded: a hot filament is single-digit
ohms, so a 9.8 kΩ load cannot move them by construction. Only switch- and
sensor-driven lanes carry the question this section asks.

**Neutral is driven.** 11.378 → 11.365 → 11.378 V gives
`R_source = 9.822 kΩ · (11.378/11.365 − 1) = 11.235 Ω`
(resolution-only bounds **9.506 … 12.965 Ω** for ±1 mV on each voltage), and the
two unloaded readings are identical to the millivolt. The pull-up is in the
harness — the ECM/TSSM also watches neutral — not in the stock cluster. **No
change needed for this lane.**

**Oil floats, exactly as this section feared.** With the cluster out and the
engine running, IM-9 is an unterminated wire: 1.33–1.60 V on a DMM, scope
average 0.90–1.28 V with ~1 V of hash and 2.2–2.6 V ignition spikes, and
**opening the throttle changes nothing**. With a 9.822 kΩ pull-up to IM-6 the
same line reaches the **full charging rail** (scope minimum 12.60 V) and stays
there, while the engine-off state stays at a hard 0 V. **The pull-up lived in
the stock cluster and this board must supply it.**

### The lane voltages decide A versus B — and they choose B

The section above asked for these numbers precisely because they, and not the
charging case, decide the divider. Applying the measured ratio **0.2120**
(clamps removed, flat within resolution across 9–16 V) against the recorded
**VIH = 0.75 × VDD = 2.475 V**:

| Lane | Measured HIGH | × 0.2120 | Margin vs VIH |
|---|---|---|---|
| high beam IM-2 | 11.190 V | 2.372 V | **−103 mV — FAIL** |
| turn L IM-3 | 11.995 V | 2.543 V | +68 mV |
| turn R IM-4 | 11.901 V | 2.523 V | +48 mV |
| neutral IM-10 | 11.380 V | 2.413 V | **−62 mV — FAIL** |

**Two of four fail; the two that pass do so by under 70 mV.**

The upstream drop this document feared as "a few tenths" is larger than that:

| Lane | Drop below IM-1 (11.90–12.00 V) |
|---|---|
| high beam IM-2 | **0.71 – 0.81 V** |
| neutral IM-10 | 0.52 – 0.62 V |
| turn R IM-4 | −0.001 … +0.099 V (midpoint +0.049 V) |
| turn L IM-3 | −0.095 … +0.005 V |

The turn-signal lines sit at the rail; the high-beam and neutral lines lose
half a volt to a volt in switches and lamp circuits.

**The honest caveat.** The battery was tired. `VERIFY:` healthy-battery lane
gains are unmeasured. Assuming +0.5–0.9 V per lane gives calculated margins:
beam +3–88 mV, turn L +174–259 mV, turn R +154–239 mV, neutral +44–128 mV. So option A is not
unconditionally broken — it is broken **exactly when the battery is weak**,
which this document already argued is a normal operating condition and not an
edge case, because neutral, oil and hazards must all read correctly with the
engine stopped. A cluster that mis-reads neutral and high beam on a tired
battery is not acceptable.

> **DIRECTION 2026-09-12: option B.** Two independent measurements point the
> same way — the lane voltages above, and the oil pull-up arithmetic below.
> Owner's call to accept; nothing has been changed on the board.

### Lane G5 (oil) — proposed pull-up, and the second vote for B

With a pull-up `Rpu` from the row-1 +12 V rail to the G5 lane input **(1,22)**,
the lane itself (Ra + Rb) loads it. At **assumed 11.95 V** of rail — the midpoint
of the measured IM-1 range, not a measured row-1/IM-6 voltage:

`VERIFY:` actual pull-up feed voltage; the table is CALCULATED from this assumption.

| Option | Lane R | Rpu | Node | vs VIH | Current when the switch closes |
|---|---|---|---|---|---|
| A (Rb 2k7) | 12.7 kΩ | 2.2 kΩ | 2.16 V | **FAIL** | 5.4 mA |
| A | 12.7 kΩ | **~300 Ω** | 2.474937 V | at threshold; no guaranteed margin | **39.833 mA** |
| **B (Rb 4.7k)** | 14.7 kΩ | **4.7 kΩ** | **2.895 V** | +420 mV | **2.543 mA** |
| B | 14.7 kΩ | 3.3 kΩ | 3.120 V | pass, below measured 3.494 V clamp | 3.621 mA |
| B | 14.7 kΩ | 2.2 kΩ | 3.323 V | pass, below measured 3.494 V clamp | 5.432 mA |

**Under option A the oil lane needs a ~300 Ω pull-up drawing ~40 mA through the
oil pressure switch** whenever the key is on and the engine is stopped. That is
an unreasonable load for a sensor switch and a real parasitic drain. Under
option B the same job is 4.7 kΩ at 2.5 mA.

    PROPOSED: Rpu = 4.7 kΩ, row-1 +12 V rail -> (1,22). One resistor onto a
              rail that already runs the full width of the board. Conditional
              on option B's Rb re-value, diode/bleeder additions and new 3V3 conductor.

CALCULATED at 14.15 V, B with Rpu 4.7k gives **3.428 V before clamping**;
the bench **3.494 V** was measured at 16.00 V without Rpu. `MEASURE:` the oil
node with its pull-up fitted; that bench clamp voltage is not a fixed setpoint.

    Firmware: the oil lane is a MECHANICAL SWITCH. It needs debounce.


## Component placement

| Part | Value | Pin A | Pin B | Net A → Net B |
|---|---|---|---|---|
| R6 | 10k | (6,1) | (6,4) | +12V → NODE_A |
| R4 | 10k | (6,4) | (6,7) | NODE_A → DRAIN |
| R5 | 100Ω | (4,6) | (4,9) | Q2 collector → BUS |
| Rg | 10k | (9,8) | (9,11) | GATE → GND |
| R3 | 1k | (9,8) | (12,8) | GATE → TX |
| R1 | 10k | (10,6) | (13,6) | BUS → NODE_B |
| R2 | 4.7k | (13,6) | (13,9) | NODE_B → (jumper to GND) |
| D1 | 7.5V zener | (4,9) **cathode/band** | (4,11) anode | BUS → GND |
| Q1 | IRLZ44N (TO-220) | D(6,8) · S(7,8) · G(8,8) | | DRAIN / GND / GATE |
| Q2 | 2N2907A (TO-92) | E(4,3) · B(4,4) · C(4,5) | | +12V / NODE_A / collector |
| Ra ×6 | 10k | (8,rr) | (11,rr) | input → node |
| Rb ×6 as-built; ×5 active after rework | 2k7 as-built; **4.7k proposed G1–G5** | (11,gap) | (14,gap) | node → (jumper to GND); G6 isolated for fuel |
| Dz ×6 | **REMOVED, DO NOT FIT** | (16,rr) former cathode | (18,rr) former anode | reserved legacy positions, not D_p routing |

### Zener orientation — D1 first, it is the dangerous one

**Both types have the band (cathode) on the *signal* side.** But the two are not
the same severity, and this doc used to read as if they were:

1. **D1 (7.5 V, BUS clamp) — sits on the vehicle bus.** Band faces **BUS**
   (the top lead, (4,9)); anode to the GND rail at (4,11). **Backwards, D1
   forward-conducts and pins the bike's J1850 bus at ~0.7 V — it jams the bus**,
   taking the stock cluster and every other node down with it.
2. **Historical orientation of the six REMOVED 3V3 clamps — do not fit.** Band faces the **comb pin**
   side (the col-16 lead, (16,rr)); anode to the GND rail at col 18. Backwards is
   a *local* fault: the clamp forward-conducts and pins that one input at ~0.7 V,
   silently killing it. Not destructive, not bus-affecting.

**Mandatory: DMM diode-test D1 before any power is applied. The former
seven-zener procedure is historical; Dz must remain absent.** This is a verification step, not a redraw item. The drawing source was
always correct — `zen()`'s band rectangle is anchored at the `c1` end only, so the
*source* is unambiguous — but the *render* the board was assembled from drew the
band at zorder 4, underneath `node(4,9,"BUS")` at zorder 6, so **D1's band was
completely invisible**. The band placement is fixed in the current drawing, but
this board was already soldered from the old one. That is why this check exists.

Splay each transistor's legs so every lead lands in its own pad — Q1 across
three adjacent columns of row 8, Q2 down three adjacent rows of col 4.

## Screw terminals

| Terminal | Pins | Purpose |
|---|---|---|
| **PWR/BUS 3p** (left) | (1,3) 12V · (1,5) BUS · (1,7) GND | harness in: fused +12V, J1850 bus (IM pin 7), ground |
| **3p harness A** (left) | (1,12) t-L · (1,14) t-R · (1,16) beam | discrete inputs, pitch-2 |
| **3p harness B** (left) | (1,20) neu · (1,22) oil · (1,24) fuel RESERVED | fuel stays disconnected until G6 is isolated and its front end built |
| **transit 2p** (right edge, holes flipped) | (18,2) +12V · (18,4) GND | **out** to the power board |

## P4 comb (col 15)

> **The hole numbers below are PERFBOARD ROWS, not GPIO numbers.** In
> `j1850_signal_board.py`'s `comb_pins` the integers 12/14/16/20/22/24 are row
> indices, and `C_GPIO` in that source is a **colour**, not a pin. Rows **20, 22
> and 24 collide numerically with three real claimed pins** — GPIO 20 = J1850 RX,
> GPIO 22 = reserved fuel-sender ADC, GPIO 24 = J1850 TX. **That collision is a
> coincidence.** Do not read row 24 as GPIO 24.

| Hole | Pin | GPIO | IM pin | J8 position | Wiggle-confirmed (date / initials) |
|---|---|---|---|---|---|
| (15,6) | RX | **GPIO 20** (`CONFIG_VROD_J1850_RX_GPIO`) | — | — | on-bike 2026-07-24 |
| (15,8) | TX | **GPIO 24** (`CONFIG_VROD_J1850_TX_GPIO`) | — | — | on-bike 2026-07-24 |
| (15,11) | GND | — (on the row-11 rail) | — | — | — |
| (15,12) | turn L | **GPIO 47** | IM 3 (Violet) | row A, col 2 | |
| (15,14) | turn R | **GPIO 52** | IM 4 (Brown) | row A, col 3 | |
| (15,16) | high beam | **GPIO 48** | IM 2 (White) | row A, col 4 | |
| (15,20) | neutral | **GPIO 30** | IM 10 (Tan) | row B, col 1 | |
| (15,22) | oil | **GPIO 46** | IM 9 (GN/Y) | row B, col 2 | |
| (15,24) | fuel (analog) | **GPIO 22** (ADC1) | IM 11 (Y/W) | row B, col 15 | — front end unsized, see below |

**Five lanes are bound in Kconfig; the sixth is not.** The five sit in J8 columns 1-4,
the tightest cluster of free holes (shortest comb loom), with two GND holes in
the same block. They are bound in `firmware/sdkconfig.onbike-discretes` — the
Kconfig defaults stay `-1`.

**Assigned is not confirmed.** Each lane still needs a
`CONFIG_VROD_PIN_WIGGLE_GPIO` signature in the last column before its reading is
trusted; the test now verifies the **built loom**, not the choice of number.
Record the result **here and in `../../firmware/docs/PINS.md`** — both tables, so
the bench result does not live in a chat log. A compile-time `_Static_assert` in
`discrete_inputs.c` re-checks every lane against the PINS.md claimed-pin tables
on each build.

**Why (15,24) is fuel and not ignition (decided 2026-08-05).** The old reason
given here — "IM pin 6 is the board's own power feed under S2, so the lane always
reads on" — is **withdrawn**: it assumed a feed decision that is itself now open
(see the 12V-feed note above), and an even earlier claim that the Grey wire is
absent on this bike was a bad probe T-tap.

The lane is free for a reason that does not depend on either: IM pin 6's only
job would be to tell key position **ACC** from **ON**, and **J1850 bus activity
already does that** — measured 2026-08-05, bus mean **0.0013 V in ACC versus
0.4472 V in ON**, three orders of magnitude apart. No wire needed, whichever pin
ends up feeding the board.

So (15,24) goes to the **fuel-level sender (IM pin 11, Y/W)**, which has no path
on this board at all. That *forces* the pin rather than freeing it: fuel is
analog and P4 ADC1 sits on **GPIO 16-23 only**, so (15,24) must land on
**GPIO 22** (J8 row B col 15), not on the columns 1-4 block. The earlier "31"
candidate is dropped.

The lane is decided; the **front end is not** — but the reason has changed, and
the old blocker is void.

**Void:** "blocked on `MEASURE:` the fuel sender's resistance curve, empty to
full", and the reading of 1.4 V as fitting "a resistive sender pulled up inside
the stock cluster (implied `R_pu/R_s = 8.05`)". **There is no resistance
curve.** Measured 2026-08-17 with the cluster unplugged: IM-11 to IM-5 reads
**5.895 kΩ at ~1/8 tank and 5.9 kΩ at full**. **Correction 2026-09-13:** the
restored source records reversed leads only at ~1/8, explicitly not at full;
"symmetric" did not apply to both levels. **The sender is an active module
that drives IM-11 itself** — cluster unplugged, key ON, full tank: **0.6866 V**;
cluster plugged: **0.8540 V**.

**Also void:** "the pull-up-inside-the-cluster pattern is already proven for IM
9 and IM 10". Measured 2026-09-12: **IM-10 is driven by the harness** at ~11 Ω
of source impedance. Only **IM-9** has its pull-up inside the cluster. The
pattern is one lane, not two.

What replaces it, from 2026-08-17 and 2026-09-12:

- Level to voltage, cluster on, engine running, ratio to IM-12: reserve
  (~4.25 L) **0.21831**, full (~18.9 L) **0.07159**; linear fit
  `ratio ≈ 0.2609 − 0.01002 · V[L]`, extrapolated empty **~3.70 V at 14.2 V**
  — above the 3.327 V P4 rail, so the front end must survive it.
- The line **drifts for minutes after key-on**, starting high and decaying
  (3.522 → 2.293 V observed over one sitting).
- Front end: **high-impedance divider or unity-gain buffer**. `VERIFY:` powered
  source impedance; off-state ~5.9k is not that impedance and September's
  drifting A/B/A test did not measure it. Do not connect the 10k/2k7 discrete
  lane without a loading/error budget. Proposed settings:
  RC corner **~10 Hz**, **3V3 clamp mandatory**, firmware **~1 s moving
  average**, continuous ADC **≥ ~1 kHz**, and **filter first, ratio second**
  because the P4 ADC samples channels sequentially.
- The litres-to-volts curve is **deliberately not being hand-measured**. It
  will be built by this board over several tanks, which timestamps every sample
  and captures the settling transient for free.

Direction: `../phases/phase3-cluster.md`.

Fuel is also **ratiometric to IM-12**, not absolute (1.376 V engine stopped vs
1.575 V running, unchanged tank), so whatever front end is built, the firmware
must divide by a measured supply voltage. Details:
[`../../firmware/docs/captures/SESSION-2026-08-05-im-survey.md`](../../firmware/docs/captures/SESSION-2026-08-05-im-survey.md).

## Jumpers (tinned bus wire)

| From | To | Purpose |
|---|---|---|
| (1,3) | (1,1) | 12V IN → +12V rail |
| (1,5) → (3,5) → (3,9) | (4,9) | BUS IN → BUS node |
| (1,7) | (1,11) | GND IN → GND rail |
| (4,3) | (4,1) | Q2 emitter → +12V rail |
| (4,4) | (6,4) | Q2 base → NODE_A |
| (4,5) | (4,6) | Q2 collector → R5 top |
| (6,7) | (6,8) | R4 → Q1 drain |
| (7,8) | (7,11) | Q1 source → GND rail |
| (8,8) | (9,8) | Q1 gate → GATE node |
| (4,9) → (5,9) → (5,6) | (10,6) | BUS → R1 (runs along row 6, under R4) |
| (13,9) | (13,11) | R2 bottom → GND rail |
| (13,6) | (15,6) | NODE_B → comb RX |
| (12,8) | (15,8) | TX node → comb TX |
| (18,2) | (18,1) | transit 12V → +12V rail |
| (18,4) | (18,11) | transit GND → GND rail (down col 18) |
| (1,rr) | (8,rr) | ×6 — input → Ra |
| (11,rr) | (15,rr) | ×6 — node → comb pin |
| (15,rr) | (16,rr) | historical Dz jumper only — do not fit as a B clamp route |
| (11,rr) | (11,gap) | ×6 — node → gap row |
| (14,gap) | (18,gap) | ×6 — Rb → right GND rail |

## Parts count

**As-built inventory, not the option-B shopping list:**

10k ×10 (R6, R4, Rg, R1 + 6× Ra) · 2k7 ×6 (Rb) · 4.7k ×1 (R2) · 1k ×1 (R3) ·
100Ω ×1 (R5) · 7.5V zener ×1 (D1) · ~~3V3 zener ×6 (clamps)~~ — **REJECTED by
measurement 2026-07-31, the six fitted parts were removed; see "Divider
clamps" above** · 2N2907A ×1 · IRLZ44N ×1 · 3-pin screw terminal ×3 · 2-pin ×1.

**Proposed B rework (five discretes, excluding fuel):** replace five Rb with
4.7k; add five D_p + five D_n 1N5819, one R_bleed 200 Ω and the 3V3 conductor;
add oil Rpu 4.7k. Isolate G6. `VERIFY:` new-part locations, ratings and fuel
front end remain open; this is not an assembly release.

## Solder order

1. Resistors, lowest profile first: R6, R4, R5, Rg, R3, R1, R2, then the six Ra
   and the six Rb.
2. D1 only — **band per the placement table**, toward BUS (4,9).
   Do not reinstall the six rejected Dz.
3. Transistors — **verify pinout first** (Q2's middle leg = base by DMM diode
   test; emitter goes up to +12V).
4. Bare-wire rails: +12V row 1, GND row 11, GND col 18.
5. Jumpers per the table. The row-6 BUS run and the (13,8) pass-under sit
   beneath component bodies — dress them flat before fitting anything over them.
6. Screw terminals (tallest) last.

## Ring-out BEFORE applying 12V (mandatory)

DMM in resistance mode; the red probe sources current. Nothing powered, nothing
connected to the bike or the P4.

1. **Rails not shorted:** +12V (row 1) ↔ GND (row 11 / col 18) = **open**. Any
   reading under ~1 kΩ is a fault — stop and find it.
2. **Transistors not shorted:** Q2 E(4,3) ↔ C(4,5) = open. Q1 D(6,8) ↔ S(7,8) =
   open.
3. **BUS ↔ GND = ≈14.7 kΩ** (R1 + R2, with Rpd omitted) with the **red probe on
   BUS (4,9)**, black on GND. Not zero, not open.
4. **D1 orientation:** swap the probes on the same two points — black on BUS,
   red on GND — and the reading must drop well below 14.7 kΩ (D1 forward). If it
   reads low in **both** directions, D1 is shorted; if the low reading appears
   with red on BUS, D1 is **in backwards**.

   > **≈14.7 kΩ in BOTH directions does not by itself mean D1 is missing.**
   > Many DMMs deliberately hold their resistance-range test voltage below ~0.5 V
   > so that semiconductor junctions in the circuit under test stay off — on such
   > a meter D1 never conducts and the swap shows no change whether the part is
   > fitted or not. Step 3's 14.7 kΩ is R1 + R2 and is identical either way, so it
   > cannot break the tie.
   >
   > **Resolve it in diode mode**, which sources ~2–3 V: red on GND / black on BUS
   > must read **~0.6–0.7 V** (D1 forward); red on BUS / black on GND must read
   > **OL** (a 7.5 V zener does not break down at 3 V). R1 + R2 do not interfere —
   > driving diode-test current through 14.7 kΩ would need ~14 V, which the meter
   > cannot supply, so through the resistors alone it reads OL. Only if diode mode
   > is *also* dead in both directions is D1 missing, open, or unsoldered.
   >
   > Note what past evidence can and cannot settle: clean on-bike traffic proves
   > D1 is **not reversed** (a reversed D1 forward-conducts and jams the bus), but
   > says nothing about whether it is **present** — reception works identically
   > without it, just with the GPIO unprotected.
5. **Comb pins:** RX (15,6) ↔ GND = **4.7 kΩ** (R2). TX (15,8) ↔ GND = **11 kΩ**
   (R3 + Rg). GND (15,11) ↔ GND rail = **0 Ω**.
6. **Each divider lane**, one at a time, **before adding B's diodes or oil Rpu**:
   - as-built Ra/Rb only: input ↔ GND **12.7 kΩ**, comb ↔ GND **2.7 kΩ**
   - proposed B Ra/Rb only, G1–G5: input ↔ GND **14.7 kΩ**, comb ↔ GND **4.7 kΩ**
   - input pin ↔ comb pin = **10 kΩ**
   - clamp check: **obsolete.** The six 3V3 clamps are rejected and are being
     removed — see "Divider clamps — REJECTED by measurement" above. On a board
     with the clamps off, the three readings above are the whole lane check.
7. **No bridges between lanes:** with only Ra/Rb connected, distinct comb
   nodes read **Rb + Rb = 5.4 kΩ as-built, 9.4 kΩ after B re-value**, not open,
   through their common ground. A near-zero reading is a bridge. Comb ↔ +12V
   is open only before fitting oil Rpu or rail clamps. `VERIFY:` diode-mode
   checks after fitting D_p/D_n and isolation of the reserved fuel terminals.
8. **Transit terminal:** (18,2) ↔ +12V rail = 0 Ω; (18,4) ↔ GND rail = 0 Ω;
   (18,2) ↔ (18,4) = open.

Only after a clean ring-out apply power — **current-limited bench PSU first,
never the bike**.

## First power-up (bench, current-limited)

1. **Quiescent current, TX idle.** 12 V into the PWR/BUS terminal, limit
   ~200 mA. All figures below are **CALCULATED**, not measured, and assume
   Veb ~ 0.7 V with the rail at 12.0 V.

   At idle TX is low, so Rg (10k gate pull-down) holds Q1 **off**. With Q1 off
   the +12V → R6 → NODE_A → R4 → DRAIN path is **open**, and R6 ties Q2's base to
   the same +12V rail as its emitter, so Veb = 0 and Q2 is off too:

   **True quiescent current = leakage only, ~0 mA.**

   When Q1 *is* on (TX asserted) Q2's base-emitter junction clamps NODE_A near
   11.3 V — it does *not* sit at the unloaded R6/R4 midpoint of 6 V:

   - I(R4) = 11.3 V / 10 kΩ ≈ **1.13 mA**
   - I(R6) = 0.7 V / 10 kΩ ≈ **0.07 mA**
   - I(base) = I(R4) − I(R6) ≈ **1.06 mA**

   The diagnostic inversion is the whole point of the number:

   | Measured current on the +12V feed, TX idle | Meaning |
   |---|---|
   | ~0 mA (leakage) | **Correct.** Q1 off, Q2 off, bus not driven. |
   | ~0.6–1.1 mA | **FAULT: Q1 is stuck on.** Q2 is being driven and will jam the vehicle bus. **Do not connect to the bike.** |

   An earlier revision of this doc quoted ~0.6 mA (12 V / 20 kΩ) as the expected
   *quiescent* draw. That figure is not quiescent — it is the signature of the
   stuck-on-Q1 failure mode.

2. **Divider outputs — AS-BUILT bare divider only.**

   **Do not use this procedure for B:** first verify its 3V3 conductor, bleeder
   and diode routing, then power 3V3 before testing powered clamp levels. G6 is
   retired; leave fuel disconnected. `VERIFY:` B's full powered/unpowered
   acceptance procedure, including oil Rpu, remains to be written.

   **Setup.** A lane needs nothing but its own input pin and GND — input (1,rr) →
   Ra → node (11,rr) → comb (15,rr), and from the node Rb to the GND rail. It
   shares only ground with the +12V rail, Q1, Q2 and the bus. **So this test is
   done on an otherwise unpowered board:** supply + on the lane's input pin,
   supply − on board GND. Fewer variables.

   **Supply current limit.** A lane is 10k + 2k7 = 12.7 kΩ end to end and draws
   0.71 mA at 9 V, 0.94 mA at 12 V, 1.10 mA at 14 V. Set the limit to **20 mA**
   for one lane, **50 mA** if feeding all six at once. Enough for normal
   behaviour, far too little to damage anything on a mistake. **If the supply
   goes into CC, that lane has a short** — stop and go back to the ring-out.

   Expected, with the clamps removed (see "Divider clamps" above):

   | Input | Comb pin | Note |
   |---|---|---|
   | 12.0 V | **2.551 V** | engine off, key on |
   | 14.4 V | **3.061 V** | charging — the worst case |
   | 9 V | **1.913 V** | cranking brown-out; reads low, not a fault |

   ESP32-P4 DC limits, from the datasheet: **absolute maximum on any pin
   −0.3 … 3.6 V**, **VIH = 0.75 × VDD → 2.475 V minimum at 3.3 V**, VIL =
   0.25 × VDD → 0.825 V maximum. So 3.061 V at charging voltage leaves ~0.5 V of
   headroom at the top, and 2.551 V at 12 V leaves only **76 mV** at the bottom —
   the lane stops reading a guaranteed HIGH below **11.64 V** of input.
   **Verify at 14.4 V before the comb ever touches the header.**

   **On a board with the clamps still fitted, this test reads low and
   nonlinear** — 1.8 / 2.16 / 2.3 V at 9 / 12 / 14 V, ratio falling with input.
   That is the rejected-clamp signature, not a divider fault. See "Divider
   clamps — REJECTED by measurement" above.
3. **TX idle:** with the TX comb pin floating or low, the bus node must sit
   recessive — Rg holds Q1 off, so Q2 is off. Confirm no current is being sourced
   into the bus node.

4. **Rail joint test (1 A) — DONE 2026-07-31, PASSED at 2 mV.**

   > **Result: 2 mV across (1,3) → (18,2) at 1 A = 2 mΩ for the whole path**
   > (conductor + both jumpers + both screw joints), against a >20 mV reject
   > threshold. Passes with a 10× margin; nothing needs re-flowing. A low reading
   > here is trustworthy even if the 4-wire sensing was imperfect, because sensing
   > through the current-carrying leads *adds* lead drop and inflates the number.
   > The only way to fake a low reading is for the source not to have actually
   > been at 1 A. **Step 5 below still applies: re-check after the first heat
   > cycle.**

   Method, for the repeat and for any rebuild:

   Terminals (1,3) and (18,2) are the same net, reaching the rail through the
   jumpers at `j1850_signal_board.py:81` and `:129`. So put a bench PSU in
   **constant-current mode at 1 A directly across those two terminals**.
   Compliance voltage will be ~10 mV — far below Veb — so Q2, R6 and everything
   else stay off. No 12 V is applied anywhere and nothing on the board is at risk.

   Measure **4-wire style**: force the 1 A through the screw terminals and sense
   with a **separate** probe pair, DMM on **mV DC**. A 2-wire ohmmeter cannot
   resolve single milliohms — on the resistance range it will read "0.0 Ω, fine"
   and tell you nothing.

   | Sense across | Covers | Expect |
   |---|---|---|
   | (1,1) → (18,1) | rail conductor only | a few mV |
   | (1,3) screw → (18,2) screw | conductor + both jumpers + both screw joints | a few mV |
   | **the difference** | **the joint resistance** | ~0 |

   **Interpretation: >20 mV across (1,3)→(18,2) at 1 A means a bad joint, not a
   thin wire** — the conductor cannot account for more than ~7 mV even thin and
   hot. **Re-flow, don't re-wire.**

5. **Screw terminals.** Torque both 12V terminals, then **re-check step 4 after
   the first heat cycle** — screw terminals on solid wire relax, and on a
   motorcycle that is the live failure mode in this path.

> **Bench self-sniff needs a temporary Rpd.** Rpd is omitted on this board, so
> on an isolated bench the bus has no defined recessive-LOW and loopback
> self-sniff will misbehave. Tack ~10k from BUS (4,9) to GND for bench work and
> **remove it before installing on the bike** — the vehicle's other nodes hold
> recessive.
