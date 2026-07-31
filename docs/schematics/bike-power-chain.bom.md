# BOM — protected bike-power chain (12V → 5V)

> **⚠ CURRENT DEVIATION — F1 is NOT installed.** F1 is specified inline in the
> harness at the IM pin-6 tap; it is not fitted. The `j1850_signal_board` (v4) is
> drawing from pin 6 **unfused**, backed only by the vehicle's own IM-circuit fuse,
> which is sized for the instrument module and not for our conductor. **Blocking:
> fit F1 before the next on-bike session and unconditionally before the power board
> is connected.** Detail:
> [`../../firmware/docs/reference/bike-power-injection.md`](../../firmware/docs/reference/bike-power-injection.md).

Bill of materials for the `bike-power-chain.py/.svg` drawing. Derived from the
parts table in [`../../firmware/docs/reference/bike-power-injection.md`](../../firmware/docs/reference/bike-power-injection.md);
keep the three in sync (drawn part = parts-table part = BOM row). Order is
bike-side to board.

| Ref | Part | Value / Rating | Package | Qty | Notes (purpose) |
|---|---|---|---|---|---|
| F1 **(HARNESS — do not solder to the power board)** | Automotive blade fuse + inline holder | 2 A, 32 V | ATM / mini blade | 1 | Protects the feed wiring against a short at the tap; blade fuse is slightly slow so it tolerates the mini560 inrush. Bump to 3 A only if inrush nuisance-blows. **Inline in the harness at the 12V tap, upstream of the signal board** — it fuses both branches. The row stays in this BOM because F1 is the chain's first part and still has to be bought; it is simply not a board component. |
| D2 | Schottky, series reverse-polarity — SB560 (60 V/5 A) or SS54 (40 V/5 A) | ≥40 V, ≥3 A | DO-201AD / SMC | 1 | Blocks a swapped +12V/GND at the mini560 input. Low-loss alternative: a P-channel MOSFET. |
| TVS1 | TVS, unidirectional — P6KE16A | 16 V standoff, ~26 V clamp @ I_PP, 600 W | axial (DO-15) | 1 | Load-dump / spike clamp across the mini560 12V input; ~26 V clamp sits ~2 V under the mini560 ~28 V abs-max. Axial/leaded for the potted flying module. Higher-energy alternative: 1.5KE16A (1500 W). |
| mini560 | MP1584-class 12V→5V buck module | Vin 4.5–28 V, Iout ~3 A, **fixed 5 V output — not adjustable** | module | 1 | Steps 12V down to 5 V. **The module on hand has no trimpot and no voltage marking**, so a 5 V, 9 V and 12 V part are indistinguishable by sight: the output cannot be set, only **accepted or rejected**. Measure it loaded and unloaded BEFORE the P4 is connected; it must sit inside **4.75–5.25 V** at no load, ~1 A and briefly ~2 A. Anything outside that window is scrap. |
| D4 | XL74610 ideal-diode module (LM74610-based) | ~1.5–36 V, 30 A, ~tens-of-mV drop | module | 1 | Output reverse-block the header lacks (blocks `VCC_5V` → mini560). **Mandatory, not preferred:** the SS34 fallback needed the buck set to 5.35 V to compensate its ~0.35 V drop, and the fixed-output mini560 cannot be set at all — so SS34 is no longer a viable substitute. **Two terminals only, no ground pad on either side** (LM74610 is groundless by design); nothing on D4 ties to the board's GND net. No IN/OUT lettering: orientation reads from the silkscreen diode bar only — the bar (cathode) faces the end carrying the **mounting hole**, so mounting-hole end = OUT → `VCC_5V`. Confirm with a DMM diode test (~0.3–0.5 V IN→OUT through the MOSFET body diode) and paint-mark the OUT end before soldering. Each terminal is a wide pad with **three plated holes** — all three carry current. |

Notes:
- **5 V-rail bulk cap:** *unspecified* — `bike-power-injection.md` does not list a
  bulk/electrolytic cap on the 5 V rail, so none is included here. Add one per
  board/module guidance if bench testing shows it's needed. The perfboard layout
  reserves two 5.08 mm-spaced holes on `VCC_5V` for it; they are left **empty**
  until a value is decided here.
- **Module footprints:** neither module's pads land on 2.54 mm centres, so both
  the mini560 and D4 are **surface-mounted** (tape/hot glue + a cable tie, plus a
  screw through D4's mounting hole) and wired to the perfboard with short links.
  Measured so far: mini560 **17.9 x 30.0 mm**, pad holes starting at the short
  edge, pad length 4.6 mm, two holes per pad, plus a separate single-hole **EN**
  pad left unconnected. D4's overall size and hole pitch are **not measured yet**
  — its area in `bike_power_perfboard.py` is a reserved zone, not a footprint.
- **On-board parts are not in this BOM.** The board's own USB reverse protection
  (AO3401 + MMDT3906DW) and its ESD clamp (D3 SMF5.0CA) are already fitted on the
  Waveshare board; only the injection-chain parts above are to be sourced.
