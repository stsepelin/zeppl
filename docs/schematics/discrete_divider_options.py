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
# NOT A DECISION. A is the current direction; the choice is gated on measuring
# the actual HIGH level on the six discrete wires at the IM connector.
# Regenerate: see README.md in this directory.
import schemdraw
import schemdraw.elements as elm

with schemdraw.Drawing(file="discrete_divider_options.svg", show=False) as d:
    d.config(unit=2.4, fontsize=11)

    # ---------------------------------------------------------------- OPTION A
    d.add(elm.Label().at((3.4, 1.9)).label(
        "OPTION A — bare divider, no clamp   (CURRENT DIRECTION, already built)",
        fontsize=12))

    d.add(elm.Dot(open=True).at((0, 0)).label(
        "12V discrete\n(IM pins 2/3/4/6/9/10)", loc="left", fontsize=9))
    d.add(elm.Line().right().length(0.9))
    d.add(elm.Resistor().right().label("Ra\n10k"))
    a_node = d.add(elm.Dot())
    d.add(elm.Resistor().down().at(a_node.center).label("Rb\n2.7k", loc="bottom"))
    d.add(elm.Ground())

    d.add(elm.Line().right().at(a_node.center).length(3.2))
    d.add(elm.Dot(open=True).label("P4 GPIO", loc="right", fontsize=9))

    d.add(elm.Label().at((3.4, -4.9)).label(
        "ratio 0.2120 MEASURED  ->  9V:1.91   12V:2.54   14.4V:3.05   16V:3.39\n"
        "HIGH (VIH 2.475V) only above 11.67V of input; margin at 12.0V is 65 mV.\n"
        "3.6V abs max not reached until 17.0V — the top end is not the problem.\n"
        "No clamp at all: a line transient reaches the pin through Ra alone.",
        fontsize=9))

    # ---------------------------------------------------------------- OPTION B
    yb = -13.0
    d.add(elm.Label().at((3.4, -8.0)).label(
        "OPTION B — Schottky clamp to 3V3, and Rb re-valued because of it",
        fontsize=12))

    d.add(elm.Dot(open=True).at((0, yb)).label(
        "12V discrete\n(IM pins 2/3/4/6/9/10)", loc="left", fontsize=9))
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
        "D  BAT54 / 1N5819\n(cathode to 3V3)", fontsize=10))
    d.add(elm.Line().up().length(0.4))
    d.add(elm.Dot(open=True).label(
        "3V3 — NOT ON THIS BOARD TODAY;\nneeds a new conductor from the P4 header",
        loc="right", fontsize=9))

    d.add(elm.Line().right().at(b_node.center).length(3.2))
    d.add(elm.Dot(open=True).label("P4 GPIO", loc="right", fontsize=9))

    d.add(elm.Label().at((3.4, yb - 5.1)).label(
        "ratio 0.3197 CALCULATED, not built  ->  9V:2.88;  11V and up clamped at ~3.45V\n"
        "HIGH holds down to ~7.7V of input, so even cranking still reads correctly.\n"
        "Clamp current at 16V ~0.5 mA per lane, ~3 mA for six — nothing for the 3V3 rail.\n"
        "Cost: 6 diodes + 6 resistors + a 3V3 wire added to the loom between the boards.\n"
        "Caveat: with 3V3 down and 12V live, each D forward-feeds the rail through Ra,\n"
        "~1 mA per lane / ~6 mA for six. Both rails come up together — CONFIRM on the board.",
        fontsize=9))

    # ------------------------------------------------------------ the argument
    d.add(elm.Label().at((3.4, yb - 9.6)).label(
        "WHY B EXISTS AT ALL — the bare-divider ratio window has closed to a point:\n"
        "     to stay under 3.6V at 16V of input        ratio <= 3.6/16.0 = 0.225\n"
        "     to still read a HIGH at 11V of input      ratio >= 2.475/11.0 = 0.225\n"
        "No bare divider satisfies both. A is viable only because it gives up the low end.\n"
        "\n"
        "MEASURE: the actual HIGH level on each of the six wires at the IM connector,\n"
        "ignition ON and engine NOT running. That case — not charging voltage — is where\n"
        "neutral and oil must read correctly, and where A's 65 mV margin lives or dies.",
        fontsize=9))
