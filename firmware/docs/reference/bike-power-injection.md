# Bike power injection — protected 12V → 5V chain

> ## ✅ RESOLVED 2026-07-31 — F1 is fitted
>
> F1 (2 A blade, inline holder) is installed inline in the harness at the IM
> pin-6 tap, upstream of the signal board, as specified. The earlier deviation —
> `j1850_signal_board` (v4) drawing from pin 6 **unfused**, backed only by the
> vehicle's own IM-circuit fuse — no longer applies.
>
> This matters because the power board raises the current on that same conductor
> from ~1 mA to ~0.5 A continuous / ~1.0 A peak.
>
> **Gate closed 2026-07-31: the 1 A rail joint test PASSED at 2 mV = 2 mΩ** for
> the whole (1,3) → (18,2) path (conductor + both jumpers + both screw joints),
> against a >20 mV reject threshold — a 10× margin, nothing needs re-flowing.
> **Re-check once after the first heat cycle.** See
> [`power-board-findings-and-as-built.md`](power-board-findings-and-as-built.md) §6.

How to power the Waveshare ESP32-P4-WIFI6-Touch-LCD-3.4C from a **mini560 buck
(12V→5V)** off a 2009 Harley V-Rod, safely, with a USB-C data cable still
connected. This is the first vehicle power tap for this project — the design is
deliberately conservative and every part is explained.

Schematic: [`../../../docs/schematics/bike-power-chain.svg`](../../../docs/schematics/bike-power-chain.svg)
(regenerate from `bike-power-chain.py`; see that dir's README).
BOM: [`../../../docs/schematics/bike-power-chain.bom.md`](../../../docs/schematics/bike-power-chain.bom.md)
(one row per chain component, bike-side to board; derived from the parts table below).

Prerequisite for the **ride-log** (`live-gauge-bench-test.md` needs USB, but a
real ride needs bike power) and any permanent install.

## Injection point (settled) — and why it needs my own reverse block

Power injects at the board's **40-pin header 5V / GND pins** (soldered feed —
the USB-C connector is fragile under vibration and is left free for data).

Verified from the board schematic (`../waveshare-reference/hardware/schematics/`):
the header 5V (J8 pin 40, both "5V" pads) sits on the board's common **`VCC_5V`**
rail **after** the board's on-board USB-C reverse protection (the AO3401 +
MMDT3906DW ideal-diode stages on each Type-C port). The header itself has only a
TVS ESD clamp (D3 SMF5.0CA on the board) — **no series reverse block**. So the
mini560, fed at the header, gets no reverse protection from the board. **I add my
own** (D4 below).

That also makes USB-data + mini560-power coexist safely: **D4 blocks back-current
into the mini560**, and the **board's own AO3401 blocks back-current into the
laptop**. Two 5V sources simply OR at `VCC_5V`; the higher one supplies, neither
back-feeds the other.

## Current budget (everything sizes off this)

At 5V, board side. Not all peaks coincide (WiFi TX burst + audio chirp + full
backlight at once is the rare worst case):

| Load | Typical | Peak |
|---|---|---|
| ESP32-P4 (dual RISC-V + peripherals) | ~250 mA | ~400 mA |
| ESP32-C6 (WiFi6 / BLE coprocessor, SDIO) | ~120 mA | ~350 mA (TX burst) |
| 3.4" round MIPI-DSI panel + backlight | ~150 mA | ~250 mA (full bright) |
| Audio codec + speaker PA | ~20 mA | ~400 mA (chirp transient) |
| GT911 touch + RTC + LEDs + misc | ~30 mA | ~50 mA |
| J1850 RX front end (TX later, brief) | ~5 mA | ~50 mA |
| **Board @ 5V** | **~0.6 A** | **~1.5 A realistic** |

**Design figures (rounded up for margin): ~1.0 A continuous, ~2.0 A peak @ 5V.**
Through the mini560 (~88% efficient) that's **~0.5 A continuous / ~1.0 A peak on
the 12V side** (less at 14.4V charging). Everything below is rated with ≥2×
margin on these.

## Parts list

| Ref | Part | Rating | Package | Why this rating |
|---|---|---|---|---|
| **F1** *(HARNESS part — not on either board)* | Automotive **blade fuse 2 A** + inline holder | 2 A, 32 V | ATM/mini | ~1 A peak on 12V → 2 A = 2× margin. Protects the **feed wiring** against a short (bike battery sources huge fault current), not just the load. **Inline in the harness at the tap, upstream of the signal board** — it fuses both branches (see `:138`). Blade fuses are slightly slow → tolerate the mini560 inrush. Bump to 3 A only if inrush nuisance-blows. |
| **D2** | **Schottky, series reverse-polarity** — SB560 (60 V/5 A) or SS54 (40 V/5 A) | ≥40 V, ≥3 A | DO-201AD / SMC | Blocks a swapped +12V/GND at the mini560 input. ≥3 A ≫ 1 A load; 60 V (SB560) adds load-dump headroom on this part. ~0.4 V drop / ~0.4 W @ 1 A on the 12V side = negligible. **Alt (low-loss): a P-channel MOSFET** (see below). |
| **TVS1** | **TVS, unidirectional — P6KE16A** (across the mini560 12V input) | 16 V standoff, ~26 V clamp @ I_PP, **600 W** | axial (DO-15) | Clamps load-dump / regulator spikes **below the mini560's ~28 V max**. Leaded/axial so it mounts in the potted flying module (the SMD SMBJ was replaced by this through-hole part). 16 V standoff stays off through the ~15 V charging spike; ~26 V clamp keeps a safe margin under 28 V. Higher-energy axial alternative: **1.5KE16A** (1500 W) — note that either way the ~26 V clamp sits only ~2 V under the mini560 ~28 V abs-max, so it's a deliberate margin call, not the drawn part. |
| **mini560** | MP1584-class **12V→5V buck module**, **fixed output — no trimpot** | Vin 4.5–28 V, Iout ~3 A | module | The module on hand has no trimpot and **no voltage marking**, so its version (5 / 9 / 12 V) is unknowable by sight. There is nothing to set: measure it and **accept or reject** — see setpoint section. |
| **D4** | **XL74610 ideal-diode module (LM74610-based)** — **mandatory** (the SS34 fallback is no longer viable) | module (~1.5–36 V, 30 A) | module | Gives the mini560 the reverse block the header lacks (blocks `VCC_5V` → mini560). LM74610 gate-driven MOSFET rectifier, ~tens-of-mV drop. **Two terminals only — no ground pad on either side** (LM74610 is groundless by design; its zero quiescent current follows from exactly that). **No IN/OUT lettering:** orientation reads from the silkscreen diode bar — the bar (cathode) faces the end with the **mounting hole**, so mounting-hole end = **OUT** → `VCC_5V`, the other end = **IN** ← mini560 VOUT. Each terminal is a wide pad with **three plated holes**; all three carry current. |

### Reverse-polarity: Schottky vs P-FET (D2)
- **Series Schottky (recommended for a first build):** one part, foolproof, no
  gate network. Costs ~0.4 V / ~0.4 W on the 12V side — irrelevant here.
- **P-channel MOSFET** (source→+12V, drain→load, gate→GND via 10 kΩ, gate-source
  clamped by a 12–15 V zener; pick a ≥40–60 V, low-R_DS(on) P-FET): near-zero
  drop, no heat, but more parts and easier to wire wrong. The low-loss upgrade.

### Output reverse-block: ideal-diode (primary) vs Schottky fallback (D4)
- **XL74610 ideal-diode module (ordered — and now the only option):** an
  LM74610-based gate-driven MOSFET rectifier (~1.5–36 V, 30 A). ~tens-of-mV
  drop, so whatever the buck puts out is what the board sees — no compensation
  math. Any equivalent prebuilt "ideal diode" board works.
- **SS34 Schottky (former fallback — dead):** its ~0.35 V drop had to be
  compensated by setting the mini560 to 5.35 V. **The module on hand is
  fixed-output and cannot be set**, so the compensation is impossible and the
  Schottky path is off the table. Keeping it would mean the board sees ~4.65 V.
- **D4 has no ground.** Do not run a jumper from the module to the GND bus and do
  not reserve a hole for one: the LM74610's charge pump runs off the forward drop
  across the MOSFET and drives the gate relative to the transistor's **source**.
  It is a two-terminal element in the positive line.

### mini560 output: acceptance, not a setpoint
The module on hand has **no trimpot and no voltage marking**. A 5 V, a 9 V and a
12 V version look identical, and the output cannot be adjusted. So the step that
used to be "trim to 5.0 V" is now a **pass/fail acceptance test**, and it is the
only thing standing between a wrong-version module and a dead P4.

- Bench the module **on its own, before it goes on the board**: 12.0 V in
  (current-limited ~0.3 A), **EN left unconnected** — the output appearing is
  itself the confirmation that EN is pulled up internally.
- Measure the output at **no load** first. Once that reading is good, raise the
  supply limit to **~1.5 A** and repeat at **~1 A (5 Ω) and briefly ~2 A (2.5 Ω)**.
  10 W out needs about 1 A in, so at 0.3 A a good module would sag and look bad.
- **Accept only if all three readings sit inside 4.75–5.25 V.** ~9 V or ~12 V =
  wrong version, scrap it. Sagging below 4.75 V at 2 A = cannot carry the peak,
  scrap it. Bench the spare the same way.
- Re-measure once more **on the board, before D4**, and again after D4 under
  load. **Do all of this BEFORE the P4 is connected** — an over-voltage on first
  connect kills it.
- Record the **measured** value in the ride/bench log. Do not write an expected
  figure: the version is not knowable from the part.

### Buy as a kit vs single
- Schottkys are pennies — buy a small **Schottky assortment** so you have the
  exact values and spares. (SB560 is D2. **SS34 is not a D4 substitute** — see the
  dead-fallback note above; an assortment is still worth having for other uses.) The **P6KE16A** TVS is axial/leaded (buy
  a couple; a leaded TVS assortment covers it). Blade fuses + holder come as an
  automotive kit. The mini560 is a single ~€1 module, and the **XL74610
  ideal-diode module** (D4) is one prebuilt board.

## Bench-test procedure (before touching the bike)

Do this on a **bench PSU**, never the bike, with the board **disconnected** until
the very end.

> **F1 is a harness part, not a board part** — it sits inline at the 12V tap,
> upstream of the signal board (see `:138` and
> `../../../docs/schematics/bike-power-chain.py`). The board test below therefore
> starts at **D2**. Feed through F1 as well if it is already made up, but the
> board under test begins at D2 and nothing here validates F1.

1. **Build the chain minus the board.** Bench PSU → 12.0 V, current-limit ~1.5 A,
   into **D2** (the board's first element).
2. **Accept or reject the mini560.** Measure its output (before D4) with a DMM.
   There is no trimpot: the reading must land inside **4.75–5.25 V**, unloaded
   and under load. Outside that window the module is scrap and the bench stops
   here — do not proceed hoping it settles under load.
3. **Check after D4** (open-circuit at the header wire): ≈ **the value step 2
   measured** (~0 V drop at ~0 A). There is no setpoint — step 2 recorded what
   this module happens to output. It drops under load — that's expected.
4. **Load test — verify the voltage AT THE BOARD, UNDER LOAD.** Add a realistic
   load (a 5 Ω / 5 W resistor ≈ 1 A, or a USB load tester) at the header end.
   Measure **after D4, under load**: the XL74610's drop is negligible, so this
   should read essentially what step 2 read. It must stay inside
   **4.75–5.25 V**; ramp briefly to ~2 A and re-check. Check D2 / D4 / mini560
   for excess heat — a noticeably hot TVS1 means it is partly conducting
   (orientation or wrong part), not a warm-running normality.
5. **Reverse-polarity test — this is a D2 test.** Swap the PSU leads **at the
   board's 12V input terminal, immediately ahead of D2** (not at F1 — F1 is
   upstream in the harness and is not part of this board). Output must stay
   **0 V** (D2 blocks), no smoke. Restore polarity.

   > **What this test does NOT cover:** under split point S2 the **signal board
   > sits upstream of D2**, so it is **fused but NOT reverse-protected**. A
   > reversed feed reaches the signal board's row-1 rail and Q2's emitter with no
   > protection at all. Accepted trade-off — key the harness connector and verify
   > polarity with a DMM before every connection.
6. **Load-dump test (optional, careful).** Briefly step the input to ~20 V — the
   mini560 input node must clamp (TVS1) and stay < 28 V; the 5 V output holds.
   Skip if unsure; TVS1 is a static safety net regardless.
7. **Common-ground check.** DMM continuity: bike-GND / mini560 GND-in / GND-out /
   board GND (and later the J1850 pin-5 ground) are all one continuous node —
   **D4 is not part of it and must show open to ground on both terminals** — a
   single reference, no loops.
8. **Only after 1–7 pass:** connect the board (the mini560 was already **accepted**
   in step 2 — nothing was set) → confirm it boots on bench 12 V. Then move to the
   bike.

## Wiring notes

- **Tap ignition-SWITCHED +12V — IM connector pin 6 (Grey) — NOT constant (pin
  1).** The cluster then powers with the key; no parasitic battery drain. Verify
  with a DMM first: pin 6 should read ~0 V key-off, ~12–14 V key-on.
- **Ground** to the bike chassis / IM connector ground, shared with the J1850 RX
  ground (**pin 5**) — one common reference for the buck, the board, and the bus
  tap.
- **Physical placement:** F1 within a few cm of the 12V tap (protects the whole
  run); D2 + TVS1 + mini560 + D4 together in a small heatshrunk/potted module near
  the cluster; **D4 right at the mini560 output**; short, strain-relieved,
  soldered + heatshrunk leads; secure against vibration; conformal-coat on the
  permanent build (Phase 3).
- **USB-C stays free for data.** When a laptop is plugged in (bench / flashing),
  the two 5 V sources OR safely at `VCC_5V` (D4 + the board's on-board AO3401).
- **Verify the V-Rod pinout** against the service manual / the master-plan
  connector table before cutting the harness — pin colors can vary by year and
  market.
