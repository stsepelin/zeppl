# Signal board v4 — perfboard build (18x24 pad-per-hole, bike build)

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
  G6 "ignition" is deliberately unassigned. See the P4 comb table below.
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
  -> D2 SB560 -> TVS1 P6KE16A -> mini560 (5.0 V) -> D4 XL74610 -> P4 header 5V
```

- **(1,3) "12V" on the left PWR/BUS terminal = INPUT** — from the harness tap.
- **(18,2) "12V" on the right terminal = OUTPUT** — onward to the power board.
- Both sit on the **same net**. **Never wire both to a source** — that parallels
  two feeds on one rail.
- **The power board sources nothing back.** There is no wire from it to here.
- **F1 is not a part of either board.** It is a harness part.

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

### Divider lanes (x6)

Each lane is identical. `rr` is the lane row, `gap` the adjacent empty row that
carries Rb horizontally:

| Lane | Signal | Input pin | Lane row `rr` | Gap row |
|---|---|---|---|---|
| G1 | turn L | (1,12) | 12 | 13 |
| G2 | turn R | (1,14) | 14 | 15 |
| G3 | high beam | (1,16) | 16 | 17 |
| G4 | neutral | (1,20) | 20 | 19 |
| G5 | oil | (1,22) | 22 | 21 |
| G6 | ignition | (1,24) | 24 | 23 |

Per lane: input (1,rr) → **Ra 10k** (8,rr)→(11,rr) → **node (11,rr)** → comb pin
(15,rr). From the node, (11,rr)→(11,gap) → **Rb 2k7** (11,gap)→(14,gap) →
(18,gap) on the GND rail. The **3V3 clamp** hangs off the comb pin through a
short jumper: (15,rr)→(16,rr), zener (16,rr)→(18,rr) to the GND rail.

### Divider clamps — REJECTED by measurement (2026-07-31)

> **The six Dz 3V3 clamps do not work in this circuit and are being removed.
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
12.0 V is **65 mV**, the margin at 14.4 V is 547 mV below the pin maximum, and
3.6 V is not reached until **17.0 V**. Below ~11.7 V of battery every one of the
six lines reads LOW regardless of what the vehicle is asserting. Cranking is
therefore a guaranteed dropout, which is acceptable — but a weak battery at idle
is the same failure, and that is not.

**The 16 V point sharpens the ratio-window argument.** Taking 16.0 V as the
highest input the lane must survive without exceeding the 3.6 V pin maximum, the
ratio must be **≤ 3.6/16.0 = 0.225**. Taking 11.0 V as the lowest input at which
a valid HIGH is still required, the ratio must be **≥ 2.475/11.0 = 0.225**. Those
two bounds meet at a single point. **There is no bare-divider ratio that
satisfies both**, which is the engineering case for option B and not a matter of
taste. Option A is viable only because it deliberately abandons the low end.

`MEASURE:` the resistors' tolerance class is not recorded anywhere in this
project, so the other five lanes must not be assumed to match this one. After all
six clamps are off, measure each lane at **12.0 V** and require **≥ 2.48 V**;
a lane below that has its Ra/Rb at the wrong end of tolerance and needs its own
decision.

`MEASURE:` the actual HIGH voltage present on each of the six discrete wires at
the IM connector on the bike. The divider is sized from battery voltage, but
these lines are driven through vehicle switches and lamp circuits that may sit
below the rail. With only 65 mV of headroom at 12.0 V, a 0.5 V drop upstream is
enough to lose HIGH entirely — and nothing in this project has measured it.

**Take that measurement with the ignition ON and the engine NOT running — that
is the case that decides between A and B.** The 547 mV of headroom at 14.4 V is a
comfortable-looking number about the wrong operating point. Neutral and oil
pressure have to read correctly with the engine stopped, and hazards have to work
with the engine stopped, so a resting battery at 12.4–12.6 V *is* a normal
operating condition for these six lines, not an edge case. At 12.5 V the node
sits at 2.65 V, i.e. **about 175 mV above VIH before any upstream drop is
subtracted**. That, and not the charging case, is option A's real margin.

**Option B is not "option A plus a diode" — it is a different divider.** Adding a
Schottky while leaving Ra/Rb at 10k/2k7 buys transient protection and nothing
else; the 65 mV margin is untouched, because a clamp on top does not change the
ratio underneath. The value of B appears only when Rb is re-valued *because* the
clamp has removed the upper constraint: with Rb 4.7k the ratio becomes 0.3197,
the node sits at 2.88 V even at a 9 V cranking dip, and everything above ~11 V
simply rests against the clamp at ~3.45 V. Clamp current at 16 V is ~0.5 mA per
lane, ~3 mA for six — nothing for the 3V3 rail to absorb.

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

#### Two options, both recorded; A is the current direction

**Option A — remove the six Dz and fit nothing in their place.**
*(current direction as of 2026-07-31)*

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
  and leaks nanoamps below that, so it does not load the divider at all — which
  is exactly what the zener failed to do.
- **It also fixes the ratio problem, which is the real argument for it.** With
  the top end handled by a clamp, Ra/Rb can be chosen for the low end alone. With
  a bare divider they cannot: reaching ≥ 2.475 V at an 11 V input needs a ratio
  ≥ 0.225, while staying under 3.6 V at a 15.5 V input needs ≤ 0.232 — **a
  window narrower than the tolerance of the resistors themselves.**
- **Caveat to settle before adopting.** With 3V3 unpowered and 12 V live on the
  discretes, each Schottky forward-feeds the 3V3 rail through its 10 kΩ Ra:
  roughly 1.2 mA per lane, ~7 mA for six. Both rails come up together off the
  same ignition-switched feed, so this is a power-up transient rather than a
  steady state — but it is a back-powering path and must be confirmed harmless
  on the actual board.

**Deliberately not decided here:** whether 10k/2k7 stays at all. Option A leaves
76 mV of VIH margin at 12 V. That is a separate question from the clamps, and it
is the owner's call.

### `MEASURE:` OPEN — are the ground-switched lanes actually driven?

**This may matter more than the A/B divider choice, because neither option
addresses it.**

Neutral is measured **active-LOW** (2026-07-24), and oil is very likely
ground-switched too. On a ground-switched lamp circuit the **pull-up is the lamp
inside the STOCK cluster** — the cluster this project removes.

If, with the stock cluster unplugged, such a wire **floats** in its inactive
state instead of sitting near 12 V, then the 10k/2k7 divider drags the node to
ground and **"neutral engaged" becomes indistinguishable from "cluster
absent"** — the lane reads the same in both cases and the signal is worthless.

Neither option A nor option B fixes this: both are dividers *down* from a driven
source, and a floating source has nothing to divide. The fix, if needed, is a
**pull-up to 12 V**, which is a different change from either. **Not implemented
in software or in the schematic — this is the question, not the answer.**

**Bench test (at the IM connector, stock cluster UNPLUGGED, ignition ON, engine
NOT running):**

1. For each of the six wires, measure to ground in **both** states (e.g. neutral
   engaged and a gear selected; beam high and low). Record both.
2. Then hang a **10 kΩ resistor from the wire to ground** and measure again in
   the same two states.

| Result | Meaning |
|---|---|
| Voltage barely moves with the 10 kΩ fitted | The wire is **genuinely driven** — the divider is fine as designed. |
| Voltage **collapses** with the 10 kΩ fitted | **High impedance / floating.** That lane needs a pull-up to 12 V, and neither divider option covers it. |

    MEASURE: turn L  ___ V / ___ V ; with 10k: ___ V / ___ V
    MEASURE: turn R  ___ V / ___ V ; with 10k: ___ V / ___ V
    MEASURE: beam    ___ V / ___ V ; with 10k: ___ V / ___ V
    MEASURE: neutral ___ V / ___ V ; with 10k: ___ V / ___ V
    MEASURE: oil     ___ V / ___ V ; with 10k: ___ V / ___ V
    MEASURE: ignition ___ V / ___ V ; with 10k: ___ V / ___ V

Until this is measured, a lane reading "on" with the stock cluster out cannot be
distinguished from a lane reading nothing at all.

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
| Rb ×6 | 2k7 | (11,gap) | (14,gap) | node → (jumper to GND) |
| Dz ×6 | 3V3 zener | (16,rr) **cathode/band** | (18,rr) anode | node side → GND |

### Zener orientation — D1 first, it is the dangerous one

**Both types have the band (cathode) on the *signal* side.** But the two are not
the same severity, and this doc used to read as if they were:

1. **D1 (7.5 V, BUS clamp) — sits on the vehicle bus.** Band faces **BUS**
   (the top lead, (4,9)); anode to the GND rail at (4,11). **Backwards, D1
   forward-conducts and pins the bike's J1850 bus at ~0.7 V — it jams the bus**,
   taking the stock cluster and every other node down with it.
2. **The six 3V3 clamps — divider outputs only.** Band faces the **comb pin**
   side (the col-16 lead, (16,rr)); anode to the GND rail at col 18. Backwards is
   a *local* fault: the clamp forward-conducts and pins that one input at ~0.7 V,
   silently killing it. Not destructive, not bus-affecting.

**Mandatory: DMM diode-test all seven zeners, D1 FIRST, before any power is
applied.** This is a verification step, not a redraw item. The drawing source was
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
| **3p harness B** (left) | (1,20) neu · (1,22) oil · (1,24) ign | discrete inputs, pitch-2 |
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
| (15,24) | ignition | **unassigned** | IM 6 (Grey) | — | — (see below) |

**Five lanes are assigned; the sixth is not.** The five sit in J8 columns 1-4,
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

**Why (15,24) "ignition" has no GPIO.** IM pin 6 is the board's own power feed
under split point S2, so the lane can only ever read "on" while the board runs —
no information. The standing proposal is to repurpose it for the **fuel-level
sender (IM pin 11, Y/W)**, which has no path on this board at all. That *forces*
the pin rather than freeing it: fuel is analog and P4 ADC1 sits on **GPIO 16-23
only**, so (15,24) would have to land on **GPIO 22**, not on the columns 1-4
block. The earlier "31" candidate is dropped. Blocked on
`MEASURE:` the fuel sender's resistance curve, empty to full — no divider values
are proposed, because there is no ohm range to size them against. Direction:
`../phases/phase3-cluster.md`.

The six divider GPIOs are **not yet chosen**. Pick from the free header pool in
`../../firmware/docs/PINS.md`, confirm each physically with the bench
pin-wiggle test, then record them there and here. Do not guess them from the
header silkscreen order.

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
| (15,rr) | (16,rr) | ×6 — comb pin → clamp (keeps the pin hole free) |
| (11,rr) | (11,gap) | ×6 — node → gap row |
| (14,gap) | (18,gap) | ×6 — Rb → right GND rail |

## Parts count

10k ×10 (R6, R4, Rg, R1 + 6× Ra) · 2k7 ×6 (Rb) · 4.7k ×1 (R2) · 1k ×1 (R3) ·
100Ω ×1 (R5) · 7.5V zener ×1 (D1) · ~~3V3 zener ×6 (clamps)~~ — **REJECTED by
measurement 2026-07-31, the six fitted parts are being removed; see "Divider
clamps" above** · 2N2907A ×1 · IRLZ44N ×1 · 3-pin screw terminal ×3 · 2-pin ×1.

## Solder order

1. Resistors, lowest profile first: R6, R4, R5, Rg, R3, R1, R2, then the six Ra
   and the six Rb.
2. Zeners — **band per the placement table**: D1 band up, toward BUS (4,9); each
   clamp band toward col 16, away from the GND rail.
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
6. **Each divider lane** (all six, one at a time):
   - input pin (1,rr) ↔ GND = **12.7 kΩ** (Ra + Rb)
   - comb pin (15,rr) ↔ GND = **2.7 kΩ**, red probe on the comb pin
   - input pin ↔ comb pin = **10 kΩ**
   - clamp check: **obsolete.** The six 3V3 clamps are rejected and are being
     removed — see "Divider clamps — REJECTED by measurement" above. On a board
     with the clamps off, the three readings above are the whole lane check.
7. **No bridges between lanes:** every divider comb pin ↔ every other divider
   comb pin = open. Every comb pin ↔ +12V rail = open.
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

2. **Divider outputs.**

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
