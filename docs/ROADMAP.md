# Zeppl — Roadmap

The single stage-by-stage map of the build: four phases, each with a status and
links to its detail docs. The narrative status snapshot is in
[`PROJECT-BRIEF.md`](PROJECT-BRIEF.md); the evergreen hardware/bus reference is
in [`reference/`](reference/).

**Legend:** ✅ done · ⏳ active · ◻ pending · ✖ dropped

## Phases at a glance

| Phase | Scope | Status |
|---|---|---|
| **1 — Firmware & Gauge UI** | display, widgets, touch, settings, Android BLE relay, sim, test gate | ✅ complete |
| **2 — J1850 Bus + IM Simulation** | RX/decode/TX/DTC transceiver + companion telemetry / calibration | ⏳ active |
| **3 — Cluster Replacement (hardware)** | discrete signals, RX hardening, enclosure, permanent install | ◻ pending |
| **4 — Polish & Daily Ride** | OTA, moving map + GPS, auto-brightness, themes, iOS BLE | ◻ ongoing |

> **History note:** earlier drafts used a messier numbering (a "Phase 2.5", a
> dropped "Phase 5"). It's now a clean 1-4. The **speed-camera / GPS-for-speed**
> work was **dropped** (Jul 2026) — speed comes from the J1850 bus; a
> map-position-only NEO-6M was later revived as an opt-in map source (Phase 4).

## Phase 1 — Firmware & Gauge UI ✅

The whole off-bike firmware foundation, built while the J1850 hardware shipped.

- **Gauge UI** (BMW-EfficientDynamics styling): tach (270° arc + redline +
  shift-light), speed, gear, fuel, temp, turn signals, 7 warning lamps, clock +
  odo + dual trips. Driven by `vehicle_data_t` off a synthetic driving cycle;
  30 fps with skip-if-unchanged caches; sim/UI core-pinned. Real renders:
  [`screens/`](screens/README.md). Detail:
  [`../firmware/docs/plans/phase1-display-plan.md`](../firmware/docs/plans/phase1-display-plan.md).
- **Touch + screens** (GT911 → LVGL indev + screen manager), **settings**
  (kph/mph, temp unit, brightness, trip reset) persisted to NVS, units threaded
  through every widget.
- **Android companion** (`companion/`): notifications + media over BLE GATT
  (TLV), LE Secure Connections bonding, directed advertising, auto-reconnect.
  (**iOS** ANCS/AMS deferred → Phase 4.)
- **Simulator** (desktop SDL2 + LVGL) + a **CI-enforced 100% line/branch
  host-test gate** over all pure-logic + widget code.
- Detail + loose ends: [`phases/phase1-offbike.md`](phases/phase1-offbike.md).

![Ride gauge screen](screens/gauge.png)

## Phase 2 — J1850 Bus + IM Simulation ⏳

The first phase that touches the bike. Full detail:
[`phases/phase2-j1850.md`](phases/phase2-j1850.md). Bus reference:
[`reference/J1850-BUS.md`](reference/J1850-BUS.md).

| Stage | Scope | Status |
|---|---|---|
| 1 | Bench transceiver (RX + TX halves) | ✅ built; full PCB fabricated |
| 2 | Passive sniff (bike + proxy, stock cluster in) | ✅ live sniff (2026-07-04) |
| 3 | Decode → `vehicle_data` producer | ✅ RPM/temp/speed/turns/CEL/immobiliser |
| 3.5 | On-board ride log (laptop-free) | ✅ SD/FATFS sink |
| 4 | TX + IM replay | ✅ **on-bike validated (2026-07-24)** |
| 5 | Companion: telemetry, GPS cal, DTC | ⏳ telemetry/GPS/config/fuel done; DTC read done, clear+view open |

- **Fitted board: [`j1850_signal_board`](../docs/schematics/j1850_signal_board.md)
  (v4).** Transceiver **plus** the six 12V dividers on one 18×24 perfboard. It is
  the board on the bike and the one that carries every logged on-bike result —
  "fabricated PCB" in the logs means this board. **Its remaining gate is a ride**
  ([`../firmware/docs/rides/ride-3-plan.md`](../firmware/docs/rides/ride-3-plan.md));
  engine-off, engine-on and cold-start crank are all validated. The transceiver
  half is in service; the divider lanes are populated but unconnected at both ends
  and five GPIOs are assigned but not wiggle-confirmed. **F1 was installed
  2026-07-31** — see the installation
  note in
  [`../firmware/docs/reference/bike-power-injection.md`](../firmware/docs/reference/bike-power-injection.md).
- **Stage 4 — on-bike validated (2026-07-24).** The fabricated PCB does full
  bidirectional J1850 on the live bike: **312 consecutive clean TX sends, 0
  watchdog faults** across engine-off/on + two cold-start cranks; stock cluster
  attached, no DTCs. Record:
  [`../firmware/docs/rides/stage4-tx-bench-log.md`](../firmware/docs/rides/stage4-tx-bench-log.md).
- **Stage 5 — DTC read built + validated.** `dtc.c` codec (HD J1850 read/clear
  + response decode + J2012 format, ported from HarleyDroid) +
  `CONFIG_VROD_J1850_DTC_PROBE` read all three modules clean on the bike.
  Protocol: [`../firmware/docs/reference/dtc-read-probe.md`](../firmware/docs/reference/dtc-read-probe.md).
- **Speed divisor locked at 188** (Ride 2, 2026-07-09) by gear-ratio physics +
  a roadside-radar point — **not** GPS; the GPS calibration wizard is built but
  its on-bike sampling was fixed only after that ride, so a GPS calibration is
  still unexercised (a cross-check on the locked 188, not a blocker). See
  [`../firmware/docs/rides/ride-2-findings.md`](../firmware/docs/rides/ride-2-findings.md).

## Phase 3 — Cluster Replacement (hardware) ◻

Take the stock cluster out and run standalone. Full detail:
[`phases/phase3-cluster.md`](phases/phase3-cluster.md).

- **Carrier PCB rev A — ordered 2026-12-26** (JLCPCB, five assembled): isolated
  inputs, 12 V to 5 V supply, J1850 with a comparator receiver, fuel and battery
  inputs, on one board that plugs into the display. **Nothing built or tested.**
  Replaces both perfboards and closes the divider A/B question.
  [`../hardware/pcb/rev-a/`](../hardware/pcb/rev-a/README.md)
- **Read all 12-pin discrete signals** (turns, beam, oil, neutral, fuel). The
  five discretes share a divider design; fuel needs its own front end.
  **Polarity is a per-line firmware flag** —
  measure both states, never hard-code. Confirmed: neutral = **active-low**,
  turns and high beam = **active-high**, oil = **active-low** (2026-09-12);
  ignition lane retired for the reserved fuel front end.
- **Fuel:** the 2009 VRSC uses an **ultrasonic** sender (not on the bus) —
  needs a discrete tap + our own calibration; fallback is integrating the ECM's
  J1850 fuel-consumption ticks (`A8 83 10`).
- **RX front end — add hysteresis** (comparator / Schmitt) for the permanent
  harness to cut the engine-EMI bad-CRC margin (the TX path is already clean).
  See [`../firmware/docs/reference/j1850-toggling-isr-candidate.md`](../firmware/docs/reference/j1850-toggling-isr-candidate.md).
- **Enclosure:** parametric OpenSCAD case (`hardware/enclosure/`) — designed,
  rendered and **printed once (2026-09-12); the first iteration needs rework**
  and its defect list is not yet written down. Conformal-coat, permanent install, keep the proxy
  box as a toolbox backup.

## Phase 4 — Polish & Daily Ride ◻

Full detail: [`phases/phase4-polish.md`](phases/phase4-polish.md).

- **Moving vector map + onboard GPS** (largely built, Jul 2026): compact map
  view, SD-streamed vector tiles, heading-up rotation, dual-source position
  (onboard NEO-6M preferred, phone GPS fallback), ~30 fps. On-device done;
  on-bike verify is **Ride 3** ([`../firmware/docs/rides/ride-3-plan.md`](../firmware/docs/rides/ride-3-plan.md)).
  Tiles come from the phone by default (`CONFIG_VROD_MAP_PHONE`, no card needed).
  Whole-continent coverage from an SD card instead: [`../firmware/docs/plans/map-worldwide-plan.md`](../firmware/docs/plans/map-worldwide-plan.md).
  Render: [`screens/map.png`](screens/map.png).
- **Navigation** (Jan 2027): the companion finds a place and a route, and the cluster
  shows the route, the next turn and the arrival time. Bench-tested with a demo ride;
  on-bike check waits for summer 2027.
- **OTA firmware update** over BLE/Wi-Fi with an on-screen progress splash
  (needs an `ota_0`/`ota_1`/`otadata` partition split).
- **iOS phone integration** (ANCS/AMS via the C6, cluster as GATT client) —
  deferred from Phase 1.
- Auto-brightness (BH1750), colour themes, handlebar media button, Wi-Fi config
  portal, voice commands via the onboard mics.

## Architecture — engine / connectivity / display split

Cross-cutting refactor ([ADR 0001](adr/0001-engine-display-split.md), **Accepted**):
`firmware/main/` is organised into role packages — **engine** (bike signals →
canonical state), **connectivity** (radios + phone bridge), **display** (the head
unit) — over a shared **contract** (a command seam + the versioned protocol in
[`reference/CONTRACT.md`](reference/CONTRACT.md) + [`zeppl.dbc`](reference/zeppl.dbc)).

- **A + B — ✅ done** (Jul 2026): contract spec + DBC, the command seam
  (connectivity no longer reaches into the engine), the package split.
  Behaviour- and hardware-neutral.
- **C — CAN/DBC interop output** ◻: the engine emits a CAN broadcast described by
  the versioned DBC so a motorsport dash/logger can read it. Bench-validatable
  with a ~€2 CAN transceiver + a USB-CAN dongle — **no bike, no second board**.
- **D — physical board split** ◻: separate engine + head-unit boards over CAN,
  only once a real second display exists.

## Winter 2026-27: rev A

The bike is laid up until summer 2027, so everything here is bench work.

1. ⏳ Confirm JLCPCB's production file and parts placement
   ([checklist](../hardware/pcb/rev-a/ordered-2026-12-26/README.md)).
2. ◻ Firmware for rev A: new pins, claimed-pin guard, lanes into `vehicle_data`,
   fuel and battery ADC, transmit only while KEY_ON reads 1.
3. ◻ Harness parts (owner orders) and the adapter cable.
4. ◻ Bench bring-up ([steps](../hardware/pcb/rev-a/BRINGUP.md)).
5. ◻ Enclosure rework around the new board: 116.1 mm bore, M4 bolts, new depth.
6. ◻ Summer 2027: on the bike beside the stock cluster first, then alone. Rev B after.

Items 4, 6, 7, 8 and 9 below concern the perfboards that rev A replaces; they
stay as the record, not as work to do. Fuel calibration and the shutdown tests
carry over to rev A.

## Near-term open follow-ups
1. **DTC — real non-zero code test** (unplug the IM → `U1255`). The *procedure*
   is now proven safe: the bike starts and runs with the IM unplugged
   (2026-09-12). What is still unread is whether a code was **stored** — the
   stock cluster shows none after reassembly, but stored codes need a scanner.
   This board's DTC probe is that scanner.
2. **DTC — clear-codes action** (service `14`, host-tested, not yet wired) + the
   **phone Diagnostics view**.
3. ~~**Stock-cluster removal** — U1255 / TSSM lockout checks with the stock IM
   out.~~ — **✅ CLOSED 2026-09-12. No lockout.** The motorcycle started
   immediately with the stock IM unplugged and ran that way for a full session.
   **IM simulation is sufficient; the stock cluster does not have to stay wired
   in parallel.** This was Phase 3's largest unknown, because a bad answer would
   have changed the install strategy rather than a component value. Session:
   [`../firmware/docs/rides/onbike-session-2026-09-12-findings.md`](../firmware/docs/rides/onbike-session-2026-09-12-findings.md).
4. **Phase-3 RX front end** — Schmitt/comparator for the engine-EMI bad-CRC rate.
   **Now has a measured number behind it:** the bus dominant is 6.96–7.12 V, so
   through the 10 kΩ/4.7 kΩ RX divider the GPIO sees **2.225–2.276 V against
   VIH = 2.475 V** — a *negative* margin the receiver has been working through
   all along. Interim option: re-value R2 to ~6.8 kΩ.
5. **Ride 3 — map on-bike verification**.
6. **Divider option B** — accept the Schottky-clamp + Rb 4.7 kΩ change for the
   five discrete lanes, supported by measurement 2026-09-12, plus the oil-lane
   pull-up it enables. Owner's call; nothing changed on the board yet.
7. **Supply supervision — adopted 2026-09-13:** U_SUP **and** mandatory R_BLEED;
   not alternatives. [Power BOM](schematics/bike-power-chain.bom.md) owns the
   post-D2 monitor / pull-down-only mini560 EN requirement. `VERIFY:` topology,
   dropout/hysteresis, module weakest-part ratings and six-lane **16 V** bleeder
   qualification (existing 200 Ω table is **12.8 V**). No fitted rework asserted.
8. **Cold-start confirmation — bench first:** with supervision and bleeder
   implemented, power two lane inputs with 5 V off, then bring up 5 V, **ten
   repetitions**. Then on-bike, hazards at key OFF → ON, **five to ten cycles**.
   `VERIFY:` clean partial-rail startup. Not yet exercised; now a confirmation,
   not an architecture gate. Stage 4 records why the bench version comes first.
9. **Open bench/design tasks formerly only prose:** bare-divider unpowered-P4
   3V3 injection check; fuel loading budget and supply-reference ADC route/range;
   post-D2 waveform; reliable shutdown trigger and detection/flush/close/unmount
   energy (100 ms J1850 silence fails; C_HOLD capacity preliminary, **35 V**);
   rail-joint drop after heat cycle, module/D4 placement and case defects.
   `VERIFY:` each before calling the corresponding implementation qualified.
10. **Bike work remains despite no planned meter sessions:** #1 stored DTC and
    #8 cold starts are deliberate tests. Log fuel calibration over tanks and
    CRC behaviour under engine EMI; compare R2 4.7k/6.8k deliberately across
    two rides with rework between. Ripple order, idle rpm, envelope cursors and
    turn-edge rise time are non-gating observations, not completed measurements.

## Detail-doc index
- **Phases:** [`../firmware/docs/plans/phase1-display-plan.md`](../firmware/docs/plans/phase1-display-plan.md) ·
  [`phases/phase1-offbike.md`](phases/phase1-offbike.md) ·
  [`phases/phase2-j1850.md`](phases/phase2-j1850.md) ·
  [`phases/phase3-cluster.md`](phases/phase3-cluster.md) ·
  [`phases/phase4-polish.md`](phases/phase4-polish.md)
- **Reference:** [`reference/HARDWARE.md`](reference/HARDWARE.md) ·
  [`reference/J1850-BUS.md`](reference/J1850-BUS.md) ·
  [`reference/CONTRACT.md`](reference/CONTRACT.md) (engine↔display protocol v1 +
  [`zeppl.dbc`](reference/zeppl.dbc)) · [`schematics/`](schematics/) ·
  [`screens/`](screens/README.md)
- **Firmware engineering:** [`../firmware/docs/ARCHITECTURE.md`](../firmware/docs/ARCHITECTURE.md) ·
  [`../firmware/docs/DISPLAY-PERF-AND-MEMORY.md`](../firmware/docs/DISPLAY-PERF-AND-MEMORY.md) ·
  [`../firmware/docs/PINS.md`](../firmware/docs/PINS.md) ·
  [`../firmware/docs/ble-bringup-bisect.md`](../firmware/docs/ble-bringup-bisect.md) ·
  [`../firmware/docs/`](../firmware/docs/) (index)
- **Rides / bring-up:** [`../firmware/docs/rides/`](../firmware/docs/rides/) —
  ride findings, calibration + session plans, the Stage-4 TX bench log.
- **Architecture decisions:** [`adr/`](adr/README.md) — the
  [engine / connectivity / display split](adr/0001-engine-display-split.md)
  (ADR 0001, Accepted; Phases A+B done, C+D pending). See the Architecture
  section above.
