# On-bike session 2026-08-17 — findings (A1 closed, fuel sender characterised)

> **RESTORED TO THE REPO 2026-09-13.** This document existed only in the Claude
> project and was never committed here, while several repo documents cited its
> measurements as their primary source. The audit of 2026-09-12 flagged that as
> an unverifiable evidence chain. Content is unchanged from the project copy;
> only this banner and the forward-pointers below were added.
> Restoration date corrected from September 12 to September 13 per the owner's
> restoration record; the measured content is unchanged. The September 12
> findings §13, updated September 13, qualify the later drift explanation:
> sequential scope/DMM readings do not prove instrument agreement. Off-state
> resistance still does not establish powered source impedance, including in
> the older front-end discussion below.
>
> **Superseded in part by
> [`onbike-session-2026-09-12-findings.md`](onbike-session-2026-09-12-findings.md).**
> Closed there: A2, B1, B2, the oil-lane pull-up question, the IM-8 VSS question
> and the stock-cluster-removal question. The "six additional P6KE16A BOM line"
> owed in §10 was never created and is not being created.

**Status:** A1 **closed** for design purposes. The fuel sender is characterised
far beyond what was planned — and the plan's original premise for item C1 turned
out to be wrong. A2, A3, B1, B2 not started.

**Bike:** 2009 VRSCF. Tank went from ~1/8 (odometer 14397 mi) to full over the
session; **14.65 L added**. Bike on the **side stand** for every reading.
**Instrument:** FNIRSI 2C53T — one device, oscilloscope and multimeter are
mode-switched, so the two can never be connected simultaneously.
**Ground:** IM-5 (BK/GN) throughout. **Probe:** CH1, X1, direct to the wires.

Supersedes parts of
[`onbike-session-2026-08-06-findings.md`](onbike-session-2026-08-06-findings.md)
— see §6.

> **Evidence grading.** *Measured* = read off the instrument. *Read off screen* =
> a count or shape judged by eye from a screenshot or photograph. *Derived* =
> computed from the above under a stated model. Conclusions leaning on the weaker
> two are marked.

---

## 0. Instrument facts established

| fact | value | why it matters |
|---|---|---|
| **Screen graticule** | **12 columns × 8 rows** | Window = time/div × 12; fixes the 1 Kpts time-step formula and confirms the clipping rule's "8 divisions". |
| TRIGGER short-press menu | `mode · edge · channel · CH on/off · probe · coupling · FFT · display mode · cursor` | Normal and Single reachable; probe attenuation and coupling live here too. |
| **Persistence** | **not available on this unit** | Manual (4 languages), TRIGGER menu, orange MENU and Home settings all checked. Closes the `VERIFY:` in 2026-08-06 §4.2. |
| CH2 open-input noise floor | **4.20–4.21 mV** at 50 mV/div | The 1X-adapter validity threshold of 15–20 mV (2026-08-06 §4.4) sits well above it. |
| On-screen parameters | CH1 (yellow) and CH2 (blue) values **interleave row-wise** | A reported "4.20 mV Vpp" was CH2 floating, not CH1. Read by colour. |
| Cursors | `x1–x2` = time, `y1–y2` = voltage | Period measurement needs the **x** pair. |
| **10X probe divider** | tip↔BNC centre **8.958 MΩ**; 1X **336.6 Ω** | With the 1 MΩ input that is 9.96:1, so the "10X" setting reads ~0.4 % high — negligible. Probe healthy, **B1 unblocked**. |
| Single instrument | scope and DMM cannot be connected at once | Rules out any simultaneous two-instrument comparison; every cross-check must be sequential. |

---

## 1. IM-11 (fuel sense) — signal character, A1 closed

Engine running, AC coupling, **200 mV/div**, CH1, X1, ground IM-5, **stock cluster
connected throughout this section**. Window = time/div × 12. Tank level ~1/8
except the last row.

### 1.1 Measurements

| sweep | window | Vpp | Vmax | Vmin | Avg | counter | engine |
|---|---|---|---|---|---|---|---|
| 100 µs/div | 1.2 ms | 147.58 mV | +74.53 | −73.05 | −3.58 | 20.20 kHz | idle |
| 1 ms/div | 12 ms | **395.20 mV** | +204.80 | −190.40 | −8.00 | 20.18–20.22 kHz | idle |
| 2 ms/div | 24 ms | **452.00 mV** | +268.00 | −184.00 | +6.67 | 20.17 kHz | idle |
| 2 ms/div | 24 ms | 273.33 mV | +145.33 | −128.00 | −10.67 | 20.17 kHz | idle |
| 2 ms/div | 24 ms | 256.00 mV | +129.33 | −126.67 | −8.00 | 20.39 kHz | revved, rpm not recorded |
| 10 ms/div | 120 ms | 424.00 mV | +224.00 | −200.00 | −8.00 | 20.19 kHz | idle |
| 2 ms/div | 24 ms | 254.67 mV | +137.33 | −117.33 | −14.67 | 20.20 kHz | **1400 rpm** |
| 2 ms/div | 24 ms | 294.67 mV | +168.00 | −126.67 | −10.67 | 20.56 kHz | **3000 rpm** |
| 2 ms/div | 24 ms | 426.67 mV | +233.33 | −193.33 | −16.00 | 20.18 kHz | idle, **full tank** |

`Vmax + |Vmin| = Vpp` on every row. No clipping: 8 rows × 200 mV = 1.60 V.
Control from 2026-08-06, engine **stopped**: 75.8–76.9 mV at 1 ms/div, 76–80 mV
at 10 ms/div — flat across windows.

### 1.2 It is amplitude modulation, not a separate low-frequency wave

1. **Non-monotonic Vpp within one sweep and one state** — the load-bearing
   evidence, and it needs no cross-session comparison. Two frames at 2 ms/div,
   idle, same carrier reading (20.17 kHz) gave **452.00 mV and 273.33 mV**, a
   **1.65×** spread. A steady signal cannot do that.
2. **Shape** — *read off screen*: at 2 ms/div the band's thickness varies while
   the centre line appears to stay put. Supporting, not decisive alone.

Engine stopped, the ripple is flat at 75.8–80 mV across every window; engine
running it reaches 426.67 mV. That contrast is striking but it is a
**cross-session, cross-window comparison** (rules 6 and 8 below), so no modulation
*depth* figure is quoted from it. The honest statement is: **the envelope varies by
at least 1.65× within a single sweep and state**, and the engine-stopped control
shows the modulation is engine-borne.

Aliasing cannot explain the spread: at 10 ms/div the carrier is undersampled
(120 µs/point against a 50 µs period), but plain decimation cannot make a peak
*larger* than the original. (This assumes the unit is not doing peak-detect
acquisition — not stated in the manual; `VERIFY:` if it ever matters.)

`VERIFY:` the carrier's attribution to a switching converter **inside the stock
cluster** is still the 2026-08-06 hypothesis and is **not confirmed**. The check
(cluster unplugged, key ON, re-probe IM-11) was not run this session.

### 1.3 The modulator tracks engine speed — about 6 pulses per crank revolution

Periods were **counted by eye on saved screenshots** — the weakest input here.

| rpm | rev/s | periods counted | envelope frequency *(derived from order 6)* |
|---|---|---|---|
| 1400 | 23.33 | ~3.4 | ~140 Hz |
| 3000 | 50.00 | ~7.2 | ~300 Hz |

**Solid:** the envelope frequency rises with engine speed, the count roughly
doubling for a 2.14× rpm change. That ratio is independent of the graticule and
identifies the source as **engine-driven**, ruling out anything at a fixed rate.

**Not solid:** the value **6**, and therefore the 140/300 Hz figures, which are
computed *from* it. The counts are exactly what order 6 predicts
(`0.024 × 6 × 1400/60 = 3.36`, `= 7.20` at 3000), and a count anywhere in 3.2–3.6
gives 5.7–6.4. This is *consistency with* order 6, not independent confirmation.
`MEASURE:` the envelope period with x1–x2 cursors at two recorded rpm.

> **2026-09-12 conflict.** The charging ripple measured directly on IM-6 was
> **222 Hz at idle**, which implies **twelve** pulses per crank revolution at a
> ~1110 rpm idle, not six. Neither figure has been confirmed with cursors against
> an independently measured rpm. Do not use either as established.

Six per crank revolution would be a **rectifier** signature — no event in a 60°
V-twin four-stroke cycle occurs six times per revolution — which is what makes the
charging system the candidate. `VERIFY:` alternator phase count and rectifier
topology. No design impact either way: the filter is sized for the whole band.

### 1.4 The carrier is not synchronous with engine speed

| state | counter |
|---|---|
| engine stopped (2026-08-06) | 19.91 kHz |
| idle (several frames) | 20.17–20.22 kHz |
| 1400 rpm | 20.20 kHz |
| 3000 rpm | 20.56 kHz |

**Solid:** across a 2.14× speed change the carrier moved **20.20 → 20.56 kHz,
+1.8 %** (+3.3 % counting from engine-stopped). A synchronous oscillator would
change by a factor. The free-running attribution stands.

Note the 1400 rpm reading sits **inside** the idle spread, so no ordering finer
than "1400 vs 3000" is claimed. The unlabelled revved frame (20.39 kHz) falls
between them, which is consistent but is not evidence.

**Not established:** *why* it drifts. The rail was never measured at those rpm
points, so the supply explanation is untested. `MEASURE:` rail voltage alongside
the counter at two rpm. `MEASURE:` idle rpm — never recorded.

### 1.5 Decision — fuel front-end filter

- **RC corner ~10 Hz** (supersedes the provisional ~100 Hz). τ ≈ 16 ms —
  invisible on a gauge damped for slosh.
- **~1 s firmware moving average**, which does most of the work against the
  envelope: at 140 Hz hardware gives ~14× and the boxcar ~1/440.
- **Continuous ADC ≥ ~1 kHz** so the envelope cannot alias. The 20 kHz carrier
  never reaches the ADC (~2000× at a 10 Hz corner).
- **Filter first, ratio second** — the P4 ADC samples channels sequentially.
- The corner is deliberately over-specified: the envelope is asymmetric
  (+268 / −184 mV on one frame), so the carrier's running mean can wobble at the
  envelope rate. Frame averages are small (−16.0 to +6.7 mV), but a frame average
  over several envelope periods does not bound the wobble. Taking a pessimistic
  100 mV, the 10 Hz corner leaves ~7 mV and the average removes the rest.

**Note:** whether IM-12 is the right ratiometric reference at all is now in
question — see §2.6. The corner and the averaging stand regardless.

> **2026-09-12:** IM-12 has **no ADC path** on the v4 board. P4 ADC1 sits on
> GPIO 16–23; 16–19 are SDIO, 20 is J1850 RX, 21 is GPS RX when fitted, 22 is the
> fuel sender and 23 is touch reset. A ratiometric scheme that divides by a
> measured IM-12 therefore has no route as designed. **Open.**

---

## 2. The fuel sender — characterised, and not what the plan assumed

### 2.1 What was measured

All DMM, bike on the side stand. "Cluster" = the stock instrument cluster
connected to the IM plug or not.

| tank | engine | cluster | IM-11 (Y/W) | IM-12 (O/W) | ratio |
|---|---|---|---|---|---|
| ~1/8, odo 14397 | off, key ON | **on** | 1.6720 V | 12.280 V | 0.13616 |
| ~1/8 (repeat) | off, key ON | on | 1.6623 V | 12.226 V | 0.13597 |
| ~1/8 | **running** | on | 3.315 V (repeat 3.320) | 14.567 V | 0.22757 |
| ~1/8, settled, lamp on, odo 14398 | running | on | **3.1000 V** | 14.200 V | **0.21831** |
| **full**, odo 14400 | running | on | **1.0162 V** | 14.195 V | **0.07159** |
| full | off, key ON | on | 0.8540 V | not recorded | — |
| full | off, key ON | **off** | **0.6866 V** | not recorded | — |

Resistance, key **out**, cluster unplugged, DCV across IM-11↔IM-5 confirmed 0 V
first, meter leads 0.2 Ω (0.003 % of the reading, not subtracted):

| tank | IM-11 ↔ IM-5 |
|---|---|
| ~1/8 | **5.895 kΩ**; repeated with the meter leads reversed, same value |
| full | **5.9 kΩ** (leads not reversed at this level) |

Fill: **14.65 L to the brim**, odometer 14399, trip 1.8 at the pump.

> **Endpoint caveat.** The "reserve" voltage point was taken at odo 14398 and the
> fill at odo 14399, and the "full" point 1.4 mi after a **brim** fill. So the
> volumes attached to those two points (4.25 L and 18.9 L) each carry an
> unquantified offset: fuel burned between reading and pump, brim-versus-nominal
> capacity, and fuel burned after the fill. Small against 14.65 L, but not zero.

### 2.2 The sender is ACTIVE — item C1's premise was wrong

**The unpowered resistance is the same at both tank levels.** 5.895 kΩ at ~1/8
and 5.9 kΩ at full. A passive rheostat sender would have had to change
substantially between a near-empty and a full tank; this one did not change at
all. (No numeric factor is quoted here: converting the voltage ratio into a
resistance ratio requires the passive-divider model that §6 retracts.)

Therefore the plan's original C1 — "take the sender's resistance curve
empty→full" — **cannot work**: there is no resistance curve. The 5.9 kΩ is the
sender's static impedance when dead and carries no level information. The curve
has to come from **voltage while the sender is powered**.

The reading is **symmetric** — the same with the meter leads reversed at the ~1/8
point — which rules out a simple series diode. It does *not* prove linearity
(one test current, one level) and does not exclude symmetric protection
structures.

**What this does and does not prove about the sender type.** It establishes the
sender is an **active module**, not a rheostat. It does **not** single out
ultrasonic specifically — capacitive, magnetostrictive and electronics-plus-float
senders would all behave this way. The ultrasonic attribution (P/N 75210-09)
still rests on the `VERIFY:`-flagged and unchecked M-1249 citation.

> **2026-09-12 caveat.** An unpowered ohmmeter reading is not the sender's
> **output impedance under power**. The active-module conclusion rests on the
> reading being level-independent, which is sound; a numeric source impedance
> does not follow from it.

Independently: the level is **not on J1850** (Ride-2 low-vs-full bracket), so the
discrete tap remains the only route to an absolute gauge.

### 2.3 The sender drives the line itself

With the cluster **unplugged** and the key ON, IM-11 still sits at **0.6866 V**
(full tank). So the line is driven by the sender, not developed across the
cluster's pull-up. **We do not have to supply an excitation or a pull-up.**

The cluster does lift it: **0.8540 V with the cluster, 0.6866 V without** — +24 %.
So the sender is not a stiff source; it has real output impedance.

*Derived, model-dependent:* treating the sender as a Thévenin source behind the
measured 5.9 kΩ and the cluster as a pull-up to ~12.2 V gives a cluster pull-up of
**≈ 400 kΩ** (≈ 150 kΩ if that pull-up is fed from 5 V instead). Either way it is a
**weak sensing bias, not an excitation**. Two assumptions here are unverified: that
the 5.9 kΩ static figure is also the output impedance *under power*, and the rail
the pull-up references. `MEASURE:` the loading test settles the first.

> **2026-09-12: the loading test was attempted and is INVALID.** Full tank,
> engine running, cluster on: 3.522 V unloaded → 2.943 V with 9.822 kΩ →
> **2.293 V unloaded again**. The two unloaded readings differ by 1.229 V, more
> than the loading effect being measured — the line drifts for minutes after
> key-on. The A/B/A control is the only reason this was caught. **The output
> impedance under power is still unmeasured, and the hand-measured fuel track has
> been retired in favour of logging it with our own board.**

### 2.4 Direction and slope — measured

Two levels, engine running, cluster connected, both pins read in one sitting:

```
reserve (~4.25 L):  0.21831
full    (~18.9 L):  0.07159      ratio falls by a factor of 3.05
```

**Less fuel → higher voltage**, now measured rather than inferred. The 2026-08-06
session is consistent with this (its IM-11 sat lower, implying a fuller tank) but
**is not usable as a third point**: no IM-12 was recorded in that sitting, so the
ratio can only be estimated against a rail band — which method rule 5 forbids.

Reserve volume ≈ **18.9 − 14.65 = 4.25 L** (`VERIFY:` the 18.9 L capacity, which
comes from `companion/docs/CALIBRATION.md`, not the service manual; and see the
endpoint caveat in §2.1). Linear fit through the two points:

```
ratio ≈ 0.2609 − 0.01002 · V[litres]
```

**Extrapolated to an empty tank: ratio 0.2609 → 3.70 V at a 14.2 V rail, 3.91 V at
15 V.** Cluster-*off*, converting through the §2.3 model, roughly **3.6 V and
3.8 V**. All of these are **above the 3.327 V P4 rail**.

Caveat, stated plainly: this is a two-point linear extrapolation beyond the
measured range, and a tank's geometry is not linear. As a *design ceiling* it is
the right number to use; as a calibration curve it is not.

### 2.5 Front-end consequences — this is what the session changes

1. **A divider is mandatory.** The "maybe no divider at all" idea from earlier
   today is dead: the line can exceed the rail near empty.
2. **The divider must be high-impedance.** The sender's output impedance is of
   order kilohms. The discrete-lane 10 kΩ / 2.7 kΩ network would load it heavily
   and silently distort the calibration — numbers would look plausible and be
   wrong. Hundreds of kΩ, or a unity-gain buffer.
3. **A high-impedance divider gives the ~10 Hz corner almost for free**, since the
   R in the RC is already large.
4. **A clamp is mandatory** for the same reason as the discrete lanes.
5. `MEASURE:` **R and C still blocked** — on the sender's output impedance *under
   power* (the loading test) and on a cluster-off reference point.

### 2.6 An open question this session created

Every calibration point except one was taken with the **cluster connected**, and
the cluster demonstrably shifts the reading by 24 %. Our board replaces the
cluster, so the calibration that matters is **cluster-off**.

This does *not* require draining the tank again. Taking a cluster-on / cluster-off
pair at **one** level, plus the loading test, gives the conversion factor between
the two configurations; the existing reserve points then convert.

Also unresolved: whether IM-12 is the right ratiometric reference at all. The
sender drives its own output, so what it is ratiometric *to* is the sender's own
supply — which we have not identified.

---

## 3. Cluster behaviour — measured by accident, and useful

**Power-up.** After the IM plug was removed and refitted, the gauge started at
**mid-scale (half a tank)** — not zero and not the last stored value — then slewed
down over roughly **500–600 m of riding**, and only then lit the low-fuel lamp.

**Standstill.** Earlier the same day the lamp was **off at standstill with the key
ON** at the same tank level at which it had lit while riding.

Both match what the repo already records: level calibration, temperature
compensation and **update-only-while-moving** lived inside the stock IM. Combined
with two established facts — no dedicated low-fuel pin (all twelve IM pins are
mapped; fuel is pin 11 only) and no level or lamp on J1850 (Ride-2 low-vs-full
bracket) — the warning is, **by elimination**, computed by the cluster from the
pin-11 level. That is an inference from those two facts, not a direct measurement.

**Range-to-empty is not usable as a level annotation.** It read 27 mi before the
plug was pulled, **36 mi afterwards at a lower tank level**, then 178 mi after the
fill. Whether that is a reset or simply the range tracking the cluster's own
mid-scale-then-slew level estimate is **not established**; either way the number
cannot be used to annotate a level.

**Firmware requirements:** averaging, motion gating, hysteresis, quantisation to
the coarse 0..6-bar level, and an explicit "not yet valid" state after boot rather
than a confident wrong number. The stock behaviour — start mid-scale and slew — is
a choice we can improve on by seeding the filter with the first valid sample.

**Gauge linearity — suggested, not established.** At the reserve state the needle
sat between E and 1/4 (*read off screen*, from a photograph), while the tank
actually held ~4.25 L of 18.9, i.e. **~22 %**. That hints the gauge under-reads
volume near empty, which is the expected direction for a wide, shallow tank
bottom. But it is not a measurement: the needle position was eyeballed, and the
underlying level the cluster works with is quantised to **0..6 bars**, i.e. steps
of ~17 % of scale, so the gauge cannot resolve the difference being claimed.
`MEASURE:` needle position against known volumes, if the mapping needs to be
faithful to stock rather than merely correct.

---

## 4. Method rules added

Extends 2026-08-06 §3. Extended again by rules 10–12 on 2026-09-12.

5. **Record the tank level with every IM-11 reading**, and record IM-12 in the
   same sitting. IM-11 is the one line whose measurand changes on its own between
   visits. Compare only ratios taken in one sitting, never raw voltages.
6. **Vpp of a modulated signal from one frozen frame is not a number.** Two frames
   at the same sweep, state and carrier reading gave 452.00 mV and 273.33 mV — a
   1.65× spread from window placement alone. Compare frequencies and periods; for
   amplitude take the maximum over ~10 frames and record it as "max of N frames".
7. **Record which configuration the bike was in** — cluster connected or not. The
   cluster shifts IM-11 by 24 %, and it took most of a session to notice that
   readings were being mixed across configurations.
8. **A wandering reading is a range, not a value.** IM-11 with the engine running
   was reported as visibly drifting on the meter. Any single number from it is one
   sample, and single-sample comparisons across sessions are not evidence.
9. **Vpp also grows with window length even for a stationary signal**, because it
   is a max/min over the record — the engine-off 1 µs rows (33.3–48.6 mV against
   76 mV at longer sweeps) show it on this instrument. Never compare Vpp across
   different sweeps.

---

## 5. Equipment items closed

- **Persistence** — unavailable (§0). B1's "persistence ∞ for 15–20 flashes"
  becomes **Single with re-arming**, which is arguably stricter. *(2026-09-12: B1
  was actually run with **Normal** plus a control pass, which is easier and
  equally strict.)*
- **TRIGGER menu** — enumerated; Normal/Single available.
- **Probe integrity** — **closed**: 8.958 MΩ at 10X, 336.6 Ω at 1X. B1 unblocked.

---

## 6. Corrections and retractions

Several conclusions made during this session were wrong and are withdrawn here
rather than left in the record.

| claim | status |
|---|---|
| 2026-08-06 §1.4: filter corner **~100 Hz** | **superseded** → ~10 Hz + firmware averaging (§1.5) |
| 2026-08-06 §1.2 "still missing — blocks A1 close-out" | **done**; A1 closed |
| Working-note bracket "83 Hz … 8.3 kHz" for the envelope | **superseded** — the envelope tracks rpm (§1.3) |
| "Envelope amplitude falls with rpm" (452 → 256 mV) | **retracted** — 254.67 mV at 1400 rpm vs 294.67 mV at 3000 contradicts it; the spread is method (rule 6), not physics |
| "Carrier drifts ~1.8 % end to end" | **corrected** — +1.8 % is 1400→3000 rpm; end to end it is **+3.3 %** |
| **Cluster pull-up ≈ 37.5 kΩ** | **RETRACTED.** It was derived assuming the key-ON engine-off state is a passive divider through the sender's 5.9 kΩ. Refuted by the same-configuration pair: cluster **on**, key ON, engine off gives **1.6623 V at reserve and 0.8540 V at full** — the state varies with tank level, so the sender is active in it too. |
| **Implied sender resistance 10.5 kΩ / 2.9 kΩ** | **RETRACTED** — same reason; they assumed the sender is a resistor under power. Any "factor of N" for a hypothetical rheostat inherits this and is not quoted. |
| "The scope systematically reads lower than the DMM with the engine running" | **withdrawn as unproven.** Built on two single-sample comparisons (1.40 vs 1.575 on 2026-08-06; 2.52 vs 3.315 today). The line's reading visibly wanders with the engine running, so single samples cannot establish a systematic offset. The discrepancy itself is real but **unexplained**. *(2026-09-12: explained — the line drifts for minutes after key-on, in the same direction and of the same magnitude. The instruments agreed; the signal moved between the readings.)* |
| 2026-08-06 §4.1: engine-on scope Avg "not usable — vertical resolution" | **attribution probably wrong.** At 1 V/div resolution is not the issue. Undersampling of a spiky 20 kHz carrier is a better candidate — at 1 ms/div that is 12 µs/point, though the sweep for that particular DC frame was not recorded. `MEASURE:` read Avg at 20–50 µs/div where the carrier is properly sampled. *(2026-09-12: the undersampling explanation is **withdrawn** — drift accounts for it.)* |
| Instruction to zero-check **IM-11 ↔ IM-1** before the ohmmeter | **removed as meaningless.** IM-1 is permanent +12 V and IM-11 sits near ground, so that pair always reads ~12.8 V. The only meaningful check is IM-11 ↔ IM-5 = 0 V, the pair the ohmmeter goes across. |
| Linear fit intercept **0.2607** | **corrected to 0.2609** — the two-point fit through (4.25, 0.21831) and (18.9, 0.07159). |
| "First direct evidence for the **ultrasonic** sender" | **narrowed** — it is direct evidence for an **active** sender; several non-ultrasonic technologies fit equally (§2.2). |
| A reported "Vpp 4.20 mV" at 1 ms/div | **not a typo** — CH2, floating, at 50 mV/div. CH1 was 395.20 mV. |

---

## 7. C1 / C2 procedure — battery negative cannot be removed

Reaching the battery negative requires substantial disassembly, so the "ohmmeter
only with the negative disconnected" rule is **replaced by a test**, not waived.

- **C1 proceeded with the battery connected.** Hazard off, key **out**, cluster
  unplugged, **DCV across IM-11 ↔ IM-5 confirmed 0 V** (held, wiggled, re-read),
  then ohms. Worked cleanly both times.
- **C2 must not use an ohmmeter while connected** — it pairs IM-9/IM-10 against
  IM-6 and **IM-12**. `VERIFY:` the 12.805 V key-OFF figure often quoted for pin 12
  comes from the "power trio" survey of pins 1/6/12 and is not attributed per-pin
  anywhere. Treat pin 12 as live regardless; the cost of being wrong is a meter.
- **C2 is replaced by the 10 kΩ loading method**, which runs with the battery
  connected. `R_source = 10 kΩ · (V_unloaded / V_loaded − 1)`. *(In practice a
  measured 9.822 kΩ lead was used; see the 2026-09-12 findings.)*

---

## 8. Open items

- ~~`MEASURE:` **fuel loading test**~~ — attempted 2026-09-12 and **invalid** (see
  the box in §2.3). The hand-measured fuel track is retired.
- ~~`MEASURE:` **cluster-on / cluster-off pair at one tank level**~~ — the
  litres→volts curve will be built by our own board over several tanks instead.
- `VERIFY:` the ~20 kHz carrier's source (cluster unplugged, key ON, re-probe).
- ~~`VERIFY:` **GPIO 22 is claimed twice**~~ — **closed 2026-09-12**; `PINS.md`
  and `j1850_signal_board.md` agree that GPIO 22 is the fuel ADC.
- `VERIFY:` H-D bulletin **M-1249** for the ultrasonic attribution (P/N 75210-09).
  §2.2 narrows the sender to "active", which is weaker than "ultrasonic".
- `VERIFY:` what the sender's own supply is, and therefore what its output is
  ratiometric to (§2.6).
- `VERIFY:` tank capacity **18.9 L** against the service manual.
- `VERIFY:` alternator phase count / rectifier topology (§1.3).
- `VERIFY:` where the stock IM sourced fuel-temperature compensation (§3).
- `VERIFY:` 2C53T vertical resolution, multimeter DCV input impedance, whether
  multimeter COM and BNC ground are common, and whether the unit has a peak-detect
  acquisition mode — all absent from the manual.
- `MEASURE:` envelope period by cursors; rail voltage alongside the counter; idle
  rpm (§1.3, §1.4).
- `MEASURE:` needle position against known volumes, if stock-faithful gauge
  mapping is wanted (§3).
- ~~`MEASURE:` A2, A3, B1, B2, the G6 wire identity, and the IM-8 sub-connector.~~
  **A2, B1, B2, G6 and IM-8 all closed 2026-09-12.** A3 was dropped — it gates
  nothing.

---

## 9. Remaining measurement items

| item | what | state |
|---|---|---|
| **A1** | IM-11 signal character and front-end topology | **CLOSED for design** |
| **C1** | fuel sender resistance at two levels | **done — and it disproved its own premise** (§2.2). No further resistance work needed. |
| **Fuel front-end values** | R, C, divider ratio | blocked on the loading test + a cluster-off reference pair *(2026-09-12: both retired; the curve comes from the board)* |
| **B1** | turn-signal turn-off spike | **CLOSED 2026-09-12 — no excursion above +16 V or below −5 V** |
| **B2** | six-lane 10 kΩ loading test (also replaces C2) | **CLOSED 2026-09-12** |
| **A2** | IM-7 J1850 frame/bit shape | **CLOSED 2026-09-12 — 6.96 / 7.12 V dominant** |
| **A3** | cranking dip, incl. IM-11/IM-12 simultaneously | **dropped** — gates nothing |
| **G6 wire identity** | is the pin-6 divider tap the same wire as the power feed | **closed** — the lane is retired; (15,24) is fuel |
| **IM-8** | does the VSS sub-connector physically exist | **CLOSED 2026-09-12 — present but blanked, no wires** |
| **Cluster-removal / U1255** | does the bike start and run with the IM out | **CLOSED 2026-09-12 — it does, and no codes are shown** |
| **DTC non-zero + clear** | read U1255 with our board, then clear | still open; needs the finished board |

## 10. Deliverables owed to the repo

- **Fuel front-end** — topology decided (high-impedance divider or buffer + RC at
  ~10 Hz + clamp); **values blocked**. To be proposed as a diff before any commit.
- ~~Discrete-lane clamp decision (zeners mandatory)~~ — **reversed**; the zeners
  were rejected by measurement and removed.
- ~~Six additional P6KE16A BOM line — blocked on B1.~~ **Never created.** B1 is
  closed and the line is not being added.
- ~~GPIO 22 conflict resolution.~~ **Closed 2026-09-12.**
