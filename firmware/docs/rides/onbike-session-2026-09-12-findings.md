# On-bike session 2026-09-12 — findings

Supersedes nothing; extends
[`onbike-session-2026-08-17-findings.md`](onbike-session-2026-08-17-findings.md).
Where the two disagree, **this document wins** and the disagreement is listed
explicitly in §11.

> **AUDIT 2026-09-12:** the referenced 2026-08-17 and 2026-08-06 findings
> files were absent from this working tree. `VERIFY:` restore those primary
> records before treating their copied figures as traced measurements.
> **Closed 2026-09-13:** both restored documents were independently read;
> the evidence reconciliation is in §13. The original absence finding was valid.

This was the last scheduled measurement session.

> ~~**No further on-bike measurement is required before the full board is
> assembled and tested** — owner decision, 2026-09-12. Everything still unknown
> after this session is either a datasheet lookup, a firmware question, or
> something our own board will log automatically once it is running.~~
>
> **SUPERSEDED 2026-09-13 — read the correction immediately below before acting
> on anything in this document.** The struck sentence is kept because the rest
> of this document was written against it.

**Correction 2026-09-13:** the preceding claim, and the accompanying advice
that a marker scan found "none requires the motorcycle", were wrong. **No
further measurement sessions are planned** (no meter-list session at the bike),
but deliberate bike tests and riding observations remain; §13 separates them.
Open prose, notably hazard-on cold starts, was missed by a marker-only scan.

Most of the session was run with the **stock instrument module unplugged**.
Every result below states the cluster state, per rule 7.

> **Audit qualification:** §§1 and 6 do not individually state the cluster
> state. `VERIFY:` recover it from the session record before claiming this
> rule was followed for every result.

> **Revision note.** The first version of this document was written before the
> repository working copies were re-read, and it contained five errors of its
> own — it treated the P4 VIH as unknown when the repo already records it,
> referred to the six 3V3 divider clamps as fitted protection when they were
> rejected and removed on 2026-07-31, proposed repurposing lane G6 when G6 had
> already been repurposed on 2026-08-05, and missed that this session's B2
> measurements are precisely the ones `j1850_signal_board.md` names as the
> decider between divider options A and B; it also called decoded speed a blocker.
> All five are listed in §11. **Count corrected 2026-09-13:** the previous
> "four" omitted speed; §11.1 has six rows and §11.2 five, eleven total, not nine.

---

## 0. Session conditions

| Item | Value |
|---|---|
| Odometer | 14401 mi |
| Trip A | 4.3 mi |
| Trip since fill | 2.5 mi |
| Fuel gauge | full; range-to-empty 181 mi |
| Ridden since 2026-08-17 | ~1 mi — **tank effectively unchanged** |
| Instrument | FNIRSI 2C53T, 10X probe, screen 12 col x 8 rows |
| Test lead | 9.822 kOhm, ring-out confirmed |
| Ground reference | IM-5 (BK/GN) for every measurement below |

Battery, measured at IM-1 against IM-5:

| When | Key OFF | Key ON |
|---|---|---|
| Session start | 12.40–12.50 V | 11.90–12.00 V |
| After the engine had run | 13.046 V | — |

For comparison, 2026-07 recorded **12.805 V** at key OFF and about half this
key-on sag. The battery is measurably weaker than in July. It recovered to
13.046 V after running, part of which is surface charge. This did not block
anything today, but it is why the session was ordered to put engine-dependent
work early.

---

## 1. A2 — J1850 bus levels — **CLOSED**

IM-7 (LGN/V), CH1, DC, 10X, 2 V/div, AUTO trigger, **200 ms/div**.
The slow sweep was the trick that made this work: at 1 ms/div on a bursty bus
AUTO returns idle line, not bus peaks.

| State | Vmax | Vmin | Avg | Vpp | Freq |
|---|---|---|---|---|---|
| Engine off, key ON | 6.96 V | 0 mV | 160 mV | 6.96 V | 0 |
| Engine running | **7.12 V** | 80 mV | 728.16 mV | 7.04 V | 810 Hz |

The 810 Hz figure is **meaningless** — an aliased counter reading on a bursty
waveform sampled at 200 ms/div (rule 1.10). It is recorded only so nobody
re-derives a bus bit rate from it.

**Result: textbook VPW.** Dominant ~7 V, recessive ~0 V. The bus does not sit
at 12 V and never did.

**Consequence — RX divider margin.** The receiver divider is 10k/4.7k, ratio
4.7/14.7. A 6.96–7.12 V dominant therefore lands at **2.225–2.276 V at the GPIO**,
not the 2.4 V the design assumed.

**VIH is not an open question.**
[`../../../docs/schematics/j1850_signal_board.md`](../../../docs/schematics/j1850_signal_board.md)
already records it from the ESP32-P4 datasheet: **VIH = 0.75 x VDD = 2.475 V**
at a 3.3 V rail. So:

```
dominant 6.96 ... 7.12 V  x  4.7/14.7 = 2.225 ... 2.276 V at the GPIO
VIH                                 =  2.475 V
margin                              =  -250 ... -199 mV   NEGATIVE
```

**The RX divider does not meet VIH, by about a fifth of a volt.** The decoder
nevertheless works — 312 consecutive clean sends on 2026-07-24 — so something
is helping it: most plausibly that VIH is a guaranteed minimum rather than a
typical switching point, and this particular part switches lower. That is a
margin we are consuming without having specified it, and it is a credible
contributor to the bad-CRC rate under engine EMI.

    Action, not a measurement: re-value R2. Raising R2 from 4.7k to 10k takes
    the ratio from 0.320 to 0.500 and the dominant level to 3.48 ... 3.56 V,
    which is above the 3.3 V rail and needs a clamp. R2 = 6.8k gives 0.405 and
    2.817 ... 2.882 V, +342 ... +407 mV of margin, with measured recessive
    0 ... 0.080 V becoming 0 ... 0.032 V. Proposed, not decided - it touches a board that is in service and
    passing.

---

## 2. The fuel line drifts for minutes after key-on

Intended as a source-impedance loading test on IM-11. Full tank, engine
running, cluster **connected**, A/B/A pattern:

| Step | Y/W (IM-11) | O/W (IM-12) |
|---|---|---|
| unloaded | 3.522 V | 14.503 V |
| with 9.822 kOhm to IM-5 | 2.943 V | — |
| unloaded again | **2.293 V** | — |

The two unloaded readings differ by **1.229 V**, monotonically downward, and
the drift is larger than the loading effect it was supposed to measure. The
test yields nothing and the A/B/A control is the only reason we know that.

**The line decays for minutes after key-on, starting high.** This
retro-explains the 2026-08-17 scope-vs-DMM puzzle (3.315 V on the scope, then
2.52 V on the DMM minutes later — same direction, same magnitude class).

    RETRACTED: the "undersampling" explanation offered for that puzzle in the
    2026-08-17 document. It was wrong. The instruments agreed; the signal moved
    between the readings.

**Qualification 2026-09-13:** the restored August 17 record says scope and DMM
are modes of one instrument, never simultaneous. September's 1.229 V drift
makes drift a plausible explanation, not proof that those earlier readings
agreed. The undersampling retraction stands; its replacement certainty does not.
`VERIFY:` matched-time comparison if instrument agreement ever gates a decision.

**Decision: the hand-measured fuel track is retired.** It existed to choose a
front-end topology. The topology is chosen (§12). The litres-to-volts curve
will be built by our own board over several tanks, which also captures the
settling behaviour for free and does so with a timestamp on every sample —
something a person with one meter and two hands cannot do.

---

## 3. Stock cluster removal — **CLOSED, best case**

Listed in [`../../../docs/ROADMAP.md`](../../../docs/ROADMAP.md) as near-term
follow-up #3 and in
[`../../../docs/phases/phase3-cluster.md`](../../../docs/phases/phase3-cluster.md)
as "the largest remaining unknown in this phase, because a bad answer changes
the install strategy rather than a component value."

| Test | Result |
|---|---|
| Key ON, stock IM unplugged | no fault behaviour observed |
| Start attempt, stock IM unplugged | **started immediately** |
| Ran with stock IM unplugged | yes, for the whole session |
| After reassembly: starts | yes |
| After reassembly: codes shown on stock cluster | none |

**There is no immobiliser or TSSM lockout tied to the instrument module.**
IM simulation is sufficient. The stock cluster does **not** have to remain
wired in parallel. This unblocks the Phase 3 install strategy.

    VERIFY: "no codes shown" proves no active lockout; it does not prove no
            code was STORED. Stored codes need a scanner — our own board's
            DTC probe (dtc-read-probe.md) can do this once fitted.

---

## 4. B2 — the six discrete lanes

Cluster unplugged, key ON, engine off unless stated. Black on IM-5.

| Lane | IM pin | State A | State B | Source impedance |
|---|---|---|---|---|
| high beam | IM-2 (White) | low beam 0.0299 V | high beam **11.190 V** | stiff (lamp) |
| turn L | IM-3 (Violet) | off 0 V | on 0 … **11.995 V** flashing | stiff (lamp) |
| turn R | IM-4 (Brown) | off 0 V | on 0 … **11.901 V** flashing | stiff (lamp) |
| neutral | IM-10 (TN) | in neutral **0 V** | in gear **11.380 V** | **~11 Ohm** |
| oil | IM-9 (GN/Y) | engine off **0 V** | engine running — see §5 | see §5 |
| fuel | IM-11 (Y/W) | analog — characterised 2026-08-17 | | ~kOhm, active sender |

Neutral loading test, in gear (the higher state):

```
unloaded 11.378 V -> with 9.822 kOhm 11.365 V -> unloaded again 11.378 V
R_source = 9.822 kOhm * (11.378 / 11.365 - 1) = 11.235 Ohm
Resolution-only bounds, allowing +/-1 mV on EACH voltage: 9.506 ... 12.965 Ohm.
VERIFY: meter accuracy, correlated error and load-resistor uncertainty;
these are not full measurement-uncertainty bounds.
```

The two unloaded readings are **identical to the millivolt** — no drift at all
on this line, in sharp contrast to §2. Eleven ohms is a wire.

**Neutral is active-LOW**: grounded by the neutral switch when in neutral,
pulled to ~11.4 V by the harness when in gear. Firmware must invert it.

The lamp lanes were **not** loading-tested and do not need to be: a hot
filament is single-digit ohms, so a 9.8 kOhm load cannot move them by
construction. Only switch- and sensor-driven lanes carry the "where does the
pull-up live" question.

**Result for five of six lanes: the stock cluster supplied no pull-up. The
harness drives them. No schematic change.**

### 4.1 These numbers decide divider option A versus option B

This is the most consequential result of the session, and it was not recognised
as such until the repository was re-read.

[`../../../docs/schematics/j1850_signal_board.md`](../../../docs/schematics/j1850_signal_board.md)
carries an open A-versus-B decision for the six divider lanes, and names exactly
one measurement as the decider:

> the actual HIGH voltage present on each of the six discrete wires at the IM
> connector ... with the ignition ON and the engine NOT running

**That is what §4 above is.** Applying the ratio that document measured on the
built board with the clamps removed — **0.2120**, flat within resolution across
a 9–16 V sweep — against the recorded **VIH = 0.75 x VDD = 2.475 V**:

| Lane | IM pin | Measured HIGH | x 0.2120 | vs VIH |
|---|---|---|---|---|
| high beam | IM-2 | 11.190 V | 2.372 V | **FAIL, −103 mV** |
| turn L | IM-3 | 11.995 V | 2.543 V | pass, +68 mV |
| turn R | IM-4 | 11.901 V | 2.523 V | pass, +48 mV |
| neutral | IM-10 | 11.380 V | 2.413 V | **FAIL, −62 mV** |

**Two of the four fail.** The two that pass do so by less than 70 mV.

**Qualification retained on landing, 2026-09-13:** "fail" means a calculated
failure to meet guaranteed VIH, not a measured P4 misread; below VIH is undefined,
not guaranteed LOW. Connector readings times one measured divider ratio are not
loaded GPIO measurements. The weak-battery condition is a legitimate robustness
concern, not an excuse to dismiss it; it supports the proposed B remedy without
proving B is the only solution or that the owner has adopted that rework.

### 4.2 Why the lanes sit below the battery — measured, not assumed

The same document worried that "a lamp line sitting a few tenths below battery"
would eat option A's margin, and noted nothing in the project had measured it.
Measured now, against IM-1 at 11.90–12.00 V key ON:

| Lane | Drop below IM-1 |
|---|---|
| high beam IM-2 | **0.71 – 0.81 V** |
| neutral IM-10 | 0.52 – 0.62 V |
| turn R IM-4 | −0.001 … +0.099 V (midpoint +0.049 V) |
| turn L IM-3 | −0.095 … +0.005 V |

The turn-signal lines are driven essentially at the rail. The high-beam and
neutral lines lose half a volt to a volt upstream. The fear was correct and the
worst case is larger than "a few tenths".

### 4.3 The honest caveat, and why it does not rescue option A

The battery was **weak** on the day: 11.90–12.00 V at IM-1 with the key on,
against a **key-OFF** 12.805 V reference (also recorded in the August 5 survey).
`VERIFY:` a healthy battery's key-ON lane gains have not been measured. If each
lane gained an assumed 0.5–0.9 V, the calculated margins would be beam
**+3–88 mV**, turn L **+174–259 mV**, turn R **+154–239 mV**, neutral **+44–128 mV**.

So option A is not unconditionally broken. It is broken **exactly when the
battery is tired** — which `j1850_signal_board.md` itself already identifies as
a normal operating condition rather than an edge case, because neutral, oil and
hazards all have to read correctly with the engine stopped.

A design that works on a good battery and silently mis-reads neutral and high
beam on a weak one is not acceptable for a cluster. **Option B.**


---

## 5. IM-9, the oil lane — the session's main finding

### 5.1 What it is

**IM-9 is a bare switch to ground with no pull-up anywhere in the harness.
The pull-up lived in the stock cluster. Our board must supply it.**

This is the third schematic change the B2 block was designed to catch, and the
only one it actually found.

Evidence, in the order it was obtained:

| # | Configuration | Result |
|---|---|---|
| 1 | cluster off, engine running, DMM | 1.60 V, wandering |
| 2 | cluster off, key ON engine off, DMM | **0.000 V** |
| 3 | cluster off, engine running, DMM, repeat | 1.33 V |
| 4 | cluster off, engine running, scope, six frames incl. throttle | Avg 0.900–1.28 V, Vmax 1.76–2.64 V, counter 724–1040 Hz |
| 5 | cluster off, key ON engine off, **9.822 kOhm pull-up to IM-6** | **0 V** |
| 6 | cluster off, engine running, same pull-up, scope | idle Avg 13.60 V, Vmin 12.60 V |

Reading 2 is a real, hard zero: the oil pressure switch is closed at zero
pressure and holds the line down firmly. Readings 1, 3 and 4 are an
**unterminated wire acting as an antenna** — a level anchored to nothing, hash
of about 1 V, occasional 2.2–2.6 V spikes from ignition and injector
switching, and a frequency counter producing nonsense. Opening the throttle
changed nothing, which a real pressure-derived signal would not do.

Reading 6 settles it: with our own 9.822 kOhm pull-up the line reaches the
**full charging rail** and stays there, minimum 12.60 V. Nothing in the
harness holds it down, and nothing else loads it.

### 5.2 What it is not

    RETRACTED: "R_source(IM-9) ~= 1.46 kOhm (bounds 1.28 ... 1.65 kOhm)",
    derived in this session from 5.677 / 5.024 / 5.866 V.

That loading test contradicts all six other observations. Under the confirmed
model a 9.822 kOhm load to ground would have collapsed a floating line to near
zero; it did not. The most likely cause is a probe landing on a neighbouring
pin — the bottom row of the DTM06-12S is numbered **inverted** (12,11,10,9,8,7
left to right) and the test was performed one-handed while holding two probes
and a load lead. **Six observations against three from one unrepeated test:
the three are discarded.**

**Qualification retained on landing, 2026-09-13:** wrong-pin probing is plausible,
not demonstrated; the observations share states and are not independent votes.
The discarded triplet is internally coherent: with unloaded midpoint
`(5.677+5.866)/2=5.7715 V`, `9822·(5.7715/5.024−1)=1461.4 Ω`.
It could instead be the correct pin in a different state or with an intermittent
tap; the original retraction remains a historical judgment, not a proved pin
error. `VERIFY:` continuity/state and matched loading if that distinction gates
the design. A pressure threshold switch staying open when revved is normal;
the throttle observation does not disprove such a switch. The pull-up test
supports the proposed bias but does not prove zero other loading.

    RETRACTED: "the oil switch chatters at ~50 % duty with the engine running",
    derived from a reported max 14.590 V / mean 7.272 V.

That mean came from a recording function whose window included the engine-off
period, when the line sat at 0 V. Roughly half a window at 0 V and half at
14.59 V averages to 7.27 V. The scope frames show minimum **12.60 V** — the
switch is open and stays open. **The associated suggestion to check oil
pressure with a gauge is withdrawn.** There is no evidence of an oil pressure
problem on this motorcycle.

### 5.3 What the lane needs — and a second, independent vote for option B

The lane cannot work as built: with the switch open and no pull-up the input is
undefined. A pull-up is required. Its value depends on which divider option the
board ends up with, and the arithmetic is decisive.

With a pull-up Rpu from the +12 V rail to the lane input, the lane itself
(Ra + Rb) loads it. Solving for the node voltage at **assumed 11.95 V of rail**,
the midpoint of today's IM-1 range, not a measured row-1/IM-6 voltage:

`VERIFY:` actual pull-up feed voltage; the table is CALCULATED from this assumption.

| Option | Lane R | Rpu | Node voltage | vs VIH 2.475 V | Current when the switch closes |
|---|---|---|---|---|---|
| A (Rb 2k7, ratio 0.2120) | 12.7 kOhm | 2.2 kOhm | 2.16 V | **FAIL** | 5.4 mA |
| A | 12.7 kOhm | **~300 Ohm** | 2.474937 V | at threshold; no guaranteed margin | **39.833 mA** |
| **B (Rb 4.7k, ratio 0.3197)** | 14.7 kOhm | **4.7 kOhm** | **2.895 V** | pass, +420 mV | **2.543 mA** |
| B | 14.7 kOhm | 3.3 kOhm | 3.120 V | pass, below measured 3.494 V clamp | 3.621 mA |
| B | 14.7 kOhm | 2.2 kOhm | 3.323 V | pass, below measured 3.494 V clamp | 5.432 mA |

**Under option A the oil lane needs a ~300 Ohm pull-up drawing ~40 mA through
the oil pressure switch, continuously, whenever the key is on and the engine is
not running.** That is an unreasonable load for a sensor switch and a
significant parasitic drain. Under option B the same job is done by 4.7 kOhm at
2.5 mA.

**Proposed: Rpu = 4.7 kOhm, from the row-1 +12 V rail to the G5 lane input
(1,22), conditional on option B.** One resistor onto a rail that is already
routed the full width of the board. No rework of the existing lane.

CALCULATED at 14.15 V, B with the proposed 4.7 kOhm pull-up has an
unclamped node of **3.428 V**, not the **3.494 V** measured on a different
bench circuit at 16.00 V without this pull-up. The B 3.3k / 2.2k rows would
reach 3.694 / 3.935 V before clamping. `MEASURE:` actual oil node and clamp
current with Rpu fitted. A's two listed rows reach 2.557 / 2.931 V without a clamp.

    This is the second independent argument for option B in this document.
    The first is section 4.1. They were arrived at separately and agree.

---

## 6. IM-6 — the board's own supply — and a wrong part already fitted

IM-6 (Grey, switched +12 V) is what the signal board and, through it, the
power board are fed from. It was characterised as a by-product of §5, then
measured properly.

| Method | Result |
|---|---|
| DMM DC, engine idling | **14.1–14.2 V**, slow wander |
| Scope, AC, 1 V/div, 2 ms/div, idle | **Vpp 1.63 V**, +808 / −824 mV, **222 Hz** |
| Scope, DC, 5 V/div, idle (coarse) | Avg 13.60 V, Vpp 2.00 V, 306 Hz |
| Scope, DC, 5 V/div, throttle open (coarse) | Avg 13.94 V, Vpp 2.60 V, 440 Hz |

Trustworthy figures are the DMM mean and the AC ripple. Combining them:

```
mean 14.15 V   ripple +/- 0.82 V   peak ~14.97 V   trough ~13.33 V   (idle)
```

CALCULATED midpoint approximation, not measured extrema: using the recorded
AC offsets gives 14.958 / 13.326 V at mean 14.15 V. Allowing the full measured
14.1–14.2 V mean gives peak 14.908–15.008 V and trough 13.276–13.376 V,
before instrument uncertainty and non-simultaneous sampling.

### 6.1 TVS1 is the wrong part

The power chain is IM-6 -> F1 -> D2 SB560 -> **TVS1 P6KE16A** -> mini560.

~~`VERIFY:` P6KE16A parameters from recollection.~~ **Closed 2026-09-13:**
manufacturer values and citations are in the [power BOM](../../../docs/schematics/bike-power-chain.bom.md):
stand-off 13.6 V, breakdown 15.2–16.8 V. **Correction:** IM-6 was measured
**before D2**; TVS1 is after it and sees the rail minus a load-dependent Schottky
drop. No post-D2 waveform was recorded. The earlier "conducts continuously and
fails short" argument is withdrawn: exceeding stand-off does not prove damaging
avalanche, and even the upstream ~15.0 V idle peak is below 15.2 V.
`MEASURE:` loaded post-D2 DC/ripple, TVS current and temperature.

**Target change: TVS1 P6KE16A -> P6KE18A** (VRWM 15.3 V, VBR 17.1 … 18.9 V).

**Retained as prudence 2026-09-13, not proof of an imminent failure or a fitted
swap.** P6KE18A's rated clamp is 25.2 V. `VERIFY:` mini560 absolute maximum
input remains open for the complete module; the MP1584 IC limit is now confirmed
as −0.3…+30 V, not the 4.5–28 V recommended operating range. Thus rated IC
headroom is 30−25.2 = **4.8 V**. Identify module capacitor/inductor/other limits.
The higher-input-converter suggestion is **withdrawn** on this corrected basis.

A related proposal — **six more P6KE16A as transient clamps on the discrete
lanes** — was floated in conversation but **was never written into the repo
BOM**, so there is no line to correct or delete. It is superseded on its
merits in §7.1. **Do not buy them.**

### 6.2 Ripple frequency

222 Hz at idle on a clean AC-coupled waveform. At twelve rectifier pulses per
crank revolution that is 1110 rpm, which is a plausible V-Rod idle.

    VERIFY: this implies TWELVE pulses per revolution, whereas A1
            (2026-08-17) concluded SIX from eyeballed envelope periods on
            IM-11. The two do not agree. The 222 Hz figure was taken on a
            clean periodic waveform on a fine range and deserves more weight
            than a counter reading on hash, but neither has been confirmed
            with cursors. Do not use either number as established.

Side note for firmware: ripple frequency is a usable rpm proxy that needs no
bus traffic. Not needed — rpm comes from J1850 — but recorded.

---

## 7. B1 — turn-signal switching transients — **CLOSED**

Cluster unplugged, key ON, engine off. CH1, DC, 10X, **10 V/div,
100 us/div**, trigger mode **Normal** (not Single — the flasher supplies ~1.3
switching events per second by itself, so Normal auto-rearms through ~20
cycles without the operator touching anything).

| Pass | Edge | Level | Result over ~20 cycles |
|---|---|---|---|
| control | rising | **+6 V** | **triggered** — captured the normal turn-on edge |
| 1 | rising | +16 V | no trigger, IM-3 and IM-4 |
| 2 | falling | −5 V | no trigger, IM-3 and IM-4 |

Control frame: **0 -> 12.40 V**, soft, no overshoot.

    MEASURE: rise time by cursors. Read off the graticule as roughly
             50 ... 100 us. Not needed for any decision.

Caveat: at 10 V/div the noise floor itself reaches −2.00 V, so this test does
**not** exclude negative excursions smaller than about 5 V. It does not need
to — see below.

**The control pass is what makes this result usable.** A Normal-mode screen
that never updates looks identical whether there is no transient or the
channel is dead. Without the +6 V control, "we saw nothing" would have been
worthless (rule 10).

### 7.1 What B1 does and does not settle

**It does not, on its own, justify deleting protection.** A negative result
over twenty cycles on one motorcycle on one afternoon is weak evidence, and the
proposal it was meant to settle — six P6KE clamps on the discrete lanes — has
to be judged on the circuit, not on the absence of a trace.

**A correction to the first draft of this document.** That draft argued the six
P6KE were unnecessary because "Ra 10 kOhm plus the 3V3 clamp absorbs a load
dump". **There are no 3V3 clamps.** All six were rejected by measurement on
2026-07-31 — at the ~1 mA the divider delivers, a 3V3 zener sits at 2.2–2.6 V,
inside the signal range and below VIH, so the lanes could not read a guaranteed
HIGH with them fitted. They have been removed. Arguing from a part that is not
on the board is exactly the error this project's rules exist to prevent.

What is actually true:

- **Under option A** the lane's only protection is Ra plus the P4's own input
  structure. `j1850_signal_board.md` is explicit that this is "survivable for a
  millisecond-scale event, not for a sustained one". A sustained overvoltage —
  a real load dump — is **not** covered. Option A therefore has a genuine gap
  that a TVS would fill.
- **Under option B** each lane node gets a 1N5819 Schottky to 3V3 (decided
  2026-08-02). That clamps sustained overvoltage as well as transient, with Ra
  limiting the current: at 60 V on the wire, (60 − 3.6)/10 kOhm = **5.6 mA**
  into the 3V3 rail per lane. **Option B closes the gap, so the six P6KE become
  redundant.**

> **AUDIT:** 5.6 mA is rounded **Ra current**, not all rail injection. At the
> assumed 3.6 V node, subtract 3.6/4.7k: **4.874 mA/lane**, or **24.370 mA
> for five discretes**. Ra dissipates **0.318 W** at 60 V. `VERIFY:` resistor
> pulse/continuous ratings, diode temperature and rail sink capacity in every
> power state. The proposed 200 Ω bleed sinks only **16.5 mA at 3.3 V**.
> The 16 V bench test does not establish sustained 60 V protection.

**Conclusion: the six P6KE are not needed — because the board is going to
option B (§4.1, §5.3), not because B1 found nothing.** If option A were somehow
revived, the six-TVS question would have to be reopened with it.

B1's measured contribution is **no captured excursions above +16 V or below
−5 V on IM-3/IM-4 during the tested cycles**. It does not exclude smaller,
rarer or unobserved switching transients on these or other lanes.

**TVS1 on the power board is untouched by all of this and stays mandatory.**
There the 12 V enters a switching converter with no series resistance, so
nothing else can absorb an event.


---

## 8. IM-8 — VSS sub-connector present but **not wired**

Visual inspection: the 3-pin sub-connector housing exists at position 8 and is
**blanked with a red plug. No wires.**

**There is no vehicle-speed pulse available at the instrument connector on
this motorcycle.** The speed sensor exists, but it does not reach this pin.

Consequences:

- The **VSS pulse input is removed** from the pin budget in
  [`../PINS.md`](../PINS.md), where it was reserved as a seventh input beyond
  the six dividers.
- Speed must come from **J1850**, or failing that from the **GPS module**
  already documented in [`../reference/gps-module.md`](../reference/gps-module.md).

**This is not blocking, and the answer was already in the repository.**
[`../PINS.md`](../PINS.md) records speed as **already decoded from the J1850
bus** — `speed_raw`, divisor 188, locked at Ride 2. GPS is not required for
speed and `gps-module.md` stays optional.

PINS.md also carries an open contradiction about pin 8: an older reference
lists it as "→ GPIO input (pulse counter)", against bus speed already working.
**Today's inspection closes it in the strongest possible way** — the promise is
not merely stale, it is physically impossible on this motorcycle. The pin has
no wires. The contradiction block can be deleted rather than resolved.

**GPIO 22 double-claim: also closed.** PINS.md and `j1850_signal_board.md` now
agree — GPIO 22 is the fuel-sender ADC on comb hole (15,24), lane confirmed
2026-08-05. There is no competing claim left. This item can come off the open
list where it has been sitting.

---

## 9. Clean shutdown — and a correction about lane G6

**Correction.** The first draft of this document proposed retiring lane G6 from
"ignition" as tautological and repurposing it. **That decision was already
taken on 2026-08-05**, before this session, and for a better reason than the
one offered here. Per `j1850_signal_board.md`, comb hole (15,24) is already
**fuel (IM-11, GPIO 22, ADC1)**; the ignition lane was freed because key
position ACC versus ON is already distinguishable from **J1850 bus activity**
— measured bus mean **0.0013 V in ACC against 0.4472 V in ON**, three orders of
magnitude apart. There is no G6 to repurpose. It is spoken for.

**The underlying need is still real.** The board writes a ride log to microSD
and the supply disappears instantly at key-off, which is the classic way to
corrupt a filesystem. The earlier assertion that it needs no lane or wire was
not established; the shutdown trigger is open:

- **Detection: bus silence — proposed, now rejected as a key-off identifier.**
  The original ~100 ms no-frame → flush/close/unmount proposal confuses an
  observation with its cause. Key-off stops external traffic, but the converse
  does not follow. The earlier ACC/ON mean readings do not establish a timeout.
- **Hold-up: C_HOLD.** A bulk capacitor on the 12 V side after D2 keeps the
  board alive long enough to act. Specified in
  [`../../../docs/schematics/bike-power-chain.bom.md`](../../../docs/schematics/bike-power-chain.bom.md).

**Independently recounted 2026-09-13:** scan every `../captures/*.log` for lines
containing both `j1850:` and `CRC OK`. Parse leading decimal seconds in ride
logs, integer milliseconds in parentheses in ESP logs; use exact decimal/integer
arithmetic. Within each file retain strictly increasing timestamps (skip equal
or backward ones without moving the previous retained timestamp); count adjacent
retained differences **strictly >100 ms**. No timestamps were missing or skipped.

| Capture | CRC-valid lines | Increasing pairs | Gaps >100 ms | Maximum gap |
|---|---:|---:|---:|---:|
| 2026-07-08-ride-1.log | 16471 | 16470 | 172 | 1.330 s |
| 2026-07-09-ride-2a.log | 63480 | 63479 | 837 | 2.011 s |
| 2026-07-09-ride-2b.log | 12146 | 12145 | 321 | 1.574 s |
| All 31 capture logs (including bench/key-cycle logs) | 106295 | 106266 | 3036 | 82.265 s |

The all-file maximum is in `2026-07-04-inverted.log`, not a ride. **The three
ride counts reproduce the audit.** These are gaps between received valid frames,
not proof of electrical bus silence. ACC, natural traffic gaps, bad-CRC bursts,
capture loss, an RX fault or stalled decoder produce the same symptom; own TX
echo can mask loss of external traffic. The proposed timeout would repeatedly
close a live ride log. `VERIFY:` distinguish external frames and validate the
timeout if retained as a defensive policy, not as a key-off detector.
**Open requirement:** reliably initiate and finish flush/close/unmount before
usable energy expires, and remount/recover if power remains. No replacement
detector is selected. U_SUP's EN control does not supply that missing mechanism.

Sizing, preliminary:

```
C = 2 * P * t / (V_start^2 - V_min^2)

worked example, ASSUMPTIONS NOT MEASURED:
  V_start 14.1 V, V_min 6 V, P 1 W with the backlight killed on the first
  sample after detection, t 0.1 s   ->   C ~= 1.2 mF  (1500 uF / 35 V)

MEASURE: board current draw, backlight on and off.
VERIFY:  mini560 minimum usable input for a 5 V output. The module is rated
         from 4.5 V, but a buck cannot boost, so the practical floor is
         Vout + dropout, ~5.5-6 V. 4.5 V is NOT the number for this formula.
```

`t` drives the capacitance, so keep the ride-log flush interval short.

> **AUDIT:** the example computes **1.228 mF**, but its 100 ms is already used
> by detection. At ideal 1 W, 1500 µF from 14.1 V to 6 V lasts **122 ms**;
> at assumed 11.95 V it lasts **80 ms**. `MEASURE:` pre-detection load with
> backlight still on, shutdown load/time, D2 drop and buck efficiency. Size for
> their combined energy. ~~`VERIFY:` the capacitor's 25 V rating against the
> proposed TVS's 25.2 V clamp.~~ **Closed 2026-09-13: require 35 V**, because
> 25 V is below the clamp. 1500 µF stays **PRELIMINARY** and undersized for the
> stated detection-plus-shutdown job; the BOM shows both energy calculations.

**The freed VSS input (§8) is not needed for this** and stays free.


---

## 10. Method rules added this session

Continuing the numbering from the 2026-08-17 document (rules 5–9).

**Rule 10 — a stale screen is indistinguishable from a dead channel.** In
Normal or Single trigger mode, "nothing appeared" and "the probe is not
connected" render identically. Before recording a negative result, lower the
threshold to a level the signal is known to cross and confirm the display
updates. This rule caught nothing today only because it was applied.

**Rule 11 — recording functions average over their own window.** A min / max /
mean readout says nothing useful unless you know when its window opened. A
"mean" that spans a state change is a weighted average of two states, not a
measurement of either. Record the window start, or clear the recording at the
moment the state of interest begins.

**Rule 12 — coarse ranges, quantified.** Rule 1.12 said not to trust DC on
coarse ranges. This session measured the error on this instrument: at
**5 V/div** it read the DC mean about **0.5 V low** and the peak-to-peak about
**0.4 V high** compared with a DMM plus a fine-range AC-coupled capture of the
same signal. All readings on that range quantise to 200 mV steps. Treat
absolute values there as +/- 0.2 V at best, and never derive a margin from
them.

**Qualification 2026-09-13:** this is not a calibrated ±0.2 V accuracy bound;
the same section's ~0.5 V discrepancy is larger. `VERIFY:` acquisition versus
display-statistic resolution and offset before claiming every result quantizes
to 200 mV. The rule not to derive margins from this coarse range stands.

---

## 11. Corrections and retractions

### 11.1 Made at the motorcycle, during the session

| Claim | Status | Why |
|---|---|---|
| IM-9 source impedance ~1.46 kOhm | **retracted** | one unrepeated test against six consistent observations; probable wrong pin (§5.2) |
| IM-9 oil switch chatters at ~50 % duty | **retracted** | artefact of a recording window spanning engine off and engine on (§5.2) |
| Suggestion to check oil pressure with a gauge | **withdrawn** | followed from the chatter claim; no evidence of any oil pressure problem on this motorcycle |
| IM-6 peaks reach ~15.9 V | **corrected to ~15.0 V at idle** | an offset correction was applied to a Vpp that the same coarse range had already inflated; two errors, one compensating |
| "Undersampling" explanation for the 2026-08-17 scope-vs-DMM gap | **retracted** | the fuel line drifts; the instruments agreed (§2) |
| "What lights up with the cluster unplugged?" | **badly worded question** | nothing can light on a disconnected cluster; owner's correction accepted |

### 11.2 Made afterwards, on re-reading the repository

The first version of this document was written from the session transcript
alone. Re-reading the repository working copies found five errors in it. They
are listed here rather than quietly fixed, because three of them are the same
failure: **asserting the state of the board from memory instead of from the
document that records it.**

| Claim in the first draft | Status | What the repository actually says |
|---|---|---|
| "P4 VIH is unknown, VERIFY from the datasheet" (§1, §4.1, §5.3) | **wrong, it is recorded** | `j1850_signal_board.md`: VIH = 0.75 x VDD = **2.475 V**. The RX divider is therefore ~200 mV *below* VIH, which is a stronger statement than the draft's hedge |
| "Ra 10k plus the 3V3 clamp absorbs a load dump" (§7.1) | **wrong, the clamps do not exist** | all six 3V3 clamps were **rejected by measurement and removed 2026-07-31** — at ~1 mA they sit at 2.2–2.6 V, below VIH |
| "Lane G6 is tautological, repurpose it" (§9) | **already done, better** | (15,24) became **fuel** on 2026-08-05; ignition was freed because bus activity already distinguishes ACC from ON |
| "Is speed decoded from J1850? blocking" (§8) | **already answered** | `PINS.md`: `speed_raw`, divisor 188, locked Ride 2 |
| Section 4 treated as routine lane characterisation | **understated** | it is the exact measurement `j1850_signal_board.md` names as the decider between divider options A and B, and it decides them (§4.1) |

**Further correction 2026-09-13:** the earlier claim that the TVS conclusion
survived because the mean alone exceeds stand-off was wrong: the mean was at
IM-6, before D2. The part change remains prudent, not compelled by that mean.

> **AUDIT qualification:** that inference is not established. IM-6 is upstream
> of D2, while TVS1 is downstream; exceeding stand-off is not proof of damaging
> avalanche current. The ~15.0 V idle estimate is below 15.2 V breakdown minimum.
> `MEASURE:` TVS-terminal voltage/current and temperature under load.
> Keep the P6KE18A target subject to the module/surge checks in the power BOM.


---

## 12. Board and document changes owed

| # | Where | Change | Status |
|---|---|---|---|
| 1 | `j1850_signal_board.md` | **PROPOSE option B** for five discrete lanes, not fuel: Rb 2k7 -> 4.7k, D_p/D_n and 3V3 conductor; old clamps already removed | **owner's call to accept; as-built Rb 2k7 bare, no 3V3 conductor** |
| 2 | `j1850_signal_board.md` | fill the open `MEASURE:` block "are the ground-switched lanes actually driven?" with §4 | data in hand |
| 3 | `j1850_signal_board.md` | lane **G5 (oil)**: add Rpu **4.7 kOhm**, row-1 rail -> (1,22) | conditional on #1 |
| 4 | `j1850_signal_board.md` | fuel-lane blocker text is **stale** — it still asks for a sender resistance curve; 2026-08-17 proved the sender is **active** and has none | rewrite |
| 5 | `j1850_signal_board.md` | 12V-feed block still names **TVS1 P6KE16A** | follow #7 |
| 6 | `j1850_signal_board.md` / `j1850_rx.py` | RX divider R2 4.7k -> ~6.8k, to clear VIH (§1) | **proposal** — touches a board in service |
| 7 | `bike-power-chain.bom.md` | TVS1 **P6KE16A -> P6KE18A** | VERIFY mini560 Vin(max) |
| 8 | `bike-power-chain.bom.md` | add **C_HOLD** ~1500 uF / 35 V after D2 | preliminary capacity; 25 V corrected 2026-09-13 |
| 9 | `bike-power-chain.bom.md` | **the F1 deviation banner is STALE** — F1 was installed 2026-07-31 per `j1850_signal_board.md`; the BOM still leads with "F1 is NOT installed" | inconsistency between two repo docs |
| 10 | `PINS.md` | delete the **VSS pulse input** reservation and the pin-8 contradiction block (§8) | data in hand |
| 11 | `PINS.md` | **GPIO 22 double-claim: closed**, both docs agree | remove from open lists |
| 12 | `ROADMAP.md` | close near-term follow-up **#3** (stock-cluster removal / U1255) | §3 |
| 13 | `phase3-cluster.md` | fuel stage: record the **drift**, retire the hand-measurement track | §2 |
| 14 | firmware | **oil lane needs debounce** — mechanical switch | §5 |
| 15 | firmware | original **~100 ms of J1850 silence** proposal fails as key-off detection; shutdown/recovery requirement open | §9, corrected 2026-09-13 |
| 16 | firmware | fuel: filter first, ratio second; ~1 s moving average; continuous ADC >= ~1 kHz | 2026-08-17 |
| 17 | firmware | neutral is **active-LOW** — already recorded 2026-07-24, re-confirmed today | no change owed |

---

## 13. Open items after this session

**Closed by this session or by re-reading the repository — remove from open lists:**

- P4 **VIH** — recorded, 2.475 V. Never was open.
- **Speed from J1850** — decoded, `speed_raw`, divisor 188.
- **GPIO 22** double claim — both documents agree.
- **VSS pin 8** — physically not wired; the contradiction is moot.
- **Stock-cluster removal / U1255** — no lockout.
- Divider measurements — complete (§4.1); **B remains the proposed rework**,
  not a physically adopted divider. September 13 adopts supervision/bleeding requirements.

**Still answerable from a datasheet — no motorcycle required:**

- **mini560** complete-module ratings remain open; MP1584 IC absolute maximum
  and **P6KE16A / P6KE18A** table values are confirmed against datasheets (§6.1).
  Loaded 5 V dropout needs a bench check, not just the IC's 4.5 V minimum.

**Deliberate bike tests, not passive logging:**

- Stored-DTC read following cluster removal (§3).
- Hazard-on key-OFF → ON cold-start confirmation, five to ten cycles, **after
  the bench version first**: feed two lane inputs from a supply, then bring up
  5 V, ten repetitions. Stage 4 and ROADMAP now track it. With U_SUP and
  R_BLEED adopted this is a confirmation, not an architecture gate; it is not run.

**While riding with the board logging:**

- The fuel **litres-to-volts curve** over several tanks, with the settling
  transient captured automatically (§2).
- The bad-CRC rate under engine EMI, against the negative RX margin of §1 —
  comparing R2 4.7k against 6.8k requires a **deliberate A/B across two rides
  with a rework between**, not passive logging.

**Bench/design tasks:** board current with backlight on/off; shutdown timing;
post-D2 waveform; loaded dropout and U_SUP topology/hysteresis; six-lane 16 V
R_BLEED qualification; one bare-divider lane with P4 unpowered, reading 3V3.
Fuel powered source impedance remains unknown; choose/qualify a high-impedance
front end without using off-state resistance as a substitute. Supply-reference
ADC range, channel and route are still unspecified. These previously prose-only
tasks, plus the rail-joint repeat after heating, are promoted in Stage 4/ROADMAP.

**Bike observations that gate nothing:** ripple order, idle rpm, envelope period
by cursors and turn-edge rise time. Use saved captures if adequate; otherwise
they require the motorcycle, despite not being scheduled meter-session work.

**Long-standing, unchanged:**

- M-1249 citation; alternator phase count; tank capacity 18.9 L; 2C53T DCV
  input impedance, ADC bit depth, COM/BNC commonality; the source of the
  ~20 kHz carrier on IM-11; envelope period by cursors; idle rpm; and the
  six-versus-twelve rectifier-pulse disagreement in §6.2.

### Restored evidence reconciliation — 2026-09-13

The missing-source entries covered Session §2, Board fuel section, Phase 3
Stage 2, PINS fuel section and Survey §4. **Confirmed against restored August
17 §2.1:** 5.895 kΩ (~1/8), 5.9 kΩ (full), 0.6866/0.8540 V cluster off/on,
3.1000/14.200 and 1.0162/14.195 V pairs; both fitted ratios reproduce.
**Contradicted:** lead-reversal symmetry at both levels/every tank level;
reversal was tested only at ~1/8, explicitly not at full. Powered source
impedance was not measured; calling it known kilohms is still unsupported.

**Confirmed:** ~20 kHz carrier in August 6 §1 and August 17 §1; observed
500–600 m stock-gauge settling in August 17 §3; method rules 5–9 in its §4.
**Still unsupported as measurements:** ~4.25/18.9 L are inferred from an
unverified capacity and a 14.65 L fill, not independently measured contents;
~10 Hz RC, ~1 s averaging and ≥~1 kHz ADC are proposed design settings with
August 17 §1.5 rationale. `VERIFY:` capacity, filtering and sample settings.
The carrier's location inside the cluster, ultrasonic attribution/M-1249 and
the sender's actual supply remain `VERIFY:`. IM-12 normalization is an observed
correlation/design proposal, not verified sender-supply wiring. The restored
source supports drift as a possible retro-explanation, not proven instrument
agreement (§2); those historical retractions are retained, with this qualification.

## 14. Audit landing and owner decision — 2026-09-13

- Rechecked arithmetic, primary August records, all 31 logs and drawing sources.
  Lane products, corrected RX/oil figures and the fuel fit reproduce; E23–E28
  reproduce: calculated sink, shared errors, row sensitivities, parked currents,
  reverse-leakage direction and **0.69%** ratio spread. None is promoted to a measurement.
- Migrated failed silence detection and the **122/80 ms** hold-up budget to §9
  and the BOM. Corrected post-D2 TVS reasoning, **30 V IC limit / 4.8 V headroom**,
  and **35 V C_HOLD** rating; capacity stays preliminary. Counts reconcile:
  six session retractions/corrections plus five rereading corrections, eleven rows.
- Restored sources confirm fuel readings/carrier/settling/rules, but not full-tank
  lead reversal, powered source impedance or proven instrument agreement (§13).
  No scheduled meter sessions does not mean no motorcycle work; tasks are listed above.
- Owner adopts **U_SUP plus mandatory R_BLEED**, not alternatives: converter ramp
  control cannot stop lane back-feed. As-built remains bare Rb 2.7k without a 3V3
  conductor; option B remains proposed. EN is pull-down-only; threshold/topology
  open. Existing 200 Ω six-lane table is **12.8 V**, not proof at the adopted 16 V.
- Open: shutdown trigger/energy, module weakest-part ratings, supervision/dropout,
  16 V/temperature bleeder qualification and bare-divider back-feed bench check.
  Cold starts are now confirmation tests; the higher-input-buck suggestion is withdrawn.
