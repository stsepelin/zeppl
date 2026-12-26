# BOM — protected bike-power chain (12V → 5V)

> ## Prototype scope — DECIDED 2026-12-25
>
> **Superseded 2026-12-26:** the supply is part of the ordered
> [carrier PCB rev A](../../hardware/pcb/rev-a/README.md). This perfboard is not
> used in the prototype; the rest is the record.
>
> **The built power board goes into the prototype unchanged.** P6KE18A, C_HOLD,
> U_SUP and R_BLEED below are deferred to the custom PCB, not fitted now.
>
> - **P6KE16A stays.** The mini560's IC was never identified: the MP1584 figures
>   below are an assumption, and MP1584 needs an external catch diode that the
>   recorded module description does not list. With the limit unknown, the lower
>   22.5 V clamp is the safer one. `VERIFY:` it stays cool at 15 V in, 50 °C.
> - **U_SUP / C_HOLD:** the ride log already syncs every second. Bench power-cut
>   and slow-ramp tests decide whether that is enough.
> - **R_BLEED:** not needed with the optocoupler inputs, see
>   [`j1850_signal_board.md`](j1850_signal_board.md).

> **F1 deviation CLOSED — F1 was installed 2026-07-31.** The 2 A blade fuse in
> its inline holder is fitted in the harness at the IM pin-6 tap, upstream of the
> signal board, as specified. This banner previously read "**F1 is NOT
> installed**" and stayed that way after the fuse went in; the installation is
> recorded in
> [`j1850_signal_board.md`](j1850_signal_board.md) and
> [`../../firmware/docs/reference/bike-power-injection.md`](../../firmware/docs/reference/bike-power-injection.md),
> but not here. **Corrected 2026-09-12 — the two documents disagreed and this
> one was the stale side.**

Bill of materials for the `bike-power-chain.py/.svg` drawing. Derived from the
parts table in [`../../firmware/docs/reference/bike-power-injection.md`](../../firmware/docs/reference/bike-power-injection.md);
keep the three in sync (drawn part = parts-table part = BOM row). Order is
bike-side to board.

## The supply this chain actually sees — MEASURED 2026-09-12

Running measurements are at IM pin 6 against IM pin 5, stock cluster unplugged;
key-ON/OFF battery readings below are at IM-1. Source:
[`../../firmware/docs/rides/onbike-session-2026-09-12-findings.md`](../../firmware/docs/rides/onbike-session-2026-09-12-findings.md) §6.

| Condition | Value |
|---|---|
| Key ON, engine off, weak battery | 11.90–12.00 V at IM-1; beam 0.71–0.81 V lower, neutral 0.52–0.62 V lower; turns near rail |
| Engine idling, DC mean (DMM) | **14.1–14.2 V** |
| Engine idling, ripple (scope, AC-coupled, fine range) | **1.63 Vpp**, 222 Hz |
| Engine idling, derived peak / trough | ~14.97 V / ~13.33 V |
| Key OFF, shortly after running, **IM-1** | 13.046 V |

These are upstream measurements, not TVS-terminal measurements: **D2 separates
IM-6 from TVS1 and C_HOLD**. Use the running rail as context, not proof of
continuous TVS conduction. `MEASURE:` loaded post-D2 DC and ripple waveform.

| Ref | Part | Value / Rating | Package | Qty | Notes (purpose) |
|---|---|---|---|---|---|
| F1 **(HARNESS — do not solder to the power board)** | Automotive blade fuse + inline holder | 2 A, 32 V | ATM / mini blade | 1 | Protects the feed wiring against a short at the tap; blade fuse is slightly slow so it tolerates the mini560 inrush. Bump to 3 A only if inrush nuisance-blows. **Inline in the harness at the 12V tap, upstream of the signal board** — it fuses both branches. The row stays in this BOM because F1 is the chain's first part and is already installed; it is simply not a board component. |
| D2 | Schottky, series reverse-polarity — SB560 (60 V/5 A) or SS54 (40 V/5 A) | ≥40 V, ≥3 A | DO-201AD / SMC | 1 | Blocks a swapped +12V/GND at the mini560 input. Low-loss alternative: a P-channel MOSFET. |
| **TVS1** | **TVS, unidirectional — P6KE18A** | **15.3 V stand-off (V_RWM), 17.1–18.9 V breakdown, 25.2 V clamp @ I_PP, 600 W** | axial (DO-15) | 1 | Load-dump / spike clamp across the mini560 input. **Target replacement for fitted P6KE16A, retained as prudence 2026-09-13; no physical swap recorded.** VERIFY mini560 module limits and surge coordination. Axial/leaded for the potted flying module. Higher-energy alternative: 1.5KE18A (1500 W). |
| **C_HOLD** | **Aluminium electrolytic, low-ESR, on the 12 V side AFTER D2** | **~1500 µF — PRELIMINARY; 35 V required** | radial | 1 | **New 2026-09-12; rating corrected 2026-09-13 from 25 V.** Intended to cover detection plus flush/close/unmount. The proposed 100 ms silence detector fails (§ notes); the capacity is undersized for that proposal. VERIFY combined energy. G6 is fuel, not ignition sensing. |
| **U_SUP** | Supply supervisor / undervoltage lockout | **VERIFY: topology, thresholds, hysteresis and ratings** | VERIFY | 1 function | **Adopted requirement 2026-09-13, not fitted.** Sense post-D2; pull mini560 EN low while supply is bad, release only when sound. Open-drain/open-collector output only; never drive EN from 12 V. See below. |
| **R_BLEED** (signal-board 3V3, not a power-board shunt) | Shared rail pull-down | **200 Ω candidate, 1/4 W; VERIFY six lanes at 16 V and thermal derating** | VERIFY | 1 | Mandatory requirement 2026-09-13. Existing 200 Ω selection is from the 12.8 V lane table, not a proved 16 V envelope. Measured 199.2 Ω at 3.327 V costs 16.70 mA / 55.6 mW continuously; see board decision below. No fitted 3V3 conductor yet. |
| mini560 | MP1584-class 12V→5V buck module | Vin 4.5–28 V, Iout ~3 A, **fixed 5 V output — not adjustable** | module | 1 | Steps 12V down to 5 V. **The module on hand has no trimpot and no voltage marking**, so a 5 V, 9 V and 12 V part are indistinguishable by sight: the output cannot be set, only **accepted or rejected**. Measure it loaded and unloaded BEFORE the P4 is connected; it must sit inside **4.75–5.25 V** at no load, ~1 A and briefly ~2 A. Anything outside that window is scrap. |
| D4 | XL74610 ideal-diode module (LM74610-based) | ~1.5–36 V, 30 A, ~tens-of-mV drop | module | 1 | Output reverse-block the header lacks (blocks `VCC_5V` → mini560). **Mandatory, not preferred:** the SS34 fallback needed the buck set to 5.35 V to compensate its ~0.35 V drop, and the fixed-output mini560 cannot be set at all — so SS34 is no longer a viable substitute. **Two terminals only, no ground pad on either side** (LM74610 is groundless by design); nothing on D4 ties to the board's GND net. No IN/OUT lettering: orientation reads from the silkscreen diode bar only — the bar (cathode) faces the end carrying the **mounting hole**, so mounting-hole end = OUT → `VCC_5V`. Confirm with a DMM diode test (~0.3–0.5 V IN→OUT through the MOSFET body diode) and paint-mark the OUT end before soldering. Each terminal is a wide pad with **three plated holes** — all three carry current. |

## Why TVS1 changed — and why this BOM picked the wrong part

The old TVS1 row described P6KE16A as **"16 V standoff"**. That is the error.
In the P6KE family the number is the **breakdown** class, not the stand-off
voltage:

| Part | V_RWM (stand-off) | V_BR | V_C @ I_PP |
|---|---|---|---|
| P6KE16A | **13.6 V** | 15.2 – 16.8 V | ~22.5 V |
| P6KE18A | **15.3 V** | 17.1 – 18.9 V | ~25.2 V |

~~`VERIFY:` both TVS rows against the manufacturer datasheet; previously written
from recollection.~~ **Closed 2026-09-13:** the
[Littelfuse P6KE electrical table](https://www.littelfuse.com/assetdocs/littelfuse_tvs_diode_p6ke6_8a_d_datasheet?assetguid=275bb06f-43a4-41b0-af81-62eefbc71b33)
confirms these values. The clamp rating applies at the specified pulse current,
not to an unlimited-duration load dump.

**Correction 2026-09-13:** the earlier argument that P6KE16A "conducts
continuously" and "will fail short" is withdrawn. IM-6's 14.1–14.2 V mean is
before D2; its Schottky drop was not recorded. Even at the same node, exceeding
stand-off removes the specified leakage guarantee; it does not prove damaging
avalanche. The derived ~15.0 V upstream idle peak is below 15.2 V minimum
breakdown. **The P6KE18A change stays as prudence, not a measured failure diagnosis.**
`MEASURE:` TVS voltage/current and temperature after D2, including the loaded
post-D2 waveform. This retains the 2026-09-12 audit qualification and supersedes
the original mean-alone justification.

~~`VERIFY:` whether 28 V is the absolute maximum.~~ **Closed for the IC,
2026-09-13:** [MPS MP1584 datasheet, pp. 2–3](https://www.monolithicpower.com/en/documentview/productdocument/index/version/2/document_type/Datasheet/lang/en/sku/MP1584EN-LF-Z/document_id/204/)
specifies **VIN −0.3…+30 V absolute maximum; 4.5–28 V recommended operation**.
The rated clamp margin is **30−25.2 = 4.8 V** to IC absolute maximum, not
2.8 V to a supposed 28 V absolute limit (2.8 V is the operating-limit margin).
**The earlier suggestion to replace the converter with a higher-input part is
withdrawn: that IC-voltage argument does not require a replacement.**
`VERIFY:` identify the fitted IC and the module's input capacitor, inductor and
other component ratings; the weakest part sets the module limit. Also verify
surge duration, temperature and overshoot; 4.8 V is not universal surge proof.
**C_HOLD must be 35 V**, because 25.2 V rated clamp exceeds the old 25 V rating.
~~`VERIFY:` the old capacitor voltage rating.~~ Closed by this requirement;
capacitance, ESR, tolerance and thermal qualification remain open.

## Supply supervision — owner decision 2026-09-13

**U_SUP AND R_BLEED, not "supervisor or bleeder".** The earlier alternative
framing was wrong. U_SUP controls buck startup/shutdown and avoids brown-out
chatter and droopy ramps. It does not interrupt live lane inputs; R_BLEED (or
input gating, not adopted here) addresses their injection into a dark 3V3 rail.
Design to a worst-case envelope rather than measuring this bike's crank dip;
the decision adopts requirements, not a claim that unbuilt protection is proved.
Calibration and on-bike observations remain necessary.

**U_SUP:** monitor post-D2, hold EN low until that rail is solidly above the
threshold, release with hysteresis, and pull low again before regulation fails.
The free single-hole EN pad and output with EN floating were recorded
[2026-07-31, module pads](../../firmware/docs/reference/power-board-findings-and-as-built.md).
No soldering to the Waveshare board is required; [J8's legend](../../firmware/docs/PINS.md)
exposes no EN/RST, so the P4 reset is not an available connection.
The MP1584 datasheet gives **EN −0.3…+6 V absolute maximum**, rising threshold
**1.35/1.5/1.65 V min/typ/max**, **300 mV typical hysteresis**.
**Pull down only, open drain or open collector; never connect a 12 V-referenced
high output to EN.** Release uses the module's existing enable bias.

`VERIFY:` establish loaded dropout for regulated 5 V before naming U_SUP's
threshold. The IC's 4.5 V operating minimum is not a 5 V-output minimum: a buck
cannot boost. U_SUP cutoff also becomes C_HOLD's usable-energy floor; coordinate
that cutoff with the still-open shutdown requirement.
Implementation remains open: a rail-rated detector IC or a discrete UVLO.
Most three-pin 3.3/5 V supervisors cannot directly monitor 12 V. A zener-sensed
transistor enabling a second transistor's release of EN is a candidate, with
EN held low while the rail is bad. `VERIFY:` topology, default-low behaviour,
hysteresis, transient ratings and values; no component values selected here.

**R_BLEED:** mandatory across 3V3 to GND, sized for **all six lane inputs live at
16 V**, comfortably below the measured **1.6 V rail-conduction onset**, not
just the two hazards. Six is a conservative envelope, not permission to wire
fuel through a sixth divider. The existing
[zero-sink table and cost calculation](j1850_signal_board.md#decided-2026-08-05--r_bleed--200-ω-and-the-back-feed-path-is-measured)
give six lanes at **12.8 V**: 470 Ω → 1.853 V; 200 Ω → 1.082 V.
**They do not give 16 V results.** `VERIFY:` qualify the existing 200 Ω
candidate for the adopted 16 V envelope, including tolerance and temperature;
do not relabel or extrapolate that table as measured evidence.
At measured 3.327 V / 199.2 Ω, continuous load is **16.70 mA** and resistor
dissipation **55.6 mW**, **22% of the existing 1/4 W rating**. This current also
loads the board regulator; resistor heat is not regulator heat. `VERIFY:` its
topology, current budget and thermal derating before declaring either harmless.
Bare-divider back-feed is a separate bench inference/check in the board document.

## Six P6KE16A for the discrete lanes — NOT ADDED

A proposal to clamp the six 12 V discrete divider lanes on
`j1850_signal_board` with six more P6KE16A was floated in conversation. **It
was never written into this BOM, and it is not being added.** There is no line
here to delete — this section exists so the proposal is not raised a third time
without its reasoning.

**The reason is not the negative result of the B1 transient hunt.**
(2026-09-12: no excursion above +16 V or below −5 V over ~20 switching cycles
on either turn-signal line, with a +6 V control pass proving the channel was
live.) A negative result on one motorcycle on one afternoon would not justify
declining protection. What B1 establishes is narrower and still useful: **no excursions beyond the tested thresholds were captured on IM-3/IM-4**, so any clamp only has to
survive events arriving from elsewhere in the harness.

**The proposed reason is that divider option B would clamp them.** Option B fits a
**1N5819 Schottky from each lane node to 3V3** (part decided 2026-08-02), and
`Ra` — the 10 kΩ series resistor already fitted in every lane — limits the
current: at 60 V on the wire, (60 − 3.6)/10 kΩ = **5.6 mA** per lane into the
3V3 rail. That is current through Ra, not all current into 3V3: subtract Vnode/Rb.
`VERIFY:` sustained protection is unproven: Ra dissipates 0.318 W at 60 V with
an assumed 3.6 V node; five lanes inject about 24.370 mA after Rb, exceeding
200 Ω's 16.5 mA sink at 3.3 V without other load. Check resistor ratings,
rail sink in every power state, diode temperature and the actual surge envelope.

    NOTE: this argument is conditional. Under option A there is no clamp at
    all - the six 3V3 zeners were REJECTED by measurement and removed on
    2026-07-31 - and `j1850_signal_board.md` states plainly that Ra plus the
    P4's own input structure is "survivable for a millisecond-scale event, not
    for a sustained one". If option A is ever revived, the six-TVS question
    reopens with it.

Option B is the direction as of 2026-09-12: the on-bike lane voltages measured
that day put two of four lanes **below VIH** under option A. See
[`../../firmware/docs/rides/onbike-session-2026-09-12-findings.md`](../../firmware/docs/rides/onbike-session-2026-09-12-findings.md) §4.1.

**TVS1 is untouched by this argument and stays mandatory** — there the 12 V
enters a switching converter with no series resistance, so nothing else can
absorb an event.

Notes:
- **C_HOLD sizing is PRELIMINARY.** From `C = 2·P·t / (V_start² − V_min²)` with
  V_start 14.1 V, V_min 6 V, P 1 W (backlight killed on the first fault sample)
  and t 0.1 s, C = 1.228 mF — hence the 1500 µF preliminary row.
  P, t and V_min are assumptions; 14.1 V is an upstream measurement, not
  the measured capacitor starting voltage. `VERIFY:` D2 drop, efficiency, ESR,
  capacitance tolerance and total shutdown energy.
  At ideal 1 W, 1500 µF lasts 122 ms from 14.1 V to 6 V, only 22 ms beyond
  the proposed 100 ms detection delay. At assumed 11.95 V it lasts just 80 ms.
  The backlight cannot be counted as off during a delay before detection.
  Working: `t=0.0015·(14.1²−6²)/(2·1)=0.1221075 s`;
  `t=0.0015·(11.95²−6²)/(2·1)=0.080101875 s`.
  **Undersized for the stated detection-plus-shutdown job:** only 22.108 ms
  remains in the optimistic running case; the weak-rail case falls 19.898 ms
  short of detection alone. No flush/close/unmount timing justifies that budget.

  **The proposed detector itself fails.** Recounted 2026-09-13 over all 31
  `firmware/docs/captures/*.log`: 106295 lines containing both `j1850:` and
  `CRC OK`, 106266 strictly increasing within-file timestamp pairs, **3036
  gaps >100 ms**, no non-increasing timestamps. Ride 1: **172 / 1.330 s**;
  Ride 2a: **837 / 2.011 s**; Ride 2b: **321 / 1.574 s** (count / largest gap).
  These are received-valid-frame gaps, not measured electrical silence; bad
  CRCs, capture loss and RX faults can also cause them. See session §9 for the
  reproducible counting rule. **100 ms without a frame is not key-off.**
  `VERIFY:` a reliable shutdown trigger and an energy budget covering detection,
  flush, close and unmount, with remount/recovery if power remains. Open; no
  replacement mechanism or new capacitance selected. U_SUP is not that detector.

      MEASURE: board current draw, backlight on and backlight off.
      VERIFY:  the mini560's minimum usable input for a 5 V output. The module
               is rated from 4.5 V, but a buck cannot boost — the practical
               floor is Vout + dropout, so ~5.5–6 V. **4.5 V is NOT the number
               to put in the formula.**

  `t` is what drives the capacitance, so keep the ride-log flush interval short:
  a log flushed rarely needs a capacitor that will not fit in the enclosure.
- **5 V-rail bulk cap:** *still unspecified* — `bike-power-injection.md` does not
  list a bulk/electrolytic cap on the 5 V rail, so none is included here. Add one
  per board/module guidance if bench testing shows it's needed. The perfboard
  layout reserves two 5.08 mm-spaced holes on `VCC_5V` for it; they are left
  **empty** until a value is decided here. **C_HOLD is a different part with a
  different job** — it sits on the **12 V** side, after D2, and is sized for
  hold-up time, not for ripple.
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
