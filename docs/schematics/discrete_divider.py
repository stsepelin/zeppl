# 12V discrete-signal divider (x5: turn L/R, high beam, neutral, oil) — Phase 3.
#
# THIS IS OPTION B, PROPOSED 2026-09-12; owner acceptance pending.
# Ra 10k / Rb 4.7k with a Schottky (D_p, 1N5819)
# clamping the node to 3V3. The board as it stands today is still Ra 10k /
# Rb 2.7k and bare - the resistor swap and the new 3V3 rail have NOT been
# built yet. Every 0.3197 figure below is CALCULATED; 0.2120 is what the
# hardware measures now.
#
# THE GATING MEASUREMENT HAS BEEN TAKEN (2026-09-12, stock cluster unplugged,
# ignition ON, engine stopped, battery weak at 11.90-12.00V on IM-1):
#
#     lane          IM pin   measured HIGH   x 0.2120   vs VIH 2.475V
#     high beam        2        11.190 V       2.372 V   FAIL  -103 mV
#     turn L           3        11.995 V       2.543 V   pass   +68 mV
#     turn R           4        11.901 V       2.523 V   pass   +48 mV
#     neutral         10        11.380 V       2.413 V   FAIL   -62 mV
#
# TWO OF FOUR FAIL on the bare divider, and the two that pass do so by under
# 70 mV. The lanes sit BELOW battery: high beam loses 0.71-0.81 V and neutral
# 0.52-0.62 V upstream. Honest caveat: the battery was weak that day and a
# healthy one lifts all four over the line - which is the point, not an
# excuse. A bare divider works on a good battery and mis-reads neutral and
# high beam on a tired one, and neutral/oil/hazards all have to be right with
# the engine stopped.
#
# Option B's 0.3197 holds HIGH down to ~7.7V of input. The clamp is what makes
# that ratio survivable at 16V (measured 3.494V against a 3.600V abs max).
# The full ratio-window argument is in discrete_divider_options.py.
#
# SECOND, INDEPENDENT ARGUMENT FOR B - the oil lane. IM pin 9 is a bare switch
# to ground and its pull-up lived inside the stock cluster (measured
# 2026-09-12: with the cluster out and the engine running the line floats;
# with a 9.822k pull-up fitted it reaches the full charging rail). This board
# must supply that pull-up. Under the BARE divider it would need ~300 ohm and
# ~40 mA through the oil pressure switch to clear VIH. Under option B it is
# 4.7k and 2.5 mA. Drawn below as Rpu, OIL LANE ONLY.
#
# The "optional 3.3V zener" (Dz) that used to be drawn here is GONE and is NOT
# what is being added back. It was REJECTED BY MEASUREMENT on 2026-07-31: the
# part is in spec, the circuit is not. That divider feeds only ~1 mA, and at
# 1 mA a 3V3 zener's knee sits at 2.2-2.6V, i.e. BELOW the 2.475V VIH, so a
# clamped lane could never read a valid logic HIGH. Confirmed by desoldering
# one: the same lane then tracked 0.2120 flat from 9V to 16V. Dz stays a
# RESERVED designator - never reused - so the old prose and the six legacy
# holes stay readable. Full record: j1850_signal_board.md.
#
# CLOSED - pin 6 no longer does double duty. Lane G6 ("ignition") is retired:
# key position ACC vs ON is already readable from J1850 bus activity (bus mean
# 0.0013V in ACC vs 0.4472V in ON, measured 2026-08-05), so no wire is needed
# whichever pin feeds the board. Comb hole (15,24) went to the FUEL sender
# (IM pin 11) instead - and fuel does NOT use this divider: the sender is an
# active module with a source impedance in the kilohms, which a 12.7k lane
# would load and silently shift. Fuel needs its own high-impedance front end.
# So this drawing now covers FIVE discrete lanes: IM pins 2/3/4/9/10.
#
# Regenerate: see README.md in this directory.
import schemdraw
import schemdraw.elements as elm

with schemdraw.Drawing(file="discrete_divider.svg", show=False) as d:
    d.config(unit=2.5, fontsize=11)

    src = d.add(elm.Dot(open=True).label("12V discrete signal\n(harness pins 2/3/4/9/10)", loc="left"))
    # ---- OIL LANE (G5) ONLY: the harness does not pull this wire up --------
    # IM pin 9 is a bare switch to ground; the pull-up was inside the stock
    # cluster. Rpu comes off the signal board's own row-1 +12V rail. Drawn
    # here because it is electrically part of the lane; its hole placement on
    # the board is NOT assigned - see j1850_signal_board.py.
    d.add(elm.Line().up().at(src.center).length(0.8))
    rpu = d.add(elm.Resistor().up().length(2.0))
    d.add(elm.Dot(open=True).label("+12V  (row-1 rail)", loc="top"))
    # placed by hand: loc="left" lands on the source-dot label
    d.add(elm.Label().at((rpu.center[0] - 1.7, rpu.center[1])).label("Rpu 4.7k\nOIL LANE (G5) ONLY"))

    d.add(elm.Line().right().at(src.center).length(1))
    d.add(elm.Resistor().right().label("Ra\n10k"))
    node = d.add(elm.Dot())
    d.add(elm.Resistor().down().at(node.center).label("Rb\n4.7k", loc="bottom"))
    d.add(elm.Ground())

    d.add(elm.Line().up().at(node.center).length(1))
    tap = d.add(elm.Dot())
    sch = d.add(elm.Schottky().up().at(tap.center).length(1.8))
    d.add(elm.Dot(open=True).label("3V3", loc="top"))

    d.add(elm.Line().right().at(tap.center).length(2.6))
    d.add(elm.Dot(open=True).label("P4 GPIO input", loc="right"))

    # Placed by hand: loc="left" on the vertical Schottky lands the text on the
    # GPIO tap dot, where it collides with Ra's label.
    d.add(elm.Label().at((sch.center[0] - 1.0, sch.center[1])).label("D_p\n1N5819"))
    d.add(elm.Line().right().at(node.center).length(3.2))
    d.add(elm.Schottky().down().reverse().length(2.5)
          .label("D_n 1N5819\nanode to GND", loc="bottom", fontsize=9))
    d.add(elm.Ground())
    d.add(elm.Dot(open=True).at((10, 2.8)).label("3V3", loc="top"))
    d.add(elm.Resistor().down().length(2.5).label("R_bleed 200Ω\n1/4W candidate\none per board", loc="bottom", fontsize=9))
    d.add(elm.Ground())

    d.add(
        elm.Label()
        .at((3.2, -4.9))
        .label("OPTION B - PROPOSED 2026-09-12; owner acceptance pending. Five discretes; fuel uses a separate front end.\n"
               "Gating measurement, ignition ON / engine stopped: beam 11.190V, turn-L 11.995V, turn-R 11.901V, neutral 11.380V.\n"
               "Through the BUILT ratio 0.2120 that is 2.372 / 2.543 / 2.523 / 2.413 V - TWO OF FOUR BELOW the 2.475V VIH.\n"
               "Ratio 4.7/14.7 = 0.3197 is CALCULATED - NOT YET BUILT: the board still carries Rb 2.7k and MEASURES 0.2120 (2026-07-31).\n"
               "D_p cathode to 3V3; D_n anode to GND. VERIFY diode routing and powered/unpowered operation.\n"
               "MEASURED 2026-08-02: 3.494V at the node with 16.00V in - 106mV under the P4 3.600V absolute maximum.\n"
               "Clamp current at 16V = (16.0-3.6)/10k - 3.6/4.7k = 0.474mA. HIGH (2.475V VIH) holds down to ~7.7V of input.\n"
               "Rpu is PROPOSED on the OIL LANE ONLY: at assumed 11.95V rail, node 2.895V (+420mV), closed-switch current 2.543mA.\n"
               "MEASURE: re-measure the divider ratio on the board after Rb is changed to 4.7k.\n"
               "2026-09-13: U_SUP AND R_bleed mandatory, not fitted; EN control does not stop lane back-feed.\n"
               "VERIFY 200ohm for SIX lanes at 16V; existing zero-sink table is 12.8V. Cost 16.70mA/55.6mW at 3.327V/199.2ohm.\n"
               "VERIFY bare-divider back-feed with P4 off; cold-start bench first, then bike confirmation. See power BOM.",
               fontsize=9)
    )
