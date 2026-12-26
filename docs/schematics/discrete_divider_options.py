# Discrete-signal input conditioning — the two options on the table after the
# 3V3 clamps were rejected by measurement on 2026-07-31.
#
# This drawing exists to make one point that a parts list cannot: option B is
# NOT "option A plus a diode". The Schottky removes the upper constraint on the
# divider ratio, and the whole benefit of B comes from re-valuing Rb once that
# constraint is gone. Drawn one above the other so the Rb difference is visible.
#
# Measured, not assumed (2026-07-31, one lane with the clamp desoldered):
#   9V -> 1.91V, 12V -> 2.54V, 14V -> 2.97V, 16V -> 3.39V; ratio 0.2120 flat.
# ESP32-P4 datasheet tables 5-1 / 5-4: abs max -0.3..3.6V, VIH = 0.75*VDD =
#   2.475V, VIL = 0.25*VDD = 0.825V.
#
# Option B's diode DECIDED 2026-08-02 by bench measurement at 25C: 1N5819, not
# BAT85S. Vf at the 0.474 mA this circuit actually uses is 164.1 mV (1N5819) vs
# 251.4 mV (BAT85S); in-circuit at 16.00V that is 3.494V vs 3.579V against a
# 3.600V absolute maximum, i.e. 106 mV of margin vs 21 mV. The P4 rail is
# 3.327V, not 3.300V, and that 27 mV is what killed the BAT85S. Full record and
# the temperature envelope: j1850_signal_board.md.
#
# THE A/B PROPOSAL IS NOW SUPPORTED (2026-09-12) by the gating
# measurement this file asked for: the actual HIGH level on the discrete wires
# at the IM connector, stock cluster unplugged, ignition ON, engine stopped.
# Two of the four measurable lanes land BELOW VIH through the built ratio
# 0.2120. Option A is abandoned; option B is the direction.
# Regenerate: see README.md in this directory.
import schemdraw
import schemdraw.elements as elm

with schemdraw.Drawing(file="discrete_divider_options.svg", show=False) as d:
    d.config(unit=2.4, fontsize=11)

    # ---------------------------------------------------------------- OPTION A
    d.add(elm.Label().at((3.4, 1.9)).label(
        "OPTION A — bare divider, no clamp   (BUILT, but REJECTED 2026-09-12 by measurement)",
        fontsize=12))

    d.add(elm.Dot(open=True).at((0, 0)).label(
        "12V discrete\n(IM pins 2/3/4/9/10)", loc="left", fontsize=9))
    d.add(elm.Line().right().length(0.9))
    d.add(elm.Resistor().right().label("Ra\n10k"))
    a_node = d.add(elm.Dot())
    d.add(elm.Resistor().down().at(a_node.center).label("Rb\n2.7k", loc="bottom"))
    d.add(elm.Ground())

    d.add(elm.Line().right().at(a_node.center).length(3.2))
    d.add(elm.Dot(open=True).label("P4 GPIO", loc="right", fontsize=9))

    d.add(elm.Label().at((3.4, -4.9)).label(
        "ratio 0.2120 MEASURED  ->  9V:1.91   12V:2.54   14.4V:3.05   16V:3.39\n"
        "HIGH (VIH 2.475V) only above 11.67V of input; calculated margin at 12.0V is 69 mV.\n"
        "3.6V abs max not reached until 17.0V — the top end is not the problem.\n"
        "No clamp at all: a line transient reaches the pin through Ra alone.\n"
        "REJECTED 2026-09-12 — the bike does not supply 12.0V at these lanes with the key on:\n"
        "    beam 11.190V -> 2.372V  FAIL      neutral 11.380V -> 2.413V  FAIL\n"
        "    turn-L 11.995V -> 2.543V (+68mV)  turn-R 11.901V -> 2.523V (+48mV)\n"
        "The lanes sit below battery (IM-1 11.90-12.00V): beam loses 0.71-0.81V, neutral 0.52-0.62V.",
        fontsize=9))

    # ---------------------------------------------------------------- OPTION B
    yb = -13.0
    d.add(elm.Label().at((3.4, -8.0)).label(
        "OPTION B — Schottky clamps, Rb re-valued   (PROPOSED 2026-09-12; acceptance pending)",
        fontsize=12))

    d.add(elm.Dot(open=True).at((0, yb)).label(
        "12V discrete\n(IM pins 2/3/4/9/10)", loc="left", fontsize=9))
    d.add(elm.Line().right().length(0.9))
    d.add(elm.Resistor().right().label("Ra\n10k"))
    b_node = d.add(elm.Dot())
    d.add(elm.Resistor().down().at(b_node.center).label(
        "Rb\n4.7k\n(WAS 2.7k)", loc="bottom"))
    d.add(elm.Ground())

    # Clamp: node -> Schottky -> 3V3 rail, cathode up (conducts once the node
    # tries to rise above 3V3 + Vf).
    d.add(elm.Line().up().at(b_node.center).length(0.5))
    d.add(elm.Schottky().up().length(1.8))
    d.add(elm.Label().at((5.1, yb + 1.4)).label(
        "D_p  1N5819\n(cathode to 3V3)", fontsize=10))
    d.add(elm.Line().up().length(0.4))
    d.add(elm.Dot(open=True).label(
        "3V3 — NOT ON THIS BOARD TODAY;\nneeds a new conductor from the P4 header",
        loc="right", fontsize=9))

    d.add(elm.Line().right().at(b_node.center).length(3.2))
    d.add(elm.Dot(open=True).label("P4 GPIO", loc="top", fontsize=9))

    d.add(elm.Line().right().at(b_node.center).length(4.5))
    d.add(elm.Schottky().down().reverse().length(2.4)
          .label("D_n 1N5819\nanode to GND", loc="bottom", fontsize=9))
    d.add(elm.Ground())
    d.add(elm.Dot(open=True).at((11, yb + 2.7)).label("3V3", loc="top"))
    d.add(elm.Resistor().down().length(2.4)
          .label("R_bleed 200Ω\n1/4W candidate\none per board", loc="bottom", fontsize=9))
    d.add(elm.Ground())

    d.add(elm.Label().at((3.4, yb - 5.1)).label(
        "ratio 0.3197 CALCULATED, not built  ->  9V:2.88;  11V and up rests on the clamp.\n"
        "Clamp level MEASURED on the bench 2026-08-02: 16.00V in -> 3.494V at the node,\n"
        "i.e. 106 mV under the 3.600V abs max (rail measured at 3.327V, not 3.300V).\n"
        "HIGH threshold CALCULATED ~7.74V; VERIFY cranking minimum and VDD tolerance.\n"
        "At assumed 3.6V clamp: 16V current 0.474 mA/lane; VERIFY total rail sink at the required surge.\n"
        "Diode DECIDED: 1N5819. BAT85S measured 3.579V here — 21 mV, below meter accuracy.\n"
        "Five discretes: 10 diodes, 5 replacement Rb, 1 R_bleed, 1 oil Rpu and a 3V3 conductor.\n"
        "Oil Rpu 4.7k to input from +12V, per discrete_divider.svg; fuel is excluded.\n"
        "2026-09-13: U_SUP AND bleeder mandatory, not fitted. VERIFY six lanes at 16V (existing table: 12.8V).\n"
        "200ohm cost: 16.70mA/55.6mW at measured 3.327V/199.2ohm. VERIFY bare-divider back-feed too.\n"
        "EN control cannot stop lane injection. VERIFY cold-start recovery: bench first, then bike confirmation.",
        fontsize=9))

    # ------------------------------------------------------------ the argument
    d.add(elm.Label().at((3.4, yb - 9.6)).label(
        "WHY B EXISTS AT ALL — the bare-divider ratio window has closed to a point:\n"
        "     to stay under 3.6V at 16V of input        ratio <= 3.6/16.0 = 0.225\n"
        "     to still read a HIGH at 11V of input      ratio >= 2.475/11.0 = 0.225\n"
        "Exactly 0.225 satisfies both ideally, with ZERO tolerance margin. VERIFY these assumed endpoints.\n"
        "\n"
        "MEASURED 2026-09-12 — that case, not charging voltage, is where A's calculated 69 mV lived or died,\n"
        "and it died: two of four lanes below VIH with a weak battery (11.90-12.00V at IM-1).\n"
        "A healthy battery would lift all four over the line — which is the point, not an excuse.\n"
        "\n"
        "SECOND, INDEPENDENT ARGUMENT FOR B — the oil lane (IM pin 9) is a bare switch to ground\n"
        "whose pull-up lived inside the stock cluster, so this board must supply one. Under the\n"
        "bare divider that pull-up needs ~300 ohm and ~40 mA through the sensor switch to clear VIH;\n"
        "under B it is 4.7k and 2.5 mA. The two arguments were reached separately and agree.\n"
        "\n"
        "OPEN — LAYOUT, not electrical: the six rejected Dz clamps terminated on the col-18 GND rail.\n"
        "A Schottky to 3V3 cannot reuse those holes, and there is no 3V3 conductor on this board.\n"
        "The 3V3 route is NOT assigned. Do not read the drawing as a hole assignment.",
        fontsize=9))
