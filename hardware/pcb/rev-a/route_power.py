#!/usr/bin/env python3
"""Adds the hand-drawn copper: power areas, planes, and plane vias.

Runs after generate_board.py with KiCad's Python. Signals are left for the
autorouter. Coordinates are the display board's, as in generate_board.py.
"""
import math
import os
import sys

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
PCB = os.path.join(HERE, "zeppl-rev-a.kicad_pcb")
mm = pcbnew.FromMM
V = lambda x, y: pcbnew.VECTOR2I(mm(x + 50), mm(y + 50))
b = pcbnew.LoadBoard(PCB)
F, B, G, P = pcbnew.F_Cu, pcbnew.B_Cu, pcbnew.In1_Cu, pcbnew.In2_Cu
CL = 0.16


def net(n):
    r = b.FindNet(n) or b.FindNet("/" + n)
    assert r, n
    return r


def poly(z, pts):
    o = z.Outline()
    o.NewOutline()
    for x, y in pts:
        o.Append(V(x, y))


def zone(name, layer, pts, prio, clear=0.25, solid=True):
    z = pcbnew.ZONE(b)
    z.SetLayer(layer)
    z.SetNet(net(name))
    z.SetAssignedPriority(prio)
    z.SetLocalClearance(mm(clear))
    z.SetMinThickness(mm(0.2))
    z.SetThermalReliefGap(mm(0.25))
    z.SetThermalReliefSpokeWidth(mm(0.4))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THT_THERMAL if solid else pcbnew.ZONE_CONNECTION_THERMAL)
    poly(z, pts)
    b.Add(z)


FULL = [(0.4, 18.4), (24.4, 18.4), (24.4, 0.4), (85.1, 0.4), (85.1, 55.1), (74.9, 55.1), (74.9, 64.6), (10.6, 64.6), (10.6, 55.1), (0.4, 55.1)]
BULK = b.FindFootprintByReference("C5").FindPadByNumber("1").GetNetname()

zone("VIN_RAW", F, [(5.8, 24.3), (12, 24), (12.8, 21.5), (15.8, 21.5), (15.8, 23.7), (13.4, 24.6), (11.4, 27), (11.4, 32.4), (7.4, 32.4), (7.4, 26.4), (5.8, 26.4)], 10)
zone("VIN", F, [(6.5, 18.5), (24.4, 18.5), (24.4, 4.3), (35.3, 4.2), (37.7, 4.4), (37.7, 5.35), (35.3, 5.6), (34.9, 7.4), (25.9, 7.4), (25.9, 13.6), (34.0, 13.4), (34.0, 16.9), (26, 17.2), (25, 21.2), (6.5, 21.2)], 10)
zone(BULK, F, [(26.1, 8.2), (34.8, 8.2), (34.8, 11.9), (26.1, 11.9)], 10)
zone(BULK, P, [(26.1, 8.2), (34.8, 8.2), (34.8, 12), (27.6, 12), (27.6, 50.6), (12.8, 50.6), (12.8, 46.3), (24.6, 46.3), (24.6, 9)], 10)
zone("SW", F, [(39.6, 0.6), (43.2, 0.6), (43.2, 2.8), (47.8, 2.8), (52.8, 3.2), (52.8, 9.8), (48.4, 9.8), (47.6, 6), (44.3, 5.7), (44.3, 4.2), (41.2, 4.2), (41.2, 2.4), (39.6, 2.2)], 10)
zone("5V_BUCK", F, [(58.4, 3.3), (62.6, 3.3), (62.8, 4.4), (69.7, 4.4), (69.9, 2.6), (72.4, 2.6), (72.4, 3.5), (71.4, 3.5), (71.4, 5.0), (70.2, 5.0), (69.7, 7.2), (62.4, 7.4), (62, 9.8), (58.4, 9.8)], 10)
zone("+5V", F, [(72.4, 2.6), (75.1, 2.6), (75.1, 4.95), (79.4, 4.95), (79.4, 8.3), (74.7, 8.3), (74.7, 5.0), (73.4, 5.0), (73.4, 3.5), (72.4, 3.5)], 10)
zone("+5V", B, [(74.9, 6.6), (79, 6.6), (79, 55), (73.2, 55), (73.2, 52.7), (75.4, 52.6), (75.4, 20), (74.9, 19)], 10)
zone("+3V3", P, [(28.2, 18.6), (85.1, 18.6), (85.1, 55.1), (74.9, 55.1), (74.9, 64.6), (10.6, 64.6), (10.6, 55.1), (12, 51), (28.2, 51)], 5)
zone("GND", G, FULL, 1, solid=False)
zone("GND", P, FULL, 0, solid=False)

# Backbones inside the areas above. The area alone would do electrically, but the
# autorouter is free to cut through an area and not through a track.
def path(name, layer, width, *pts):
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        t = pcbnew.PCB_TRACK(b)
        t.SetStart(V(x0, y0))
        t.SetEnd(V(x1, y1))
        t.SetWidth(mm(width))
        t.SetLayer(layer)
        t.SetNet(net(name))
        t.SetLocked(True)
        b.Add(t)
        spine.append((pcbnew.SHAPE_SEGMENT(V(x0, y0), V(x1, y1), mm(width)), net(name).GetNetCode(), layer))


spine = []
path("VIN_RAW", F, 1.5, (14.55, 22.4), (12, 24.6), (9.3, 25.05), (9.3, 30.2))
path("VIN_RAW", F, 0.8, (6.3, 25.4), (9.3, 25.2))
path("VIN_RAW", B, 0.6, (14.55, 22.4), (14.55, 21.3), (15.15, 20.7), (23.6, 20.7))
path("VIN_RAW", B, 0.3, (23.6, 20.7), (25, 20.7), (27.6, 18.1), (59.6, 18.1))  # sense feed for KEY and OIL
path("VIN_RAW", B, 0.6, (23.6, 20.7), (23.6, 25.6))
path("VIN_RAW", F, 0.6, (23.6, 25.6), (23.6, 27.9))
SENSE = (38.9, 59.6)
for x in SENSE:
    path("VIN_RAW", B, 0.3, (x, 18.1), (x, 23.2))
    path("VIN_RAW", F, 0.25, (x, 23.2), (x + 1.8, 23.2))
path("VIN", F, 0.95, (9.3, 20.7), (24.95, 20.7), (24.95, 5.6), (27.5, 5.5), (34, 5.0))
path("VIN", F, 0.5, (34, 4.95), (36.8, 4.87))
path("VIN", F, 1.1, (24.95, 15.46), (27.8, 15.46), (32.4, 14.8))
path(BULK, F, 1.5, (27.8, 9.6), (32.4, 10.3))
path("SW", F, 1.2, (45.6, 3.9), (50.85, 4.6), (50.85, 6.5))
path("SW", F, 0.6, (40.28, 1.3), (42.3, 1.5), (42.3, 3.55), (45.6, 3.9))
path("5V_BUCK", F, 1.2, (60.35, 6.5), (64.5, 5.6), (67.9, 5.5), (69.6, 4.9))
path("5V_BUCK", F, 0.8, (69.6, 4.9), (70.3, 4.25))
path("+5V", F, 0.8, (74.5, 4.2), (75.6, 5.95), (78.4, 5.95))
path("+5V", F, 1.2, (75.3, 7.6), (78.5, 7.6))
path("+5V", F, 0.8, (76.5, 5.95), (76.5, 7.6))
path("+5V", B, 3.0, (77, 8.2), (77, 48.4))
path("+5V", B, 0.7, (78.3, 48.4), (78.65, 49.4), (78.65, 53), (77.13, 53.77), (74.59, 53.77))

for r in ("H1", "H2", "H3", "H4"):  # washers and metal spacers touch the board here
    c = b.FindFootprintByReference(r).GetPosition()
    z = pcbnew.ZONE(b)
    z.SetIsRuleArea(True)
    z.SetDoNotAllowTracks(True)
    z.SetDoNotAllowVias(True)
    z.SetDoNotAllowZoneFills(True)
    z.SetDoNotAllowPads(False)
    z.SetDoNotAllowFootprints(False)
    z.SetLayerSet(pcbnew.LSET.AllCuMask(4) if hasattr(pcbnew.LSET, "AllCuMask") else pcbnew.LSET())
    poly(z, [(c.x / 1e6 - 50 + 3 * math.cos(a * math.pi / 12), c.y / 1e6 - 50 + 3 * math.sin(a * math.pi / 12)) for a in range(24)])
    b.Add(z)

# ---- plane vias ------------------------------------------------------------
VD, VH = 0.5, 0.3  # below 0.3 mm JLCPCB adds EUR 35 per order (2026-12-26)
pads = [p for f in b.GetFootprints() for p in f.Pads()]
zones = [z for z in b.Zones() if not z.GetIsRuleArea() and z.GetAssignedPriority() >= 5]
keep = [z for z in b.Zones() if z.GetIsRuleArea()]
outline = pcbnew.SHAPE_POLY_SET()
b.GetBoardPolygonOutlines(outline, False)
vias, tracks = [], list(spine)


def hit(a, c, clearance):
    return pcbnew.SHAPE.Collide(a, c, clearance)


VEHICLE = ("/VIN", "/IM", "/J1850_BUS", "/TX_DRV")


vehicle_codes = {p.GetNetCode() for p in pads if p.GetNetname().startswith(VEHICLE)}


def ok_shape(sh, nc, layers, extra=0.0):
    for p in pads:
        c = mm(0.26 if p.GetNetname().startswith(VEHICLE) else CL + extra)
        if p.GetNetCode() == nc and nc:
            continue
        if p.HasHole() and hit(p.GetEffectiveHoleShape(), sh, mm(0.25)):
            return False
        if any(p.IsOnLayer(l) and hit(p.GetEffectiveShape(l), sh, c) for l in layers):
            return False
    for v, n in vias:
        c = mm(0.26 if n in vehicle_codes else CL)
        if n != nc and hit(v, sh, c):
            return False
    for t, n, l in tracks:
        c = mm(0.26 if n in vehicle_codes else CL)
        if n != nc and l in layers and hit(t, sh, c):
            return False
    return True


def zone_ok(pt, nc, layers, r):
    for z in zones:
        if z.GetNetCode() != nc and z.GetLayer() in layers and z.Outline().Collide(pt, mm(r + 0.26)):
            return False
    return not any(k.Outline().Collide(pt, mm(r + 0.1)) for k in keep)


def add_via(pt, n):
    v = pcbnew.PCB_VIA(b)
    v.SetPosition(pt)
    v.SetWidth(mm(VD))
    v.SetDrill(mm(VH))
    v.SetLayerPair(F, B)
    v.SetNet(n)
    b.Add(v)
    vias.append((pcbnew.SHAPE_CIRCLE(pt, mm(VD / 2)), n.GetNetCode()))


def fan(p, count, width):
    n, nc = p.GetNet(), p.GetNetCode()
    c = p.GetPosition()
    bb = p.GetBoundingBox()
    got = 0
    base = math.hypot(bb.GetWidth(), bb.GetHeight()) / 2e6
    for d in [x * 0.1 for x in range(5, 34)]:
        for a in range(0, 360, 15):
            q = pcbnew.VECTOR2I(int(c.x + mm(d) * math.cos(math.radians(a))), int(c.y + mm(d) * math.sin(math.radians(a))))
            circ = pcbnew.SHAPE_CIRCLE(q, mm(VD / 2))
            if hit(p.GetEffectiveShape(F), circ, mm(0.05)):
                continue  # via-in-pad steals solder
            if not outline.Collide(q) or outline.CollideEdge(q, None, mm(VD / 2 + 0.52)):
                continue
            others = [v for v in vias if (v[0].GetCenter() - q).EuclideanNorm() < mm(VD + 0.2)]
            seg = pcbnew.SHAPE_SEGMENT(c, q, mm(width))
            # In2 areas of another net only need the via to be cleared by the fill, so check F and B.
            if others or not ok_shape(circ, nc, (F, B)) or not zone_ok(q, nc, (F, B), VD / 2) or not ok_shape(seg, nc, (F,)):
                continue
            if any(z.GetNetCode() != nc and z.GetLayer() == F and z.Outline().Collide(pcbnew.SEG(c, q), mm(width / 2 + 0.2)) for z in zones):
                continue
            add_via(q, n)
            t = pcbnew.PCB_TRACK(b)
            t.SetStart(c)
            t.SetEnd(q)
            t.SetWidth(mm(width))
            t.SetLayer(F)
            t.SetNet(n)
            b.Add(t)
            tracks.append((seg, nc, F))
            got += 1
            if got == count:
                return got
    return got


HEAVY = {("C2", "2"): 4, ("C3", "2"): 4, ("C4", "2"): 2, ("D4", "2"): 6, ("C7", "2"): 4, ("C8", "2"): 4, ("C12", "2"): 2, ("D1", "1"): 6, ("U1", "7"): 2, ("D6", "2"): 3, ("D8", "1"): 3, ("Q1", "2"): 2}
for pt, n in [((23.6, 25.6), "VIN_RAW")] + [((x, 23.2), "VIN_RAW") for x in SENSE] + [((30.6, y), BULK) for y in (8.8, 9.6, 10.4, 11.3)] + [((x, 7.7), "+5V") for x in (75.3, 76.1, 76.9, 77.7, 78.5)]:
    add_via(V(*pt), net(n))
poor = []
todo = [p for p in pads if p.GetNetname() in ("GND", "+3V3") and not p.HasHole() and p.IsOnLayer(F) and p.GetNumber()]
todo.sort(key=lambda p: -HEAVY.get((p.GetParentFootprint().GetReference(), p.GetNumber()), 0))
for p in pads:
    if (p.GetParentFootprint().GetReference(), p.GetNumber()) in (("U1", "9"), ("U2", "21"), ("J3", "2")):
        p.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)  # heat path, not a solder joint to relieve
for p in todo:
    r = p.GetParentFootprint().GetReference()
    if (r, p.GetNumber()) in (("U1", "9"), ("U2", "21")):
        continue  # thermal pads carry their own vias
    want = HEAVY.get((r, p.GetNumber()), 1)
    w = 0.5 if want > 1 and r not in ("U1", "Q1") else 0.25
    g = fan(p, want, w)
    if g < want:
        poor.append((r, p.GetNumber(), g, want))
u2 = b.FindFootprintByReference("U2")
for a, c in ((u2.FindPadByNumber("3").GetPosition(), u2.GetPosition()),):  # PGTH is boxed in: ground it through the thermal pad
    t = pcbnew.PCB_TRACK(b)
    t.SetStart(a)
    t.SetEnd(pcbnew.VECTOR2I(c.x, a.y))
    t.SetWidth(mm(0.2))
    t.SetLayer(F)
    t.SetNet(net("GND"))
    b.Add(t)
print("plane vias:", len(vias), "short of target:", poor)
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
pcbnew.SaveBoard(PCB, b)
if len(sys.argv) > 1:
    assert pcbnew.ExportSpecctraDSN(b, sys.argv[1])
    d = open(sys.argv[1]).read()
    for l in ("In1.Cu", "In2.Cu"):  # planes only: keep the autorouter off them
        d = d.replace(f"(layer {l}\n      (type signal)", f"(layer {l}\n      (type power)")
    open(sys.argv[1], "w").write(d.replace("(clearance 37.5 (type smd_smd))", "(clearance 120 (type smd_smd))"))
    print("DSN written")
