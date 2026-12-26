#!/usr/bin/env python3
"""Places the rev A parts on a board outline that fits the display board.

Run with KiCad's own Python (check_board.sh does). Coordinates are the display
board's, seen from its back: origin at its top-left corner, USB-C edge up.
Placement only: route_power.py and finish_board.py add the copper.
"""
import os
import re
import sys

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
FP = "/Applications/KiCad/KiCad.app/Contents/SharedSupport/footprints/"
OX, OY = 50.0, 50.0
mm = pcbnew.FromMM


def V(x, y):
    return pcbnew.VECTOR2I(mm(x + OX), mm(y + OY))


net = open(sys.argv[1]).read()
comps = dict(re.findall(r'\(comp\s*\(ref "([^"]+)"\).*?\(footprint "([^"]+)"\)', net, re.S))
values = dict(re.findall(r'\(comp\s*\(ref "([^"]+)"\)\s*\(value "([^"]*)"\)', net, re.S))
padnet = {}
for blk in re.split(r"\n\s*\(net\s", net[net.index("(nets"):])[1:]:
    name = re.search(r'\(name "([^"]*)"', blk)[1]
    for r, p in re.findall(r'\(node\s*\(ref "([^"]+)"\)\s*\(pin "([^"]+)"\)', blk):
        padnet[r, p] = name

b = pcbnew.BOARD()
b.SetCopperLayerCount(4)
nets = {}
for n in sorted(set(padnet.values())):
    nets[n] = pcbnew.NETINFO_ITEM(b, n)
    b.Add(nets[n])

place = {}


def at(ref, x, y, rot=0, back=False):
    assert ref not in place, ref
    place[ref] = (x, y, rot, back)


# Mounting points are the display board's LSK1-4 on Waveshare's layout sheet. The
# left pair is 27 mm apart and the right pair 34 mm: they are not a rectangle.
# J8 on the display board: pin 1 is the left end of the upper row.
at("J2", 53 - 24.13, 52.5 - 1.27, 270, True)
# J1 is kept right of x = 10: its soldered tails must not sit over the metal shell
# of the display board's USB-A socket (x -1..9, y 18..31).
at("J1", 16.4, 29.9, 90)
at("H1", 3.5, 38.0)
at("H2", 82, 45)
at("H3", 82, 11)
# On a shelf of bare laminate (x 0..24, y 7..18). Only the strip over the antenna
# itself, at the top edge of the ESP32-C6 module, is cut away.
at("H4", 3.5, 11)

# supply, left to right along the top edge
at("D1", 5.9, 30.2, 0)
at("C1", 5.5, 25.4, 180)
at("D2", 9.3, 22.9, 270)
at("C5", 17.5, 48.4, 0)
at("R1", 27.8, 12.5, 90)
at("D3", 32.4, 12.5, 90)
at("C2", 27.5, 4, 90)
at("C3", 31, 4, 90)
at("C4", 34, 4, 90)
at("U1", 39.5, 5.5, 0)
at("R2", 35.6, 11, 90)
at("R3", 35.6, 14.6, 90)
at("R4", 37.4, 11, 90)
at("C6", 39.5, 1.3, 0)
at("D4", 45.6, 6.6, 270)
at("L1", 55.6, 6.5, 0)
at("R7", 39.4, 11, 90)
at("C9", 39.4, 14.6, 90)
at("C10", 41.2, 11, 90)
at("R5", 43, 12.2, 90)
at("R6", 43, 15.6, 90)
at("C7", 64.5, 4, 90)
at("C8", 67.9, 4, 90)
at("U2", 72.4, 5, 180)
for i, r in enumerate(("R8", "R9", "R10", "R11")):
    at(r, 62.5 + 1.8 * i, 12, 90)
at("R12", 70.4, 11.5, 90)
at("C11", 72.2, 11.5, 90)
at("C12", 76.5, 5, 90)
at("C13", 78.4, 5, 90)
at("R61", 74.2, 12, 90)
at("D60", 76.2, 12, 90)

# inputs: one 7 mm column each, 12 V at the top, processor side next to J2
ORDER = [4, 2, 6, 1, 3, 5, 7, 8]  # follows J2 left to right, so the outputs do not cross
assert len(set(ORDER)) == 8
for i, k in enumerate(ORDER):
    x = 28.2 + 6.9 * i
    at(f"R{k}01", x - 1.3, 21.8, 90)
    at(f"R{k}02", x + 1.3, 21.8, 90)
    at(f"D{k}01", x, 25.8, 0)
    at(f"R{k}03", x, 28.0, 0)
    at(f"U{k}01", x, 33.6, 270)
    at(f"R{k}04", x - 1.6, 39.6, 90)
    at(f"R{k}05", x, 39.6, 90)
    at(f"C{k}01", x + 1.6, 39.6, 90)

# J1850 on the lower tongue
at("D8", 15.6, 57.5, 0)
at("D7", 23.6, 57.5, 0)
at("D6", 23.8, 62, 0)
at("D9", 17, 61.6, 0)
at("R506", 23.6, 31, 270)
at("R25", 31.5, 62, 0)
at("Q2", 37.5, 62, 0)
at("R24", 37.6, 58.4, 0)
at("R23", 41, 58.4, 0)
at("Q1", 41.5, 62, 0)
at("R22", 44.4, 62, 90)
at("U4", 47.6, 62, 0)
at("C22", 47.3, 58.4, 0)
at("U3", 52.4, 62, 0)
at("C21", 51.2, 58.4, 0)
at("R21", 55.6, 62.6, 90)
at("C20", 57.2, 62.6, 90)
at("R20", 54.8, 58.4, 0)
at("R26", 72.4, 62.6, 270)
at("R27", 70.8, 62.6, 90)
at("C23", 69.1, 58.4, 180)
at("R28", 62.8, 58.4, 180)
at("U5", 61, 62, 0)
at("R29", 59.4, 58.4, 180)
at("R30", 64.4, 62.6, 90)
at("D5", 73.1, 58, 0)
at("R31", 66, 62.6, 90)
at("R32", 67.6, 62.6, 90)
at("R33", 69.2, 62.6, 90)
at("C24", 66, 58.4, 0)
# analog and 3.3 V, right of the header
at("R60", 82.4, 51.8, 0)
at("C30", 82.4, 49.6, 0)
at("C31", 82.4, 54, 0)
at("R40", 26.6, 45.4, 0)
at("R41", 30.6, 45.4, 0)
at("C40", 33.8, 45.4, 0)
at("D40", 37.4, 45.4, 0)
at("R42", 41.3, 45.4, 0)
at("R50", 45.2, 45.4, 0)
at("R51", 49, 45.4, 0)
at("C50", 52, 45.4, 0)
at("D50", 55.5, 45.4, 0)
at("R52", 59.3, 45.4, 0)
at("J3", 82, 25, 90)
for i, n in enumerate((1, 2, 3, 4)):
    at(f"TP{n}", 80 + 3 * (i % 2), 34 + 3 * (i // 2)) if n > 1 else at("TP1", 22.9, 40.6)  # 12 V, away from the 5 V and 3.3 V points
for i, n in enumerate((5, 7, 8)):
    at(f"TP{n}", 63.5 + 3 * i, 45.4)
at("TP6", 29.6, 57.5)

missing = set(comps) - set(place)
assert not missing, f"not placed: {sorted(missing)}"
for ref, (x, y, rot, back) in place.items():
    lib, name = comps[ref].split(":")
    f = pcbnew.FootprintLoad(FP + lib + ".pretty", name)
    f.SetFPID(pcbnew.LIB_ID(lib, name))
    f.SetReference(ref)
    f.SetValue(values[ref])
    b.Add(f)
    f.SetPosition(V(0, 0))
    if back:
        f.Flip(f.GetPosition(), pcbnew.FLIP_DIRECTION_LEFT_RIGHT)
    f.SetOrientationDegrees(rot)
    if ref == "J2":
        f.SetPosition(V(x, y))
    else:
        c = pcbnew.BOX2I()
        first = True
        for p in f.Pads():
            bb = p.GetBoundingBox()
            if first:
                c, first = bb, False
            else:
                c.Merge(bb)
        centre = c.GetCenter() if not first else f.GetPosition()
        f.SetPosition(V(x, y) + (f.GetPosition() - centre))
    for p in f.Pads():
        n = padnet.get((ref, p.GetNumber()))
        if n:
            p.SetNet(nets[n])
    if ref == "U2":  # library thermal vias are 0.2 mm, which JLCPCB charges extra for
        for p in f.Pads():
            if p.HasHole():
                p.SetDrillSize(pcbnew.VECTOR2I(mm(0.3), mm(0.3)))
    if ref == "J1":  # JLCPCB drills run 0.08 mm small; leave room for the square pins
        for p in f.Pads():
            if p.GetNumber():
                p.SetDrillSize(pcbnew.VECTOR2I(mm(1.1), mm(1.1)))
                p.SetSize(pcbnew.F_Cu, pcbnew.VECTOR2I(mm(1.7), mm(1.7)))
            else:  # locating pegs
                p.SetDrillSize(pcbnew.VECTOR2I(mm(1.1), mm(1.1)))
                p.SetSize(pcbnew.F_Cu, pcbnew.VECTOR2I(mm(1.1), mm(1.1)))
    t = f.Reference()
    t.SetTextSize(pcbnew.VECTOR2I(mm(0.6), mm(0.6)))
    t.SetTextThickness(mm(0.1))
    f.Value().SetVisible(False)
    # Small parts carry no printed name: at this density the names only cover each other.
    t.SetVisible(ref[0] in "UQL" or ref in ("J1", "J2", "J3", "C5", "D1", "D2", "D3", "D4", "D6", "D7", "D8", "D60"))

# The header must mate pin for pin; a mirrored header would put 5 V on signals.
j2 = b.FindFootprintByReference("J2")
for num, x, y in ((1, 28.87, 51.23), (2, 28.87, 53.77), (39, 77.13, 51.23), (40, 77.13, 53.77)):
    q = next(p for p in j2.Pads() if p.GetNumber() == str(num)).GetPosition() - V(0, 0)
    assert abs(q.x - mm(x)) < mm(0.02) and abs(q.y - mm(y)) < mm(0.02), (num, q.x / 1e6, q.y / 1e6)

# The lower corners follow the display board's own concave cut-outs (radius 8.3 mm
# around (1.9, 64.3) and its mirror image), 0.3 mm inside them. That keeps the back
# plate's bolt holes open and leaves board around J2's last pins.
import math
arc = [(83.6 - 8.6 * math.sin(math.radians(a)), 64.3 - 8.6 * math.cos(math.radians(a))) for a in range(0, 91, 10)]
arc = [(x, y) for x, y in arc if y > 55.7]
left = [(85.5 - x, y) for x, y in arc]
outline = [(24, 0), (85.5, 0), (85.5, 55.7), *arc, (75.0, 65), (10.5, 65), *reversed(left), (0, 55.7), (0, 7), (24, 7)]
for p, q in zip(outline, outline[1:] + outline[:1]):
    s = pcbnew.PCB_SHAPE(b, pcbnew.SHAPE_T_SEGMENT)
    s.SetLayer(pcbnew.Edge_Cuts)
    s.SetStart(V(*p))
    s.SetEnd(V(*q))
    s.SetWidth(mm(0.1))
    b.Add(s)


def silk(text, x, y, size=0.9, rot=0, layer=pcbnew.F_SilkS, just=0):
    t = pcbnew.PCB_TEXT(b)
    t.SetText(text)
    t.SetPosition(V(x, y))
    t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
    t.SetTextThickness(mm(0.15 if size >= 0.75 else 0.1))
    t.SetTextAngleDegrees(rot)
    t.SetHorizJustify({-1: pcbnew.GR_TEXT_H_ALIGN_LEFT, 0: pcbnew.GR_TEXT_H_ALIGN_CENTER, 1: pcbnew.GR_TEXT_H_ALIGN_RIGHT}[just])
    if layer == pcbnew.B_SilkS:
        t.SetMirrored(True)
    b.Add(t)


# J1's and J3's housings cover the board around their pins, so the legends sit beside them.
silk("J1", 0.9, 42.2, 0.95, just=-1)
for i, x in enumerate(("12 ACC", "11 FUEL", "10 NEUTRAL", " 9 OIL", " 8 SPARE", " 7 J1850", " 6 +12V IN", " 5 GND", " 4 TURN R", " 3 TURN L", " 2 BEAM", " 1 unused")):
    silk(x, 0.9, 43.3 + 1.02 * i, 0.78, just=-1)
silk("1", 11.2, 37.4, 0.9)
silk("7", 21.6, 37.4, 0.9)
silk("12", 21.9, 22.4, 0.9)
silk("1", 78.7, 29.0, 0.9)
silk("J3 1=5V 2=GND", 81.6, 31.5, 0.62)
silk("3=RX 4=TX", 81.6, 32.5, 0.62)
for i, k in enumerate(ORDER):
    silk({1: "T-L", 2: "T-R", 3: "BEAM", 4: "NEU", 5: "OIL", 6: "KEY", 7: "ACC", 8: "SPARE"}[k], 28.2 + 6.9 * i, 18.6, 0.9)
for n, t in {1: "VIN", 2: "5VB", 3: "5V", 4: "3V3", 5: "GND", 6: "BUS", 7: "RX", 8: "TX"}.items():
    q = b.FindFootprintByReference(f"TP{n}").GetPosition()
    silk(t, q.x / 1e6 - 50, q.y / 1e6 - 50 + 1.45, 0.7)
silk("1", 27.3, 50.2, 0.8)
silk("ZEPPL CARRIER  REV A", 55, 48.3, 1.2)
silk("12 V AUTOMOTIVE  -  PROTOTYPE", 60, 16.2, 0.9)
b.GetDesignSettings().SetBoardThickness(mm(1.6))
pcbnew.SaveBoard(os.path.join(HERE, "zeppl-rev-a.kicad_pcb"), b)
print(len(place), "parts placed; J2 pins match the display socket")
