# On-bike scope session 2026-08-06 — findings (A1, partial)

> **RESTORED TO THE REPO 2026-09-13.** This document existed only in the Claude
> project and was never committed here, while several repo documents cited its
> measurements. The audit of 2026-09-12 flagged that as an unverifiable evidence
> chain. Content is unchanged from the project copy; only this banner and the
> forward-pointer below were added.
> Restoration date corrected from September 12 to September 13 per the owner's
> restoration record; the measured content is unchanged.
>
> **Read with [`onbike-session-2026-09-12-findings.md`](onbike-session-2026-09-12-findings.md).**
> Decisions in §2.4 and §6 below (3V3 zeners mandatory, six P6KE16A) were
> **later reversed**: the zeners were rejected by measurement on 2026-07-31 and
> removed, and the P6KE line was never added. The measured numbers stand.

> **Partly superseded by
> [`onbike-session-2026-08-17-findings.md`](onbike-session-2026-08-17-findings.md).**
> A1 is now **closed**, the provisional ~100 Hz filter corner in §1.4 has been
> replaced by **~10 Hz + firmware averaging**, and the persistence question in
> §4.2 is closed as *unavailable on this unit*. Superseded passages are marked
> inline. Measured numbers below are unchanged and remain valid.

**Status:** session ended early — instrument batteries flat. A1 was ~90 % closed
here and finished on 2026-08-17; A2, A3, B1, B2, C1, C2 not started.

**Bike:** 2009 VRSCF, engine states as noted per line.
**Instrument:** FNIRSI 2C53T, 1 Kpts storage depth, 1 MΩ input.
**Ground:** crocodile on **IM-5** (BK/GN) for every measurement below.
**Attachment:** probe tip applied **directly to the original wires**, no T-taps
and no adapters. `VERIFY:` exact contact method — this affects how much of the
measured ripple is pickup rather than signal.

> Bench/plan material for this session stays out of the repo (Russian working
> doc, mirrored to `claude/` in the project). Only the measured numbers and the
> decisions they support are recorded here.

---

## 0. Sanity check (plan §2.8) — PASSED

Probe on **IM-1** (R/O, constant +12 V), 5 V/div, X1, DC, 1 ms/div, AUTO.

| reading | value |
|---|---|
| `Avg` | **12.62 V** |

Consistent with the earlier DMM figures for the same rail — **12.436–12.561 V
key ON, 12.780 V ACC, 12.805 V key OFF**, i.e. a 12.44–12.81 V spread across key
states. The scope, probe, ground and channel path are therefore trusted for
everything below.

Known-good baseline to return to after any confusion: `5 V/div · X1 · DC ·
1 ms/div · AUTO · Avg`.

---

## 1. IM-11 — fuel-level sender line

### 1.1 Key ON, engine OFF

| sweep | V/div | coupling | Vpp | Freq |
|---|---|---|---|---|
| DC level | 5 V | DC | `Avg` **1.38–1.40 V** (drifting) | — |
| 1 µs/div | 50 mV | AC | 44.51 mV *(window < 1 period — discard)* | 19.91 kHz |
| 10 µs/div | 50 mV | AC | **76.10 mV** | 19.91 kHz |
| 100 µs/div | 50 mV | AC | **75.85 mV** | 19.91 kHz |

Earlier sweep series on the same point (ranges over several frames):
10 ms 76–80 mV · 1 ms 75.8–76.9 mV · 100 µs 75.2–76.2 mV · 10 µs 75.55–76.36 mV ·
1 µs 33.3–48.6 mV.

### 1.2 Key ON, engine ON (idle)

| sweep | V/div | coupling | Vpp | Freq |
|---|---|---|---|---|
| 1 ms/div | 5 V | DC | `Avg` 1.40 V — **not usable**, see §4.1 | — |
| 1 µs/div | 50 mV | AC | 41.47 mV *(window < 1 period — discard)* | 20.22 kHz |
| 10 µs/div | 50 mV | AC | **89.68 mV** | 20.15 kHz |

> ~~**Still missing (blocks A1 close-out):** IM-11, engine running, AC, 1 ms/div
> and 10 ms/div.~~ **DONE 2026-08-17.** Result: the extra content is an
> **amplitude modulation** of this same 20 kHz carrier, with single-frame
> amplitudes ranging 89.7 → 424 mV pp, driven by a source proportional to engine
> speed at approximately **6 pulses per crank revolution**. See the 2026-08-17
> findings §1, which grades the evidence — the order "6" rests on eyeballed
> period counts and has a `MEASURE:` against it.

### 1.3 Reading

1. **A steady ~20 kHz ripple sits on the fuel sense line in both engine states**,
   and the frequency moves only **1.2 %** between engine off and engine running
   (19.91 → 20.15 kHz). An alternator- or ignition-derived component would track
   engine speed by a large factor; 1.2 % is ordinary thermal drift of an RC-timed
   oscillator. The source is therefore **free-running and not engine-synchronous**.
   *(2026-08-17: confirmed across 1400–3000 rpm — the carrier moved **+1.8 %**
   over that 2.14× speed change, **+3.3 %** counting from the engine-stopped
   19.91 kHz. Why it drifts is untested; the supply-voltage explanation is a
   hypothesis with a `MEASURE:` against it.)*
2. Amplitude rises 76 → 90 mV pp when the engine starts — consistent with the same
   converter running off a rail that went from ~12.5 V to ~14 V. *(2026-08-17:
   the 90 mV figure is one instantaneous sample of a modulated envelope, not a
   steady amplitude; single frames reached 424 mV pp.)*
3. **Working hypothesis, still open:** the oscillator is a switching converter
   inside the **stock instrument cluster**, which would also be what supplies the
   pull-up for a resistive fuel sender. If so, the ripple disappears once the
   stock cluster is removed. `VERIFY:` unplug the cluster and re-probe IM-11 from
   the harness side — two minutes, in exactly the configuration C1 requires.
   **This hypothesis is repeated as settled fact elsewhere in the docs; it is
   not.**
4. The IM-11 fundamental (~20 kHz, steady) and the IM-12 noise (impulsive,
   different fundamental — §2) are **different sources**. The 20 kHz is local to
   the fuel sense line, not a rail-wide phenomenon.

### 1.4 Decision — fuel front-end topology

The sender line carries a **DC level of ~1.4 V with ~5–6 % ripple**. That is not a
PWM-encoded signal: a PWM encoding would swing volts and its duty/average would
track tank level.

**DECIDED: resistive divider + RC low-pass. No demodulator, no capture timer.**
*(This part stands.)*

> ~~Provisional filter target: corner **~100 Hz**~~ — **SUPERSEDED 2026-08-17.**
> The corner is now **~10 Hz** plus a **~1 s firmware moving average**, with
> continuous ADC sampling at **≥ ~1 kHz**. Reason: with the engine running the
> ripple is amplitude-modulated at ~140–300 Hz over 1400–3000 rpm, and the
> carrier's asymmetry puts a small genuine low-frequency component of unmeasured
> size on the line. Full reasoning and arithmetic in the 2026-08-17 findings §1.5.

`f_c = 1 / (2π · R · C)`; cheapest form is a capacitor across the lower divider
leg, in which case the *parallel* resistance enters the formula.

**Exact R and C are deliberately not fixed yet — blocked on C1** (the sender's
resistance curve empty→full). The sender curve sets the divider, and the divider
sets the R in the RC. Note also that 1.4 V pushed through the *discrete-lane*
divider (10k/2.7k) would waste most of the ADC range, so the fuel lane needs its
own values. *(2026-08-17: the fuel lane may need no divider at all — pending the
second C1 point and a worst-case supply figure. The empty end of the level range
is still unbounded.)* *(2026-09-12: C1's premise is void — the sender is active
and has no resistance curve. A high-impedance divider or buffer is mandatory.)*

**Second, easily-missed requirement:** the ratiometric scheme divides IM-11 by
IM-12. Ratiometry cancels slow supply drift but **cannot subtract a 20 kHz ripple
that is present on IM-11 and absent on IM-12** — and the IM-12 reference channel
carries its own, different noise (§2). Therefore **both the signal channel and the
reference channel need the same RC filter**. *(2026-08-17 adds a second reason:
the P4 ADC samples channels sequentially, so at hundreds of hertz the ratio adds
noise rather than cancelling it — **filter first, ratio second**.)*

---

## 2. IM-12 — accessory rail (ratiometric reference)

All AC-coupled, ground on IM-5.

### 2.1 Key ON, engine OFF

| sweep | V/div | Vpp | Freq (counter — unreliable) |
|---|---|---|---|
| 1 µs/div | 50 mV | 10.45 mV | 41.62 kHz |
| 10 µs/div | 50 mV | 22.05 mV | 41.06 kHz |
| 100 µs/div | 50 mV | **51.50 mV** | 40.53 kHz |

### 2.2 Key ON, engine ON (idle)

| sweep | V/div | Vpp | Freq | verdict |
|---|---|---|---|---|
| 1 µs/div | 50 mV | 1.74 mV | 2.17 kHz | valid |
| 10 µs/div | 50 mV | 11.37 mV | 2.56 kHz | valid |
| 100 µs/div | 50 mV | 210.72 mV | 2.78 kHz | valid |
| 1 ms/div | 50 mV | 400 mV | 2.52 kHz | **CLIPPED — discard** |
| 10 ms/div | 50 mV | 400 mV | 2.80 kHz | **CLIPPED — discard** |
| 1 ms/div | 200 mV | 1.27 V | 232 Hz | **CLIPPED — discard** |
| 10 ms/div | 200 mV | 1.35 V | 578 Hz | **CLIPPED — discard** |
| 1 ms/div | 500 mV | **1.65 V** | 253 Hz | valid |
| 10 ms/div | 500 mV | **1.78 V** | 526 Hz | valid |

Final asymmetry frame — 10 ms/div, 500 mV/div, X1, AC:

| Vmax | Vmin | Vpp | Freq |
|---|---|---|---|
| **+780 mV** | **−840 mV** | 1.62 V | 466 Hz (meaningless) |

### 2.3 Reading

1. **The transient envelope plateaus at ~1.7–1.8 V pp** on top of ~14 V DC at idle.
   Found by widening the window until the reading stopped growing: 1.65 V at
   1 ms/div → 1.78 V at 10 ms/div, i.e. **+8 % across a 10× window change**. Take
   **1.78 V pp** as the working worst case.
2. **The disturbance is a roughly symmetric bipolar ripple, not one-sided spikes.**
   Reasoning: AC coupling removes the mean, so a train of narrow positive pulses on
   a flat baseline would read as a large positive against a small negative
   (e.g. +1.4 / −0.4 V). Measured +0.78 / −0.84 V — an 8 % difference — means the
   waveform spends comparable time above and below the mean.
3. **Every frequency-counter reading on IM-12 is noise.** 41.6 → 40.5 kHz engine
   off, 2.17 → 2.78 kHz engine on, then 232 → 578 Hz on the slow sweeps: the
   counter is chasing random edges of an impulsive waveform. Contrast with IM-11,
   where the counter locked to 19.91 kHz across three different sweeps. **Not
   recorded as a frequency.**
4. This envelope is **idle ripple only**. It says nothing about the turn-signal
   turn-off spike (B1) or about load dump — different phenomena, separate items.
5. *(Added 2026-08-17, and weaker than first written.)* Comparing like with like —
   both engine ON — IM-12's amplitude grows from **210.72 mV** at 100 µs/div to
   **1.78 V** at 10 ms/div, a factor of **8.4**. The same comparison on IM-11 is
   147.58 mV → 424 mV, a factor of 2.9. IM-12 therefore grows about 3× more
   steeply with window length than IM-11 does, which *suggests* IM-12 carries a
   genuine low-frequency ripple rather than a modulated carrier — but 8.4× is not
   by itself impossible for modulation, so this is an indication, not a proof.
   (An earlier version of this note quoted "~35×" by comparing the engine-**off**
   51.50 mV against the engine-**on** 1.78 V; that comparison was invalid.)
   `VERIFY:` settle it by watching IM-12 at 2 ms/div — for a genuine
   low-frequency ripple the band's **centre line** moves; for modulation its
   **thickness** does. Folded into A3.

### 2.4 Decision — discrete-lane divider margin

Worst measured DC at idle **14.108 V**, plus a positive peak of **~0.9 V**, gives
**~15.0 V** instantaneous.

> On that 0.9 V: it is **derived, not measured**. The only measured peak pair is
> **+780 / −840 mV** on a 1.62 V pp frame; 0.9 V is 1.78/2 assuming symmetry.
> Scaling the measured asymmetry to a 1.78 V pp envelope gives **+0.86 V**, and
> using the measured +0.78 V directly gives 14.89 V instead of 15.0 V. The
> conclusion below is unaffected — 0.9 V is the conservative choice.
> Note also that 1.78 V pp was measured **on pin 12 only**; applying it to all six
> discrete lanes is a conservative generalisation, not a per-lane measurement.

Divider 10k/2.7k → ratio 2.7 / 12.7 = **0.2126**.
15.0 V × 0.2126 = **3.19 V** at the P4 input, against the measured 3.327 V rail.
Margin ≈ **0.14 V (~4 %)**. (Design point was 14.4 V → 3.06 V.)

**DECIDED:**
- Divider values **unchanged** — idle ripple does not break them.
- The **3V3 zener clamps on all six discrete lanes move from optional to
  mandatory**. With only 4 % headroom left they are no longer a nicety; they are
  the only thing between this margin and the processor input.
- This decision does **not** cover the inductive turn-off spike. **B1 remains the
  gating measurement** for TVS/clamp sizing.

> **REVERSED 2026-07-31 / 2026-09-12.** The six 3V3 zeners were rejected by
> measurement — at the ~1 mA this divider delivers their knee sits at 2.2–2.6 V,
> below the P4's 2.475 V VIH, so a clamped lane can never read a valid HIGH. All
> six were removed. The replacement under consideration is a 1N5819 Schottky to
> 3V3 with Rb re-valued to 4.7 kΩ. The divider values are also no longer
> "unchanged": the 2026-09-12 IM-connector measurement puts two of four lanes
> below VIH with the bare 10k/2.7k. See
> [`onbike-session-2026-09-12-findings.md`](onbike-session-2026-09-12-findings.md) §4.

---

## 3. Method rules established this session

Worth keeping — they caught three separate false readings. Extended by two more
rules on 2026-08-17 (§4 there) and by rules 10–12 on 2026-09-12.

1. **Steady vs impulsive.** If Vpp is constant across every window that contains at
   least one period, the source is a steady oscillator. If Vpp keeps growing as the
   window widens (beyond the legitimate sub-one-period case), the source is
   impulsive **and the frequency counter is meaningless**.
2. **Clipping.** Vpp is valid only when the peaks visibly touch neither screen edge.
   A reading exactly equal to *8 divisions × V/div* is the screen, not the signal.
   **If the number GREW when moving to a coarser vertical, the finer setting was
   clipped** — and asymmetric clipping produces plausible-looking numbers
   (1.27 V vs the true 1.65 V), not obviously round ones. *(The screen is
   confirmed 8 rows × 12 columns as of 2026-08-17.)*
3. **Sub-period windows understate.** At 1 µs/div the window is shorter than one
   period of a 20 kHz signal, so Vpp is always low. Discard, don't average in.
4. **1 Kpts memory.** `time step ≈ (time/div × horizontal divisions) / 1000`, with
   horizontal divisions = **12**. Structure on the slow sweep, numbers on the fast
   sweep.

---

## 4. Open verifications and equipment state

### 4.1 `VERIFY:` 2C53T vertical resolution — do not use scope DC for fine levels

The engine-off and engine-on `Avg` readings on IM-11 (1.38–1.40 V vs 1.40 V) look
like proof that the sender level is independent of supply voltage. **That
conclusion is not supported.** At 5 V/div the whole signal occupies under a third
of one division, and the instrument's granularity there is comparable to the
~0.2 V difference being tested. Vertical resolution / ADC bit depth is **not stated
anywhere in the 2C53T manual** (all four language sections checked).

The DMM already answered this cleanly: **IM-11 = 1.376 V engine off, 1.575 V engine
running**, against IM-12 tracking the same way. **The ratiometric model stands.**
Use the DMM for DC levels; use the scope for ripple, shape and timing only.

> Note added 2026-08-17: those two DMM figures were taken at an **unrecorded tank
> level**, so they are valid as an engine-off/engine-on pair but are **not
> calibrated points on the level→voltage curve**. The 2026-08-17 doc uses the
> 1.376 V figure only as a ratio against an unknown level, and says so.
> `VERIFY:` no IM-12 DMM reading was recorded alongside it either — the rail band
> was substituted.

> Note added 2026-09-12: the fuel line **drifts for minutes after key-on**,
> starting high and decaying (3.522 → 2.293 V in one sitting). Any single DC
> reading taken shortly after key-on is not a level.

### 4.2 ~~`VERIFY:` 2C53T persistence~~ — CLOSED 2026-08-17: not available

The parameter table (manual p.40, EN) lists `Persistence — OFF, 500 ms, 1 s, ∞`,
but no entry point exists on this unit. All candidates were checked and came back
empty: the manual in all four languages, the **TRIGGER** short-press menu (which
turns out to be the general scope menu: `mode · edge · channel · CH on/off ·
probe · coupling · FFT · display mode · cursor`), the **orange MENU** button, and
the Home settings. Conclusion: the parameter table describes a device family, and
this firmware does not expose the feature.

**Consequence — B1's written procedure changes.** Replace "persistence ∞ for
15–20 flashes" with **Single**, level set just above the observed peaks, re-armed
repeatedly, SAVE on each catch. Slower, and arguably stricter: it records only
events that crossed the threshold. Normal and Single are both confirmed reachable
from the TRIGGER menu. *(2026-09-12: B1 was finally run with **Normal** rather
than Single — the flasher re-arms it ~1.3 times a second on its own — plus a
control pass at a threshold the signal does cross, to prove the channel was live.)*

### 4.3 `VERIFY:` probe integrity — hook tip failed

The 10X/1X probe's **hook-clip tip accessory** failed (the metal hook slides out of
the cap but no longer grips). This is a removable accessory; the rigid needle tip
underneath should still work, in which case **10X remains available and B1 is not
blocked**.

Check before relying on it — DMM between probe tip and BNC centre pin:
- **1X:** near 0 Ω (units to hundreds of ohms).
- **10X:** ≈ **9 MΩ** — arithmetic, not a datasheet number: 9 MΩ + the scope's
  1 MΩ input = 10 MΩ, hence the 10:1 division.
- Flex the tip while reading; the value must not jump.

If 10X reads open or erratic, the probe is dead and B1 waits for a replacement
(same class as the broken one: `6100 / 100 MHz / 10X-1X / 10X:600 Vpk / CAT II`).

**Do not improvise a 10:1 divider for B1.** The 1X BNC-to-leads adapter is
unshielded, its capacitance low-passes a fast edge, and it would **understate** the
spike — the worst possible error direction when the number is used to size
protection. B1 requires a real 10X probe.

*(2026-08-17: closed — 8.958 MΩ at 10X, 336.6 Ω at 1X, probe healthy.)*

### 4.4 What the 1X adapter set *can* do

If only the BNC-to-test-leads adapter is available: A1 DC part, A2 (J1850 level
confirmation, not edge times) and A3 are fine at 5 V/div. The AC part of A1 is
marginal — take a noise-floor reading first with both lead tips shorted together at
the ends, same 50 mV/div · 10 µs/div. Under ~15–20 mV the 76 mV signal is still
readable; near 40–50 mV the measurement is void. *(2026-08-17: the instrument's own
open-input floor is **4.20 mV** at 50 mV/div, so the 15–20 mV threshold has
comfortable room above it.)*

### 4.5 Carried-over verifications (unchanged)

- `VERIFY:` 2C53T multimeter DCV input impedance — absent from all four language
  sections of the manual.
- `VERIFY:` whether the 2C53T's multimeter COM and the BNC ground shell are common.
- ~~`MEASURE:` fuel sender resistance curve, empty → full (item C1).~~ **VOID
  2026-08-17** — the sender is an active module and has no resistance curve.

---

## 5. Remaining measurement items

Superseded by the table in the 2026-08-17 findings §9; kept here for the record of
what this session left open.

| item | what | state as of 2026-08-17 |
|---|---|---|
| **A1** | IM-11 engine running, AC, 1 ms/div + 10 ms/div | **CLOSED** |
| **A2** | IM-7 J1850, DC 5 V/div, 1 ms/div, AUTO — confirm the pulse train | not started |
| **A3** | cranking dip, IM-6/IM-12 then IM-1/IM-12 (cluster plugged) | not started |
| **B1** | turn-signal turn-off spike — **priority**; needs 10X + Normal/Single | unblocked on §4.2; probe check (§4.3) outstanding |
| **B2** | six-lane 10 kΩ loading test (cluster unplugged) | not started |
| **C1** | fuel sender resistance IM-11↔IM-5 — **blocks the fuel divider + filter values** | voltage point 1 taken; resistance pending |
| **C2** | pull-up location (battery negative removed) | **replaced** by the B2 loading method — the battery negative is not reachable on this bike |

*(2026-09-12: A2, B1 and B2 are all closed. See the 2026-09-12 findings.)*

C1 and C2 need only a multimeter and can be done without the scope — and C1 is on
the critical path for the fuel front-end decision, ahead of B1.

## 6. Deliverables owed to the repo

- Fuel front-end section (divider + RC, both channels) — topology and corner now
  decided (see 2026-08-17 §1.5); **values still pending C1**. To be proposed as a
  diff before any commit.
- ~~Discrete-lane clamp decision (§2.4) — zeners mandatory~~ — **reversed**, see
  the box in §2.4.
- ~~Six additional P6KE16A BOM line — still blocked on B1.~~ **Never added.** B1
  closed 2026-09-12; the line is not being created. Reasoning in the 2026-09-12
  findings §7.1 and in `../../../docs/schematics/bike-power-chain.bom.md`.
