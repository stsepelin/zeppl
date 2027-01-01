# Phase 3: Cluster Replacement (hardware)

> **Status: ◻ pending, but unblocked.** Starts once Phase 2 (J1850) is fully
> validated with the stock cluster still attached. This is the phase that takes
> the stock cluster **out** and runs the DIY cluster standalone on the bike.
>
> **The phase's largest unknown is resolved (2026-09-12): the motorcycle starts
> and runs with the stock IM unplugged, and shows no codes afterwards.** There
> is no immobiliser or TSSM lockout tied to the instrument module, so IM
> simulation is sufficient and the stock cluster does not have to stay wired in
> parallel. Session:
> [`../../firmware/docs/rides/onbike-session-2026-09-12-findings.md`](../../firmware/docs/rides/onbike-session-2026-09-12-findings.md).
> Roadmap:
> [`../ROADMAP.md`](../ROADMAP.md). Hardware reference:
> [`../reference/HARDWARE.md`](../reference/HARDWARE.md).

> **2026-12-26: carrier PCB rev A is ordered** and replaces the perfboards, the
> divider lanes and the bare RX divider described below. Those sections stay as
> the measurement record behind it. Design:
> [`../../hardware/pcb/rev-a/README.md`](../../hardware/pcb/rev-a/README.md).

Everything up to here has kept the stock cluster wired in parallel (via the
proxy box) as a safety net. Phase 3 is the commitment step: read the signals
that are **not** on the J1850 bus, harden the electronics for the permanent
install, build the enclosure, and remove the proxy.

## Stage 1 — Discrete signal reading

Five 12-pin lines are used as 12V discretes. Six divider footprints were built;
G6 is now retired for a separate fuel front end. The discrete divider
design is 10kΩ / 2.7kΩ, **as-built bare — no clamp** — see
[`../reference/HARDWARE.md`](../reference/HARDWARE.md). **Polarity is a per-line
firmware flag, not a hardware difference.** The discipline (same as the J1850
inversion lesson): **measure BOTH states, never hard-code.**

> ⚠️ **The 3.3V zener clamps were built and then rejected by measurement
> (2026-07-31)** — at ~1 mA the knee sits below the P4's 2.475 V VIH, so a
> clamped lane never reads a valid HIGH. All six were removed.
>
> **The bare-vs-clamped choice is now DECIDED (2026-09-12): fit the 1N5819
> Schottky to 3V3 and re-value Rb to 4.7 kΩ.** It was gated on measuring the
> real HIGH level at the IM connector with ignition ON and the engine stopped.
> That measurement was taken, and against the measured divider ratio 0.2120 it
> puts **two of the four lanes below VIH**: high beam 11.190 V → 2.372 V and
> neutral 11.380 V → 2.413 V, against 2.475 V. The two that pass do so by under
> 70 mV. The battery was weak that day and a healthy one would lift all four
> over the line — which is exactly the point: a cluster that mis-reads neutral
> and high beam on a tired battery is not acceptable. Full arithmetic, and the
> second independent argument (the oil-lane pull-up needs ~300 Ω / 40 mA under
> the bare divider versus 4.7 kΩ / 2.5 mA with the clamp):
> [`../schematics/j1850_signal_board.md`](../schematics/j1850_signal_board.md).

| Pin | Signal | Polarity | Status |
|---|---|---|---|
| 3 / 4 | Left / Right turn | **active-high** (also on the bus via TSSM) | ✅ measured |
| 10 | Neutral | **active-low** (N = 0V), harness-driven, R_source ≈ 11 Ω | ✅ measured, re-confirmed 2026-09-12 |
| 2 | High beam | **active-high**, 11.190 V high / 0.0299 V low | ✅ measured 2026-09-12 |
| 9 | Oil pressure | **active-low** — switch to ground, closed at zero pressure | ✅ measured 2026-09-12 — **and it FLOATS when open: the pull-up was inside the stock cluster and this board must supply it** |
| 6 | Ignition sense | — | ✖ **lane retired** — tautological (see below); (15,24) is fuel |

**Measured HIGH levels sit below battery**, which is what decided the clamp
question: high beam loses **0.71–0.81 V** and neutral **0.52–0.62 V** between
IM-1 and the lane, while both turn-signal lines sit essentially at the rail.

Turn signals are on the bus too (`48 DA 40 39`); pick one source, don't decode
both. Oil pressure is **only** discrete (pin 9) — confirmed not on the bus
(that was the kill-switch bitfield). Capture plan:
[`../../firmware/docs/reference/signal-mapping-capture.md`](../../firmware/docs/reference/signal-mapping-capture.md).

## Stage 2 — Fuel level

The 2009 VRSC uses an **ultrasonic** fuel sender (P/N 75210-09, mandatory for
MY2009), not a float, and its **level is not broadcast on J1850** (confirmed by
the Ride-2 low-vs-full bracket).

`VERIFY:` ultrasonic attribution, P/N and M-1249 citation remain unconfirmed by
the restored primary record; its measurements establish active output, not the
sensing technology. No matched broadcast was found, not proof that none exists.

> **Corrected 2026-08-17 — the sender is an ACTIVE module, not an ohmic one.**
> This stage previously said "the sender presents an ohmic output" and planned a
> resistance-curve characterisation. Measured with the cluster unplugged,
> IM-11 ↔ IM-5 reads **5.895 kΩ at ~1/8 tank and 5.9 kΩ at full** — unchanged,
> with lead reversal tested only at ~1/8, not full (restored source, correction
> 2026-09-13 to the earlier symmetry claim). **The sender
> drives IM-11 itself**: cluster unplugged, key ON, full tank **0.6866 V**;
> cluster plugged **0.8540 V**. There is no resistance curve to measure, and
> every plan that depended on one is void.

~~`VERIFY:` the cited 2026-08-17/2026-08-06 primary session files were missing.~~
**Closed 2026-09-13:** restored and checked; readings, carrier and 500–600 m
settling are recorded there. Powered source impedance remains unmeasured.
`VERIFY:` ~4.25 L and ~18.9 L are estimated volumes; ~10 Hz, ~1 s and ≥~1 kHz
are proposed design settings, not measured requirements.

What is recorded instead, and its proposed implications:

- **Level → voltage, ratiometric to IM-12** (cluster on, engine running, side
  stand): reserve ~4.25 L → 3.1000 V / 14.200 V = **0.21831**; full ~18.9 L →
  1.0162 V / 14.195 V = **0.07159**. Linear fit
  `ratio ≈ 0.2609 − 0.01002 · V[L]`; extrapolated empty ≈ **3.70 V at 14.2 V**,
  i.e. **above the 3.327 V P4 rail** — the front end must survive it.
- **The line drifts for minutes after key-on**, starting high and decaying
  (3.522 → 2.293 V across one sitting, 2026-09-12). Any single reading taken
  shortly after key-on is not a level.
- **Front end:** high-impedance divider or unity-gain buffer — **VERIFY:** powered
  source impedance/loading budget; the ~5.9 kΩ off-state reading does not supply it —
  plus an RC corner at **~10 Hz** and a **mandatory 3V3 clamp**.
- **Firmware:** ~1 s moving average, continuous ADC at **≥ ~1 kHz**, and
  **filter first, ratio second**, because the P4 ADC samples channels
  sequentially.
- **The litres→volts curve will NOT be hand-measured.** It is built by this
  board over several tanks, which timestamps every sample and captures the
  settling transient for free. Deciding the topology was what the hand
  measurements were for, and the topology is decided.

**Fuel-computer fallback (already built):** integrate the ECM's J1850
fuel-consumption ticks (`A8 83 10`, `ml_per_tick = 0.309`, calibrated Ride 2)
from a full-tank reset. This gives economy + range today; the discrete tap adds
an absolute gauge + low-fuel telltale. Note the stock cluster's own gauge starts
at **mid-scale on power-up and slews to the true level over ~500–600 m of
riding**, so it is not a reference to calibrate against in the first half mile.


## Stage 3 — RX front-end hardening

The bench build reads the bare resistive divider straight into a GPIO — fine on
short leads, no noise margin. The permanent harness (longer runs, ignition/coil
noise, vibration) needs the RX squared up with a **comparator / Schmitt input**
(distinct on/off thresholds), **not** the P4 hardware glitch filter (it desyncs
the sniffer ISR's level read → 0 frames at any nonzero window). This is also the
fix for the engine-EMI RX bad-CRC margin seen in the Stage-4 captures — the TX
path is already clean.

**The margin is now a number, and it is negative (2026-09-12).** The bus
dominant measures **6.96 V engine off / 7.12 V engine running** at IM-7 — a
textbook VPW level, not 12 V. Through the RX divider's 10 kΩ/4.7 kΩ (ratio
0.320) that lands at **2.225–2.276 V at the GPIO, against VIH = 2.475 V**. The
receiver has been running ~200 mV *below* the datasheet threshold and working
anyway (312 consecutive clean sends, 2026-07-24), which means it is living on
the gap between a guaranteed minimum and this part's actual switching point.
That is a credible cause of the bad-CRC rate and an independent argument for
this stage. A cheaper interim: **re-value R2 from 4.7 kΩ to ~6.8 kΩ**, giving
ratio 0.404762 and 2.817–2.882 V; measured recessive 0–0.080 V becomes 0–0.032 V —
**proposed, not decided**, because it touches a board that is in service.

Software alternative under evaluation:
[`../../firmware/docs/reference/j1850-toggling-isr-candidate.md`](../../firmware/docs/reference/j1850-toggling-isr-candidate.md).

## Stage 4 — Enclosure + permanent install

- **3D-printed enclosure** — parametric OpenSCAD model in `hardware/enclosure/`
  (round case for the Ø115 bonded glass+PCB block, rear-bolt board fixation,
  gusseted bosses, ~50 mm cavity). Designed, rendered (F6-manifold) and
  **PRINTED — first iteration, 2026-09-12. It needs rework before it is
  usable**; the defect list is not yet recorded, so nothing in
  [`../../hardware/enclosure/README.md`](../../hardware/enclosure/README.md)
  is as-built yet. Current cut is a temp/test build (single bottom cable exit);
  a dedicated SD slot + per-connector cutouts come on the final enclosure.
  **Not a blocker for the first full bike test** — that test needs the board,
  the harness and the log, not a finished case.
- **Perfboard/PCB** — move the transceiver + five discrete dividers and separate fuel front end onto
  the fabricated board (partly done for TX); conformal-coat before install.
- **Power** — the protected 12V→5V chain
  ([`../../firmware/docs/reference/bike-power-injection.md`](../../firmware/docs/reference/bike-power-injection.md))
  feeding the header 5V. **Correction 2026-09-13:** 470µF on 5 V was an
  unsupported proposal; `VERIFY:` its value/purpose, still unspecified in the
  BOM. It is not C_HOLD (~1500 µF preliminary, **35 V**, post-D2).
  Full path (split point **S2**): IM pin 6 → **F1 2A inline in the harness** →
  signal board terminal (1,3) → **row-1 rail** (Q2's emitter taps off it; the
  rail *is* the split and carries the full power-board current) → transit (18,2)
  → power board → D2 → TVS1 → mini560 → D4 → P4 header 5V. The power board
  sources nothing back. The signal board sits upstream of D2 and is therefore
  **fused but not reverse-protected** — accepted trade-off.
- **Final install** — connect the P4 directly to the bike harness (bypass the
  proxy); keep the proxy box as a toolbox backup for reversion.
- **Supply supervision — adopted 2026-09-13, not fitted:** U_SUP senses post-D2
  and pulls mini560 EN low; R_BLEED independently holds the dark 3V3 rail down.
  Both required, not alternatives; [BOM](../schematics/bike-power-chain.bom.md)
  owns topology/threshold and module-rating checks. EN is pull-down-only, never
  12 V. `VERIFY:` loaded dropout, hysteresis and the 200 Ω candidate for six
  lanes at 16 V; the existing zero-sink table is at 12.8 V. As-built remains
  bare Rb 2.7k, no 3V3 conductor; B is a separate proposed rework.
- **Cold-start confirmation — bench FIRST:** implement supervision/bleeding,
  feed two lane inputs from a supply with 5 V off, then bring up 5 V; **ten
  repetitions**. `VERIFY:` clean starts from partial rail; this version has
  schematic consequences. Then **on-bike hazards at key OFF → ON, five to ten
  cycles**, using the real flashing waveform and key ramp. Neither run; with
  both mechanisms adopted, confirmation rather than an architecture gate.
- **Previously prose-only bench/design work:** `VERIFY:` one bare-divider lane
  powered with the P4 off, measure 3V3 (inferred back-feed, not measured yet);
  fuel high-impedance loading budget plus supply-reference ADC range/channel/route;
  post-D2 waveform, shutdown trigger and measured detection/flush/close/unmount
  energy. A 100 ms J1850 gap is not key-off (session §9). Recheck the rail-joint
  drop after the first heat cycle per board checkout; record module footprint/
  D4 orientation and printed-case defects before permanent assembly.
- **Motorcycle work remains, not scheduled meter sessions:** deliberate stored-DTC
  read and cold starts; fuel curve over tanks and engine-EMI CRC logging. R2
  4.7k versus 6.8k is a deliberate A/B on two rides with rework between. Ripple
  order, idle rpm, envelope cursors and turn-edge rise time gate nothing.

### Historical pin-6 conflict — retired; fuel reservation settled

IM pin 6 (Grey, switched +12V) is both the **board's power feed** (split point
S2) and, per `../schematics/discrete_divider.py` and `../reference/HARDWARE.md`,
the sixth **divider input** (lane G6, "ignition"). Those cannot both be useful:
the board is unpowered whenever pin 6 is low, so **G6 can only ever read "on"** —
a tautology, not a signal. `../schematics/im_connector_face.py` already rings
pin 6 as *power* and shows only five green divider pins; it is the one file that
was S2-correct from the start.

**September 12 correction:** the double-duty description above is historical.
G6 is retired and (15,24) is reserved for fuel on GPIO 22; it is not wired to
IM-6. The August 5 survey supplies an independent ACC/ON bus-activity argument.

**Earlier direction: O1 — repurpose the lane.** G6 is left with **no GPIO** in
`firmware/sdkconfig.onbike-discretes`; the other five lanes are bound. That much
was decided then. Its fuel assignment is now decided; the front end is not.

**Target: the fuel-level sender (IM pin 11, Y/W)** — the one signal with a real
consumer and no path on the v4 board at all.

**Why pin 12 "Accessories" lost.** It is a **12V accessory power feed, not a
signal**. Routing a power feed into a logic divider would repeat the exact
mistake that made G6 useless in the first place: a lane whose state is a function
of the board being powered, not of anything the rider does. Rejected on the same
grounds it was proposed on.

**What repurposing costs — it forces the pin, it does not free it.** Fuel is
analog, and `../../firmware/docs/PINS.md` records that P4 **ADC1 channels sit on
GPIO 16-23 only** (which is why 22 is reserved). For the reserved fuel connection, comb hole
(15,24) must land on **GPIO 22** (J8 row B col 15) — *not* on the columns 1-4
block the other five lanes use. The earlier "31" candidate is dropped.

**The blocking measurement is VOID, not outstanding (2026-08-17):**

    ~~MEASURE: fuel sender resistance curve, empty -> full (ohms)~~

There is no curve. The sender is an **active module** that drives IM-11 itself —
its unpowered resistance is ~5.9 kΩ at the two tested levels; reversed leads
were checked only at ~1/8, not full. The premise that it was "ultrasonic with an ohmic output emulating a
resistive sender" is withdrawn. See Stage 2 above for what replaces it.

**Divider values are still not proposed, and still should not be — but for the
opposite reason.** It is not that the range is unknown; it is that a divider of
this kind is unqualified. **Correction 2026-09-13:** powered source impedance
is unknown, not established as kilohms by an off-state ohmmeter reading.
`VERIFY:` loading/error budget; do not connect the standard 10 kΩ/2.7 kΩ lane.
The fuel lane needs its **own high-impedance front end**, not lane G5's
geometry.

**This is now a closed decision on the lane and an open one on the front end.**
There are five discrete inputs plus fuel on a different front end;
`discrete_divider.py` illustrates only the five discretes.

## Open questions / prerequisites

- ~~The **stock-cluster-removal** checks (U1255 / TSSM lockout with the stock IM
  disconnected)~~ — **CLOSED 2026-09-12.** The motorcycle started immediately
  with the stock IM unplugged, ran that way for the whole session, and showed no
  codes after reassembly. **IM simulation is sufficient; fallback option C
  (keeping the stock IM wired in parallel) is not needed.**

      VERIFY: "no codes shown" proves no active lockout. It does not prove no
              code was STORED. Stored codes need a scanner - this board's own
              DTC probe can read them once fitted.

- ~~Discrete polarity for high beam / oil / ignition~~ — **CLOSED 2026-09-12**,
  see the Stage-1 table. High beam active-high, oil active-low and floating
  without the stock cluster, ignition lane retired.
- **Still open — the oil lane needs a pull-up this board does not yet have.**
  Proposed 4.7 kΩ from the signal board's row-1 +12 V rail to the G5 input
  (1,22), conditional on the Schottky-clamp option. Firmware must debounce it:
  it is a mechanical switch.
- **Still open — the fuel front end**, per Stage 2.
