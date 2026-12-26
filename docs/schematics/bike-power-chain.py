# Protected bike-power chain: 12V (V-Rod, ignition-switched) -> mini560 buck
# -> board 40-pin header 5V.
#
# 12V topology (settled, split point S2 - this file is the source of truth):
#   IM pin 6 -> F1 2A inline in the HARNESS -> signal board PWR/BUS (1,3)
#   -> signal board row-1 rail [Q2 emitter taps off here] -> transit (18,2)
#   -> power board IN -> D2 -> TVS1 -> C_HOLD -> mini560 -> D4 -> P4 header 5V
# The signal board's rail IS the split. The power board sources nothing back to
# it, and F1 is not a part of either board. Because the signal board sits
# upstream of D2, its rail is fused but NOT reverse-protected.
#
# Power injects at the HEADER (soldered feed, USB-C
# left free for data). The header 5V sits on the board's common VCC_5V rail
# AFTER the board's on-board USB reverse protection, so it gives the mini560
# NO reverse block -- D4 adds that. USB-C data can stay plugged in: the board's
# own AO3401 ideal-diode blocks back-feed into the laptop, D4 blocks back-feed
# into the mini560, so the two 5V sources OR safely at VCC_5V.
# Regenerate: see README.md in this directory.
import schemdraw
import schemdraw.elements as elm

with schemdraw.Drawing(file="bike-power-chain.svg", show=False) as d:
    d.config(unit=2.0, fontsize=10)
    GNDY = -4.2

    # ===== harness: F1 at the tap, upstream of BOTH boards (not a board part) =====
    start = d.add(elm.Dot(open=True)
                  .label("+12V bike\n(IM pin 6 Grey,\nignition-switched)", loc="left"))
    d.add(elm.Fuse().right().length(3.5).label("F1 2A blade\nharness fuse", fontsize=9))

    # ===== signal board: the row-1 rail IS the split (S2) =====
    # Everything downstream of F1 is fused; only what is downstream of D2 is
    # reverse-protected. The signal board sits BEFORE D2, so its rail (and Q2's
    # emitter) is fused but NOT reverse-protected. Drawn so the split is visible:
    # this file is the source of truth for the 12V direction.
    split = d.add(elm.Dot())
    d.add(elm.Line().up().at(split.center).length(2.6))
    d.add(elm.Dot(open=True).label(
        "to SIGNAL BOARD row-1 rail\n"
        "-> Q2 emitter (high-side TX)\n"
        "FUSED, NOT reverse-protected", loc="right", fontsize=9))
    d.add(elm.Line().right().at(split.center).length(1.5))

    # ===== power board: fed BY the signal board's transit terminal (18,2) =====
    d.add(elm.Schottky().right().label("D2  SB560\nreverse-polarity"))
    nA = d.add(elm.Dot())

    # load-dump clamp: unidirectional TVS (drawn as a zener, cathode to the
    # +rail) from the mini560 input node down to the ground rail.
    d.add(elm.Zener().down().reverse().at(nA.center).toy(GNDY))
    gA = d.add(elm.Dot())
    d.add(elm.Label().at((nA.center[0] - 1.4, -1.7)).label(
        "TVS1 P6KE18A\nTARGET, NOT FITTED\nWAS P6KE16A", fontsize=9))

    # ===== key-off hold-up cap (NEW 2026-09-12) =====
    # Sits on the 12V side AFTER D2 so it cannot back-feed the harness. Keeps
    # capacity is preliminary: detection plus flush/close/unmount energy is open.
    # The proposed 100 ms J1850-silence key-off detector fails on existing logs.
    d.add(elm.Line().right().at(nA.center).length(4.0))
    nC = d.add(elm.Dot())
    d.add(elm.Capacitor(polar=True).down().at(nC.center).toy(GNDY))
    gA2 = d.add(elm.Dot())
    d.add(elm.Label().at((nC.center[0] - 1.7, -1.7)).label(
        "C_HOLD\n1500uF/35V\nCAPACITY PRELIM.", fontsize=9))

    # ===== mini560 buck =====
    d.add(elm.Line().right().at(nC.center).length(2.6))
    mini = d.add(elm.Ic(
        pins=[elm.IcPin(name="VIN", side="left", slot="2/2"),
              elm.IcPin(name="GI", side="left", slot="1/2"),
              elm.IcPin(name="VOUT", side="right", slot="2/2"),
              elm.IcPin(name="GO", side="right", slot="1/2"),
              elm.IcPin(name="EN", side="top", slot="1/1")],
        size=(4.0, 3.8),
        label="mini560\nFIXED 5V, no trim\nVERIFY IC").anchor("VIN"))
    d.add(elm.Line().down().at(mini.GI).toy(GNDY))
    gB = d.add(elm.Dot())

    supervisor = d.add(elm.Ic(
        pins=[elm.IcPin(name="SENSE", side="left", slot="1/1"),
              elm.IcPin(name="OUT", side="right", slot="1/1"),
              elm.IcPin(name="GND", side="bottom", slot="1/1")],
        size=(5.0, 3.0),
        label="U_SUP\nVERIFY"
    ).right().anchor("SENSE").at((mini.EN[0] - 3.0, 6.0)))
    d.add(elm.Line().up().at(nC.center).toy(supervisor.SENSE))
    d.add(elm.Line().right().tox(supervisor.SENSE))
    d.add(elm.Line().down().at(supervisor.OUT).toy(3.3))
    d.add(elm.Line().left().tox(mini.EN[0] - 1.4))
    d.add(elm.Line().down().toy(mini.EN[1] + 0.3))
    d.add(elm.Line().right().tox(mini.EN))
    d.add(elm.Line().down().toy(mini.EN))
    d.add(elm.Ground().at(supervisor.GND))

    # ===== output reverse-block + board header =====
    d.add(elm.Line().right().at(mini.VOUT).length(0.5))
    d.add(elm.Diode().right().label("D4  XL74610\nideal-diode module\n(LM74610, ~0V drop)"))
    vcc = d.add(elm.Dot().label("VCC_5V", loc="bottom", ofst=(0, -0.15)))
    d.add(elm.Line().right().length(1.1))
    board = d.add(elm.Ic(
        pins=[elm.IcPin(name="P5V", side="left", slot="2/2", anchorname="P5V"),
              elm.IcPin(name="GND", side="left", slot="1/2", anchorname="GNDP")],
        size=(4.0, 3.8),
        label="Waveshare board\nJ8 5V = VCC_5V").anchor("P5V"))
    d.add(elm.Line().down().at(mini.GO).toy(GNDY))
    gC = d.add(elm.Dot())
    d.add(elm.Line().down().at(board.GNDP).toy(GNDY))
    gD = d.add(elm.Dot())

    # ===== coexisting USB-C source into VCC_5V via the board's own AO3401 =====
    d.add(elm.Line().up().at(vcc.center).length(1.6))
    top = d.add(elm.Dot())
    d.add(elm.Schottky().left().reverse().at(top.center).length(2.4)
          .label("on-board AO3401\nideal-diode\n(blocks back-feed\ninto laptop)", loc="top"))
    d.add(elm.Dot(open=True)
          .label("USB-C 5V\n(laptop, data port)", loc="left"))

    # ===== common ground rail =====
    gS = d.add(elm.Dot(open=True).at((start.center[0], GNDY)))
    d.add(elm.Line().at(gS.center).tox(gD.center))
    d.add(elm.Ground().at(gS.center))
    d.add(elm.Label().at((gS.center[0] + 0.1, GNDY - 0.5))
          .label("common ground: bike chassis / IM pin 5", loc="right", fontsize=9))

    # ===== captions (self-contained bench printout) =====
    d.add(elm.Label().at((1.5, -8.0)).label(
        "Order matters: F1 first, inline in the HARNESS at the tap (protects the whole run, both branches), "
        "then the signal-board rail, then reverse-polarity, then the load-dump TVS on the mini560 input.\n"
        "The signal board is upstream of D2: its rail and Q2's emitter are FUSED but NOT reverse-protected. "
        "Reversed feed polarity reaches the signal board unprotected - key the harness connector.\n"
        "MEASURE board current: ~1.0A continuous / ~2.0A peak at 5V are design estimates, not readings.\n"
        "TVS1 P6KE18A (axial), target change 2026-09-12, not fitted. The old P6KE16A was chosen from the wrong number: in the "
        "P6KE family the figure is the BREAKDOWN class, not the stand-off.\n"
        "P6KE16A stands off 13.6V - "
        "BELOW the measured running rail of 14.1-14.2V at IM pin 6 (1.63Vpp ripple, peaks ~15.0V),\n"
        "TVS1 is AFTER D2: MEASURE its terminal voltage/current. Exceeding stand-off alone does not prove overheating.\n"
        "P6KE18A: "
        "15.3V stand-off, 17.1-18.9V breakdown, 25.2V clamp at rated pulse current; mini560 limits unverified. "
        "Datasheets checked 2026-09-13: Littelfuse P6KE / MPS MP1584, cited in BOM.\n"
        "MP1584 VIN abs max 30V, operating max 28V: 30-25.2 = 4.8V IC headroom. VERIFY module's weakest part.\n"
        "C_HOLD 1500uF capacity PRELIMINARY, 35V required (old 25V < TVS 25.2V); VERIFY total shutdown energy.\n"
        "100ms J1850 silence is NOT key-off: ride gaps reach 2.011s. Shutdown trigger OPEN; no replacement selected.\n"
        "Ideal 1W hold-up to 6V: 122ms from 14.1V, 80ms from 11.95V. MEASURE real loads/timings/dropout.\n"
        "2026-09-13: U_SUP AND R_BLEED adopted, not fitted. U_SUP senses post-D2; EN pull-down ONLY, never 12V.\n"
        "EN abs max -0.3..6V; threshold 1.35/1.5/1.65V, hysteresis 300mV typ. VERIFY U_SUP threshold above 5V dropout.\n"
        "Separate signal-board R_BLEED mandatory: 200ohm/0.25W candidate, 16.70mA/55.6mW at measured 3.327V/199.2ohm.\n"
        "VERIFY six lanes live at 16V: existing zero-sink table is 12.8V only. EN control does not stop lane back-feed.\n"
                "D4 gives the mini560 the reverse block the header lacks: XL74610 ideal-diode module "
        "(LM74610, ~0V drop), two terminals, NO ground pad - nothing on it ties to GND.\n"
        "The mini560 on hand is FIXED-output (no trimpot, no voltage marking): it can only be "
        "accepted or rejected, never set. Measure 4.75-5.25V after D4 at no load, ~1A and briefly "
        "~2A BEFORE connecting the board. That also kills the SS34 fallback, which needed 5.35V.\n"
        "USB-C 5V and mini560 5V OR at VCC_5V: D4 blocks back-feed into the buck, the "
        "on-board AO3401 blocks back-feed into the laptop.",
        fontsize=8.5, halign="left"))
