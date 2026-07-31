# Power board — module findings, orientation rules, and as-built state

> **Status: 2026-07-31.** Both boards (`j1850_signal_board` v4 and the 12V→5V
> power board) are **physically soldered**. This document records what was
> *measured or read off the parts*, what changed in the design as a result, and
> what is still unknown. It is deliberately separate from
> [`bike-power-injection.md`](bike-power-injection.md) (the design
> doc) and [`bike-power-chain.bom.md`](../../../docs/schematics/bike-power-chain.bom.md)
> (the BOM) — those describe the chain as designed; this one records the parts as
> they actually arrived and the board as it actually got built.
>
> **Nothing in this document was inferred from photographs of the built board.**
> Where the as-built wiring is concerned, the only acceptable source is a
> continuity ring-out with a DMM on the actual board. See §7.

---

## 1. mini560 buck module — as received

Characterised from photographs of both sides plus caliper measurement.

| Property | Finding |
|---|---|
| Pads | **IN+ / IN−** at one short end, **OUT+ / OUT−** at the other; **two plated holes per pad**. Plus a separate single-hole **EN** pad. |
| EN pad | **Left unconnected.** The module produces output on the bench with EN floating, which confirms it is pulled up internally. |
| Component side | 4R7 inductor, four input MLCCs, one 8-pin IC. |
| Trimpot | **NONE.** There is no adjustment element anywhere on the module. |
| Voltage marking | **NONE.** Nothing on either side states 5 V / 9 V / 12 V. |
| Size (caliper) | **17.9 mm wide × 30.0 mm long.** Pad holes start right at the board edge; pad length 4.6 mm. |

### 1.1 Consequence: the output is FIXED, and that changes three things

**(a) "Set the trimpot to 5.00 V" no longer exists.** It is replaced by an
**acceptance test**. The module can only be accepted or rejected — never set.

Measure the mini560 output (before D4) at three points:

| Condition | Requirement | Measured 2026-07-31 |
|---|---|---|
| No load | 4.75 … 5.25 V | **4.9 V** ✅ |
| ~1 A load | 4.75 … 5.25 V | **4.9 V** ✅ |
| Briefly ~2 A | 4.75 … 5.25 V | **4.9 V** ✅ |

- Below 4.75 V at 2 A → the module is scrap, fit another one.
- ~9 V or ~12 V at any point → **wrong version of the module**, scrap it.

> **CLOSED 2026-07-31 — the module is a 5 V version and it is accepted.** All
> three points read **4.9 V**, i.e. **no measurable droop at all** from no-load to
> 2 A, which means the regulator stays in closed-loop regulation across the whole
> range rather than running into a limit. The "which version is this?" question
> (§8) is therefore answered **by measurement**: 5 V.

**(b) This measurement must happen BEFORE the P4 is connected.** With no
marking on the part, measuring the output is the *only* thing standing between a
mis-shipped 9 V or 12 V module and a dead ESP32-P4.

**(c) The SS34 Schottky fallback for D4 is dead.** That path required setting the
buck to **5.35 V** to compensate the Schottky's ~0.35 V drop. A fixed-output
module cannot be set to 5.35 V. Therefore:

> **D4 = XL74610 ideal-diode module is now MANDATORY, not "primary/preferred".**
> There is no fallback part for D4 in this design any more.

### 1.2 Still unmeasured on the mini560

- `MEASURE:` hole-to-hole spacing *within* one pad
- `MEASURE:` centre-to-centre **IN+ ↔ IN−** across the 17.9 mm width
- `MEASURE:` **IN pad ↔ OUT pad** along the 30.0 mm length
- `MEASURE:` **which long edge carries the `+` pads.** The 18×24 drawing states
  this as an **assumption**. If the assumption is wrong, the whole board layout
  mirrors. Now answerable directly on the built board.

---

## 2. D4 — XL74610 ideal-diode module — as received

| Property | Finding |
|---|---|
| Terminals | **Exactly two**, one at each short end. Each is a wide plated pad with **three holes**. All three holes of a terminal carry current. |
| Ground pad | **NONE, on either side.** Nothing on this module ties to the GND network. |
| Component side markings | "AGM403A1 / S1133" (the MOSFET) and "48 TI / ZD5K" (the TI LM74610). |
| IN/OUT lettering | **NONE.** |

### 2.1 Why there is no ground pad — question closed

The LM74610 is **groundless by design**, and its zero quiescent current follows
from exactly that: the internal charge pump runs off the forward drop across the
MOSFET and drives the gate relative to the transistor's **source**. There is no
ground reference to bring out. A missing GND pad on this module is not a defect
and not a variant — it is the part working as specified.

*(The earlier `bike_power_perfboard` drawing had a D4 "GND" pin and a jumper from
it to the ground bus. Both are wrong and are deleted in the 18×24 redraw.)*

### 2.2 Orientation — the only readable cue is the silkscreen diode symbol

There is no lettering, so orientation reads **only** from the silkscreen diode
symbol: the triangle/arrow sits at the **anode**, the bar at the **cathode**.

> **The bar faces the end that has the mounting hole.**
> → **mounting-hole end = OUT = cathode → `VCC_5V`**
> → **opposite end = IN = anode ← mini560 VOUT**
> The arrow tip therefore points *at* the mounting hole.

**Confirm before soldering** — DMM diode test:

- red probe on IN, black on OUT → **~0.3–0.5 V** (the MOSFET body diode)
- reversed → **open**

Then **paint-mark the OUT end** so the orientation survives handling.

### 2.3 Still unmeasured on D4

- `MEASURE:` hole spacing within one terminal triple
- `MEASURE:` top-row ↔ bottom-row (terminal ↔ terminal) spacing
- `MEASURE:` overall L × W
- `MEASURE:` hole diameter

The 18×24 drawing shows D4's area as a **dashed RESERVED AREA, explicitly not a
measured footprint**. Photo-derived estimates exist but were deliberately kept
out of every repo document and are kept out of this one too.

---

## 3. Polar-part orientation rules (all three, together)

Three polarised parts, and **they do not all follow the same rule**. Coordinates
below are on the 18×24 layout.

### 3.1 D2 SB560 — "arrow WITH the current"

Band = cathode. Current flows from the unbanded end (anode) to the band.

- **(4,2) = anode → (9,2) = cathode. Band faces right**, toward the
  protected-12V node.
- Diode test: red on (4,2), black on (9,2) → **~0.2–0.4 V** (Schottky, below
  silicon). Reversed → open.
- **Fitted backwards, the board simply does not power up.** Cheap mistake.

### 3.2 TVS1 P6KE16A — the OPPOSITE rule, "against the current"

A unidirectional TVS works in **reverse bias**.

- **Cathode/band UP to the +rail: (10,3) = cathode/band, (10,6) = anode → GND bus A.**
- Normally 12–14 V sits below the 16 V standoff, so it is off. On load dump it
  avalanches in reverse and clamps at ~26 V.
- On-board check: red on (10,3), black on (10,6) → **open in both directions**.
  **~0.7 V one way = it is in backwards** — remove and re-fit.

> **Fitted backwards, the TVS becomes a forward-biased silicon diode at
> ~0.7–1 V across the 12 V input = a near-short at power-on.** This is the most
> expensive orientation error on the board: D2 or D4 backwards means "doesn't
> work"; TVS1 backwards means smoke.

### 3.3 D4 XL74610 — see §2.2

Mounting-hole end = OUT = cathode.

### 3.4 CLOSED — the TVS is P6KE16A (unidirectional), as specified

Polarity only matters for the **unidirectional** part. The BOM specifies
**P6KE16A** (`A` without `C` = unidirectional).

**Read off the body by the owner, 2026-07-31: `P6KE16A`.** It is the BOM part,
there is no substitution, and **§3.2 applies in full** — the part is polarised,
band/cathode goes to the +rail, and fitting it backwards shorts the 12 V input.

Consequence for the bench check: on the board, diode mode across TVS1 must read
**open in both directions**. A ~0.7 V reading in one direction means it is in
backwards. *(For the bidirectional `P6KE16CA` that check would prove nothing —
it reads open either way. That ambiguity is now gone.)*

---

## 4. Layout change: 24×12 is dead, 18×24 replaces it

The original perfboard layout targeted a 24 × 12 hole field (58.4 × 27.9 mm).

**The mini560's measured 30.0 mm length does not fit into 27.9 mm in any
orientation.** The 24×12 layout is unbuildable and is superseded by:

> **18 columns × 24 rows (50 × 70 mm perfboard).**

### 4.1 Neither module press-fits into the perfboard grid

- The mini560's `+`/`−` pad centres sit roughly **half a 2.54 mm pitch off** the
  grid.
- D4's in-terminal hole spacing is **not a multiple of 2.54 mm**.

Therefore **both modules are surface-mounted** — double-sided tape, or hot glue
plus a cable tie — and joined to yellow landing holes with short wire links. D4
additionally gets a screw through its mounting hole.

### 4.2 Routing decisions worth remembering

Two routing choices exist specifically to avoid wires crossing bare ground wire,
and both became explicit continuity checks:

- **GND bus A is truncated at column 10** so the +12 V riser in column 12 passes
  clear of it. → check **GND bus A (e.g. (8,6)) ↔ riser (12,4) = open**.
- **The OUT terminal's GND drop runs down column 18**, the one fully free
  column, so it never enters D4's reserved area. → check
  **D4 (either terminal) ↔ GND = open**.

Plus the critical one: **IN 12V (2,2) ↔ OUT 5V (16,2) = open**.

### 4.3 C_bulk

Two holes at (17,5) and (17,7) (5.08 mm apart) are **reserved and left empty**.
The 5 V-rail bulk cap value is **`MEASURE:`/unspecified** in the BOM and is not
invented here.

---

## 5. Power board bench acceptance — **PASSED 2026-07-31**

The power board was taken through the bench sequence on a current-limited 12.0 V
supply, with the P4 disconnected throughout. Results, as reported by the owner:

| Step | Check | Result |
|---|---|---|
| Ring-out | shorts/opens across all power-board nodes: grounds common; `IN 12V ↔ IN GND` open; **`IN 12V ↔ OUT 5V` open**; protected-12V ↔ GND open; any D4 terminal ↔ GND open; bulk-cap holes empty | **OK** |
| mini560 output (before D4) | 4.75…5.25 V at no load, ~1 A, briefly ~2 A | **4.9 V / 4.9 V / 4.9 V** — accepted (§1.1) |
| Output after D4, no load | ≈ same as before D4 (ideal-diode drop is tens of mV) | **OK** — D4 is oriented correctly and fully soldered |
| ~1 A load | output stays in window; nothing runs hot; **TVS1 not warm** | **OK** |
| Reverse polarity at the input terminal, 1.5 A limit | output strictly 0 V, current ≈ 0 | **output ≈ −0.5 mV, current ≈ −0.5 mA** — D2 blocks |

Two readings worth keeping for later comparison:

- **No droop from no-load to 2 A** (4.9 V throughout). Any future reading that
  *does* droop is a change in the hardware, not normal behaviour.
- **~0.5 mA reverse leakage** under reverse polarity is **D2's own Schottky
  reverse leakage**, in line with an SB560 at room temperature — not a defect, and
  far too little to start the mini560. Schottky leakage rises steeply with
  temperature, which is irrelevant here because reverse polarity is a fault
  condition lasting seconds, not an operating mode.

**Status: the power board is accepted as a standalone unit.** What this does *not*
cover: the as-built netlist is still the owner's hand-written ring-out (§7), and
nothing about the signal board or the joined system is implied by these results.

---

## 6. Blocking gates

1. **F1 (2 A blade fuse, inline holder) — FITTED. Gate CLOSED 2026-07-31.**
   Specified and now installed inline in the harness at the IM pin-6 tap, upstream
   of the signal board. The earlier deviation — v4 drawing from pin 6 unfused,
   backed only by the vehicle's own IM-circuit fuse — is resolved.
   *(No vehicle fuse rating is recorded anywhere in this project. Do not invent
   one.)*

2. **The 1 A constant-current rail joint test — DONE. Gate CLOSED 2026-07-31.**
   1 A forced through the signal board's row-1 rail; the drop across
   **(1,3) → (18,2)** measured **2 mV = 2 mΩ** for the whole path (conductor +
   both jumpers + both screw joints). The reject threshold is **>20 mV**, so this
   passes with a 10× margin and nothing needs re-flowing.
   *(A low reading here is trustworthy even if the 4-wire sensing was imperfect:
   sensing through the current-carrying leads adds lead drop, which inflates the
   number. The only way to fake a low reading is for the source not to have
   actually been at 1 A — the supply must have been in CC showing 1.00 A.)*
   Reference figures for the drop at 1 A: 0.4 mm wire → 5.8 mV, 0.6 mm → 2.6 mV,
   0.8 mm → 1.4 mV; a thin-and-hot 0.4 mm at 60 °C ≈ 6.7 mV.
   **Re-check once after the first heat cycle** — screw terminals on solid wire
   relaxing is the live failure mode in this path on a motorcycle.
   `MEASURE:` the rail wire diameter with a micrometer — the placeholder is live
   in `j1850_signal_board.md` and in the `HARDWARE.md` BOM row.

3. **OPEN — the six divider clamps are rejected and have not yet been removed.**
   Not a safety gate: the fitted clamps hold every lane *below* the pin maximum.
   It is a functionality gate — with them in place the six discretes never reach a
   valid logic HIGH. Full measurement record, reasoning, and both fix options are
   in
   [`../../../docs/schematics/j1850_signal_board.md`](../../../docs/schematics/j1850_signal_board.md)
   under "Divider clamps — REJECTED by measurement (2026-07-31)". **Current
   direction: option A, remove them and fit nothing.**

---

## 7. As-designed vs as-built — the honest gap

The 18 × 24 drawing (`docs/schematics/bike_power_perfboard.py`) was produced as a
**plan**. The board has since been built, and the physical arrangement of the
built board **visibly differs** from that drawing — module placement and terminal
positions are not the same.

**Consequences, stated plainly:**

- `bike_power_perfboard.py` is now an **as-designed** document describing a board
  that was **not built to it**. It should not be read as a record of the hardware.
- **The as-built netlist does not exist yet, and cannot be produced from
  photographs.** Any claim about what connects to what on the built board must
  come from a DMM ring-out performed on the board itself.
- Until that ring-out exists, every continuity check in §4.2 and in the build/bench
  plan is written against *drawing* coordinates and must be re-expressed against
  the built board's actual nodes before it can be executed.

**Recommended resolution (owner's call):** ring out the built board, record the
result as an as-built netlist, and then decide whether to (a) redraw
`bike_power_perfboard.py` to match the build, or (b) keep the drawing as the
design intent and add a separate as-built section. **Do not silently edit the
drawing to look like the photos.**

---

## 8. What is still open, and whose call it is

**Awaiting measurement (owner, on the built board):**
mini560 within-pad hole spacing, IN+↔IN− centres, IN↔OUT pad spacing, which long
edge carries `+`; all four D4 dimensions; the rail wire diameter.

**Closed 2026-07-31:**
- The TVS body reads **P6KE16A** — unidirectional, the BOM part, polarised (§3.4).
- **F1 2 A inline is fitted** (§6).
- **The mini560 is a 5 V version and is accepted** — 4.9 V at no load, 1 A and
  2 A (§1.1).
- **The power board passed bench acceptance as a standalone unit** (§5).
- **The 1 A rail joint test passed at 2 mV = 2 mΩ** for the whole
  (1,3) → (18,2) path, against a >20 mV reject threshold (§6 gate 2).
- **The six 3V3 divider clamps are rejected by measurement, and the rejection is
  confirmed by removal.** The parts themselves are in spec; the circuit around
  them is wrong — the divider feeds only ~1 mA, five times below the zener's IZT,
  so the knee opens at 2.2–2.6 V, *below* the 2.475 V VIH it exists to protect.
  With one clamp desoldered the same lane measured **1.91 / 2.54 / 2.97 / 3.39 V
  at 9 / 12 / 14 / 16 V** — a flat ratio of **0.2120 ± 0.0003**, within one DMM
  count of the design expectation at every point. The resistors were never the
  fault. Full record in `docs/schematics/j1850_signal_board.md`, "Divider clamps
  — REJECTED by measurement (2026-07-31)".

**Deliberately left open, owner decides:** pin 6 double duty (options O1/O2/O3 in
`docs/phases/phase3-cluster.md`); the six divider GPIO assignments; the 5 V-rail
bulk cap value; **which clamp fix to build — option A (remove the clamps, keep
the bare 10k/2k7 divider, accept that HIGH is only reached above 11.67 V of
input) or option B (Schottky from each node to the P4's 3V3 rail, which allows a
higher ratio and a real clamp)** — current direction is A, both are recorded;
and, tied to that, **whether 10k/2k7 stays at all**. With the ratio now measured
at 0.2120, a bare divider must satisfy ratio ≥ 2.475/11.0 = **0.225** to hold
HIGH at 11 V *and* ratio ≤ 3.6/16.0 = **0.225** to stay under the pin maximum at
16 V — the two bounds meet at a single point, so no bare-divider ratio satisfies
both. Option A is viable only because it deliberately gives up the low end.
Two things that were not obvious until the options were drawn out:
**(a) B is not "A plus a diode"** — a Schottky over an unchanged 10k/2k7 buys
transient protection and nothing else, because a clamp on top does not change the
ratio underneath; B pays off only when Rb is re-valued (4.7k → ratio 0.3197,
2.88 V even at a 9 V cranking dip) *because* the clamp removed the upper
constraint. **(b) There is no 3V3 anywhere on the signal board** — the comb is
RX/TX/GND plus six outputs and the rejected clamps went to ground, so B costs a
new conductor from the P4 header into the inter-board loom. Both options are
drawn with their figures in `docs/schematics/discrete_divider_options.svg`.
**The decision is gated on one measurement:** the real HIGH level on the six
wires at the IM connector **with the ignition on and the engine stopped** — the
operating point where neutral, oil and hazards must still read correctly, and
where a 12.4–12.6 V resting battery leaves A only ~175 mV before any upstream
drop. The 547 mV of headroom at charging voltage is the wrong number to judge by.

**Still unspecified — do not invent:** the 5 V-rail bulk cap, the DTM mating half,
the tinned bus wire part number, and any vehicle fuse rating.

---

## 9. Facts carried forward from earlier work (unchanged, for context)

- **Topology, split point S2:** IM pin 6 (Grey) → **F1 2 A blade, inline in the
  harness** → signal board PWR/BUS (1,3) → row-1 rail, cols 1..18 (Q2 emitter taps
  at (4,3)) → transit (18,2) → power board IN → D2 SB560 → TVS1 P6KE16A → mini560
  → D4 → P4 header J8 pin 40 = 5 V.
- The signal board is **fused but NOT reverse-protected** — D2 is downstream, on
  the power board. A reversed feed reaches the row-1 rail and Q2's emitter with no
  protection at all.
- **Current budget:** ~1.0 A continuous / ~2.0 A peak at 5 V ≈ ~0.5 A / ~1.0 A on
  the 12 V side.
- **Signal-board quiescent current: ~0 mA is correct. ~0.6–1.1 mA means Q1 is
  stuck on — do not connect that board to the bike.**
- **Divider outputs — design intent, NOT what the built board does:** 2.551 V @
  12 V / 3.061 V @ 14.4 V / 1.913 V @ 9 V for a bare 10k/2k7 divider. The board as
  built measures **1.8 / 2.16 / 2.3 V at 9 / 12 / 14 V** on all six lanes, because
  the fitted 3V3 clamps conduct softly well below their rated voltage. Those
  design-intent figures only become true once the clamps are removed — **confirmed
  2026-07-31**: with one clamp off, the same lane read 1.91 / 2.54 / 2.97 / 3.39 V
  at 9 / 12 / 14 / 16 V, a flat 0.2120 ratio.
- **ESP32-P4 GPIO DC limits, confirmed from the datasheet** (Tables 5-1 and 5-4,
  `documentation.espressif.com/esp32-p4_datasheet_en.pdf`): absolute maximum
  voltage on any pin **−0.3 to 3.6 V**; **VIH = 0.75 × VDD → 2.475 V** at
  VDD = 3.3 V; **VIL = 0.25 × VDD → 0.825 V**; VOH ≥ VDD − 0.1 V; VOL ≤ 0.1 V.
  These are measured limits from the primary document, not family convention.
- A temporary ~10 kΩ pulldown from BUS (4,9) to GND is used for bench self-sniff
  and **must be removed before the bike**.
- **Render reproducibility:** `matplotlib.rcParams["svg.hashsalt"] = "zeppl-schematics"`
  and `metadata={"Date": None}` on `savefig`. The `trailing-whitespace` pre-commit
  hook rewrites matplotlib SVGs and can abort a commit. `for f in *.py` in
  `docs/schematics/` rewrites all **eight** SVGs.
