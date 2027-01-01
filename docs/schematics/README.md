# Schematics

Source of truth for the analog/wiring drawings. Each `.py` is a
[schemdraw](https://schemdraw.readthedocs.io/) script that renders the
`.svg` next to it; the SVGs are committed so the docs render on GitHub
without any toolchain. (Exceptions: the matplotlib drawings —
`j1850_signal_board.py`, `bike_power_perfboard.py`,
`im_connector_face.py` — are matplotlib, not schemdraw; see Regenerate.)

> **TX polarity RESOLVED (2026-07-04): standard VPW → high-side TX.**
> The bus idles LOW / dominant HIGH (bare-bus DMM + invert-off raw dump +
> clean filter-off decode all agree — see `SESSION-2026-07-04.md`), so
> `j1850_tx.svg` (high-side PNP) is the canonical TX. The low-side
> `j1850_transceiver` drawing was the inverted-bus hypothesis; it was
> wrong and has been deleted (its "wrong turn" is recorded in prose in
> the roadmap + session notes, not kept as a buildable drawing). TX
> build itself is still Stage 4, gated on the 2N2907A + bench self-sniff.

> **Rev A (ordered 2026-12-26) is not drawn here.** Its schematic is
> [`../../hardware/pcb/rev-a/schematic.pdf`](../../hardware/pcb/rev-a/schematic.pdf).
> The drawings below describe the perfboards it replaces.

| Drawing | Built in | What it is |
|---|---|---|
| `j1850_rx.py/.svg` | Phase 2 Stage 1–2 | J1850 RX front end alone: 7.5V zener clamp + 10k/4.7k divider → sniffer GPIO. Correct and unchanged. Build this first — it can't disturb the bus. (The temporary GPIO 22 ADC amplitude probe is a second wire off node B — firmware `CONFIG_VROD_J1850_ADC_GPIO`; not drawn.) **Phase 3:** the permanent harness needs a **comparator / Schmitt** stage here for noise immunity — not the P4 glitch filter (it desyncs decode; see the roadmap Phase 3 note + `../../firmware/docs/reference/j1850-toggling-isr-candidate.md`). This bare-divider drawing is the bench build. |
| `j1850_tx.py/.svg` | Phase 2 Stage 4 — **canonical TX (high-side)** | High-side PNP source: dominant = drive bus HIGH. Correct for standard VPW (idle LOW / dominant HIGH), now confirmed on the bike. 2N2907A needed. |
| `j1850_signal_board.py/.svg` | Phase 2 + 6 — full bike signal board | Physical pad-per-hole layout of the whole signal board: the J1850 transceiver **plus the 6 discrete 12V dividers** (`discrete_divider`, ×6: turn L/R, beam, neutral, oil, ignition). Bike build (no Rpd). **v4 (18×24 perfboard): single GND rail down the right edge, one P4 comb (RX·GP20 / TX / GND + the 6 divider outputs), a PWR/BUS 3-pin input terminal, 2×3p signal-input terminals, and a +12V/GND transit terminal onward to the power board; each 3V3 clamp joins its comb pin through a jumper so the pin hole stays free.** **12V topology (split point S2): the row-1 rail IS the split — the harness feeds (1,3), Q2's emitter taps off the rail, and (18,2) transits onward to the power board, so this rail carries the FULL power-board current (~0.5 A cont / ~1.0 A peak). F1 is inline in the harness; this board is fused but NOT reverse-protected (D2 is downstream, on the power board).** ✅ **F1 is INSTALLED as of 2026-07-31** — the unfused-tap deviation is closed. ✅ **The 1 A rail joint test PASSED 2026-07-31 at 2 mV = 2 mΩ** across (1,3) → (18,2) — gate closed, re-check after the first heat cycle. ⚠️ **The six 3V3 divider clamps are REJECTED by measurement (2026-07-31)** — the parts are in spec, the circuit is not: the divider feeds only ~1 mA, so the knee opens at 2.2–2.6 V, below the P4's 2.475 V VIH, and no lane ever reads a valid logic HIGH. Current direction: remove them and fit nothing. See [`../../firmware/docs/reference/power-board-findings-and-as-built.md`](../../firmware/docs/reference/power-board-findings-and-as-built.md) and `j1850_signal_board.md`. As-built status: `j1850_signal_board.md`. The power chain lives on a **separate** board (switcher noise / current). Build doc + netlist + ring-out: `j1850_signal_board.md`. Electrical source of truth stays `j1850_rx`/`j1850_tx`/`discrete_divider`. **matplotlib, not schemdraw.** |
| `discrete_divider_options.py/.svg` | Phase 3 — **the open decision** | **Option A (bare divider, no clamp — current direction, already built) vs option B (Schottky to 3V3 *and* Rb re-valued to 4.7k).** Drawn after the six 3V3 clamps were rejected by measurement on 2026-07-31. Makes the point a parts list cannot: **B is not "A plus a diode"** — the clamp's whole value comes from re-valuing Rb once it removes the upper constraint, and **there is no 3V3 on the signal board today**, so B costs a new conductor in the inter-board loom. Carries the measured ratio (0.2120, flat over 9–16 V), the P4 datasheet limits, and the ratio-window collapse (≤ 0.225 to survive 16 V, ≥ 0.225 to hold HIGH at 11 V). ✅ **B's diode is DECIDED (2026-08-02, bench-measured): 1N5819, not BAT85S** — 164.1 mV vs 251.4 mV of V_F at the 0.474 mA this circuit actually uses, which in-circuit at 16.00 V is **3.494 V vs 3.579 V against a 3.600 V absolute maximum** (106 mV of margin vs 21 mV). The P4 rail measures 3.327 V, not 3.300 V, and that 27 mV is what eliminated the BAT85S. **Still not an A/B decision** — that remains gated on measuring the real HIGH level at the IM connector with ignition on and engine stopped. Reasoning, the five-point V_F fits, leakage, and the −30…+80 °C envelope: `j1850_signal_board.md`. **schemdraw.** |
| `discrete_divider.py/.svg` | Phase 3 | **Draws option B, a proposal that was never built:** Rb 4.7k, 1N5819 clamps to 3V3, R_bleed and the oil-lane Rpu. Superseded by the optocoupler inputs of rev A. **What is on the perfboard** is the bare 10k/2.7k divider, ×6 for turns/beam/neutral/oil/ignition, sized for 14.4V charging voltage; its ratio **measures at 0.2120, flat over 9–16 V** (2026-07-31). ⚠️ **The "optional 3.3V zener" the built board once carried is removed** — rejected by measurement on 2026-07-31 (knee at 2.2–2.6 V under this divider's ~1 mA, below the P4's 2.475 V VIH, so a clamped lane never reads HIGH). Do not re-add it; the open replacement question lives in `discrete_divider_options.py`. |
| `bike-power-chain.py/.svg` | Phase 3 (power) | Protected 12V→5V bike-power chain: fuse + reverse-polarity + load-dump TVS (TVS1 P6KE16A) → mini560 → output reverse-block (D4 XL74610 ideal-diode — **mandatory**, the SS34 fallback is dead) → board header 5V, with USB-C data coexisting via the board's own AO3401. **The mini560 on hand is fixed-output (no trimpot, no marking): there is no 5.0 V setpoint — it is accepted or rejected against a 4.75–5.25 V window, measured before the P4 is connected.** Full parts list + bench test in `../../firmware/docs/reference/bike-power-injection.md`; BOM in `bike-power-chain.bom.md`. |
| `bike_power_perfboard.py/.svg` | Phase 3 (power) — perfboard build | Physical pad-per-hole layout of the `bike-power-chain` circuit. **Starts at D2** — F1 is a harness part, not on this board: D2 SB560 → TVS1 P6KE16A → mini560 12V→5V → D4 XL74610 ideal-diode → P4 header 5V. **Its 12V input is fed BY the signal board's transit terminal (split point S2); this board sources nothing back to it.** Separate board from the signal board. ⚠ **AS-DESIGNED, NOT AS-BUILT: the board has been soldered and its physical arrangement differs from this drawing. Do not read it as a record of the hardware — the as-built netlist does not exist yet and can only come from a DMM ring-out.** Module findings, orientation rules and the as-built gap: [`../../firmware/docs/reference/power-board-findings-and-as-built.md`](../../firmware/docs/reference/power-board-findings-and-as-built.md). Electrical source of truth stays `bike-power-chain.py`. **matplotlib, not schemdraw.** |
| `im_connector_face.py/.svg` | Phase 3 (harness) | Physical face map of the V-Rod Instrument Module 12-pin connector (**Deutsch DTM06-12S** socket, from the molded housing marking) for building quick-connect mating connectors. 2-row / 6-wide; **bottom row numbering is inverted** — 12,11,10,9,8,7 left→right (pin 12 under pin 1, pin 7 under pin 6), **verified on the bike (2026-07)**, not assumed. Wire-entry side (the mating face mirrors L↔R). Each cavity shows wire colour + signal; the ring colour encodes the destination (signal-board divider / J1850 BUS / power board / GND / Phase 3 / unused). Pin→colour→signal from the connector table in `../reference/J1850-BUS.md` / `../PROJECT-BRIEF.md`. **matplotlib, not schemdraw.** |
| `gps_module.py/.svg` | Map (optional) | NEO-6M / GY-NEO6MV2 map-position module: 5V/GND + module TX → GPIO 21 (3.3V TTL, no level shift), RX-only. Wiring + bring-up in `../../firmware/docs/reference/gps-module.md`. |

## Regenerate

```sh
python3 -m venv .venv && .venv/bin/pip install schemdraw matplotlib
for f in *.py; do .venv/bin/python "$f"; done
```

Edit the `.py`, re-run, commit both files. Don't hand-edit the SVGs.

The matplotlib drawings — `j1850_signal_board.py`,
`bike_power_perfboard.py`, `im_connector_face.py` — are **matplotlib, not
schemdraw** (hence the `matplotlib` install above). Each writes both a `.svg`
and a `.png`; only the `.py` + `.svg` are committed, the `.png` is gitignored
(`docs/schematics/*.png`).

## Conventions

- Component designators are stable across drawings, in **two families** that
  never share a name. The v4 signal board carries parts from both, so read the
  family, not just the letter:
  - **J1850 front end** — `R1` 10k / `R2` 4.7k divider, `D1` 7.5 V BUS clamp,
    plus `R3` 1k, `R4`/`R6` 10k, `R5` 100 Ω, `Rg` 10k, `Q1` IRLZ44N, `Q2`
    2N2907A. Match the prose in `../reference/J1850-BUS.md`.
  - **12V discrete divider** (×6) — `Ra` 10k / `Rb` 2.7k. `Dz` (3.3 V clamp) is
    **rejected and being removed from the board** (2026-07-31), but the
    designator is kept reserved so the six holes and the old prose still read
    unambiguously. If option B is adopted its Schottky is a **new designator**,
    not a reuse of `Dz` — different part (1N5819), different node (to 3V3, not
    to GND), and `Rb` changes to 4.7k with it.

  The distinction is load-bearing: a 3.3 V `Dz` fitted in the `D1` position would
  clamp the **bike's J1850 bus** at 3.3 V. `j1850_signal_board.md`'s placement
  table lists both families with their holes.
- Values that came out of analysis carry their reasoning as a caption
  inside the drawing (e.g. the 14.4V charging-voltage math), so a
  printout taken to the bench is self-contained.
