#!/usr/bin/env python3
"""Generates zeppl-rev-a.kicad_sch. The schematic is code so every value can be
reviewed as a diff; do not edit the .kicad_sch by hand, it is overwritten.

Values and their derivations: design-notes.md. Intended connections are listed
separately in check_netlist.py, which compares them with KiCad's own netlist.
"""
import json
import math
import os
import re
import uuid

from kicad_lib import pins, sym

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "zeppl-rev-a"
NS = uuid.UUID("6b1d3f0a-9d0e-4c53-8f5b-0a5a7f3e2c11")
_n = 0


def uid():
    global _n
    _n += 1
    return str(uuid.uuid5(NS, str(_n)))


ROOT = str(uuid.uuid5(NS, "root"))
G = 1.27


def g(v):
    return round(round(v / G) * G, 4)


def rect_symbol(name, ref, w, h, plist):
    """A plain box symbol; plist = (num, name, type, side, offset)."""
    o = [f'\t(symbol "{name}"\n\t\t(pin_names (offset 1.016))\n\t\t(exclude_from_sim no) (in_bom yes) (on_board yes)']
    for k, v, y in (("Reference", ref, h + 2), ("Value", name, -h - 2), ("Footprint", "", 0), ("Datasheet", "", 0), ("Description", "", 0)):
        hide = "" if k in ("Reference", "Value") else " (hide yes)"
        o.append(f'\t\t(property "{k}" "{v}" (at 0 {y} 0) (effects (font (size 1.27 1.27)){hide}))')
    o.append(f'\t\t(symbol "{name}_0_1" (rectangle (start {-w} {h}) (end {w} {-h}) (stroke (width 0.254) (type default)) (fill (type background))))')
    o.append(f'\t\t(symbol "{name}_1_1"')
    for num, pn, t, side, off in plist:
        x, y, a = {"l": (-w - 2.54, off, 0), "r": (w + 2.54, off, 180), "t": (off, h + 2.54, 270), "b": (off, -h - 2.54, 90)}[side]
        o.append(f'\t\t\t(pin {t} line (at {x} {y} {a}) (length 2.54) (name "{pn}" (effects (font (size 1.27 1.27)))) (number "{num}" (effects (font (size 1.27 1.27)))))')
    o.append("\t\t)\n\t)")
    return "\n".join(o)


CUSTOM = {
    "TPS25940": rect_symbol("TPS25940", "U", 10.16, 12.7, [
        ("9", "IN", "power_in", "l", 10.16), ("10", "IN", "passive", "l", 7.62), ("11", "IN", "passive", "l", 5.08),
        ("12", "IN", "passive", "l", 2.54), ("13", "IN", "passive", "l", 0), ("14", "EN/UVLO", "input", "l", -5.08), ("15", "OVP", "input", "l", -10.16),
        ("4", "OUT", "power_out", "r", 10.16), ("5", "OUT", "passive", "r", 7.62), ("6", "OUT", "passive", "r", 5.08),
        ("7", "OUT", "passive", "r", 2.54), ("8", "OUT", "passive", "r", 0), ("20", "~{FLT}", "open_collector", "r", -5.08), ("2", "PGOOD", "open_collector", "r", -7.62), ("19", "IMON", "output", "r", -10.16),
        ("17", "ILIM", "passive", "b", -7.62), ("18", "dVdT", "passive", "b", -2.54), ("3", "PGTH", "input", "b", 0), ("1", "DEVSLP", "input", "b", 2.54), ("16", "GND", "power_in", "b", 5.08), ("21", "EP", "passive", "b", 7.62)]),
    # KiCad 10.0.9's own 74LVC1G123 symbol draws ~CLR and GND at the same point,
    # which would silently tie ~CLR low and disable the transmitter.
    "LVC1G123": rect_symbol("LVC1G123", "U", 10.16, 7.62, [
        ("3", "~{CLR}", "input", "l", 5.08), ("2", "B", "input", "l", 2.54), ("7", "RCext", "passive", "l", 0), ("6", "Cext", "passive", "l", -2.54), ("1", "~{A}", "input", "l", -5.08),
        ("5", "Q", "output", "r", 2.54), ("8", "VCC", "power_in", "t", 0), ("4", "GND", "power_in", "b", 0)]),
    "BAV199": rect_symbol("BAV199", "D", 3.81, 2.54, [("1", "A", "passive", "l", 0), ("2", "K", "passive", "r", 0), ("3", "MID", "passive", "b", 0)]),
}

used, items, wires, placed, parts = {}, [], [], {}, []


def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")


def libsym(lib, name):
    k = f"{lib}:{name}"
    if k not in used:
        b = CUSTOM[name] if lib == "zeppl" else sym(lib, name)
        used[k] = (b.replace(f'(symbol "{name}"', f'(symbol "{k}"', 1), pins(b))
    return k, used[k][1]


def put(ref, lib, name, x, y, rot=0, val=None, fp="", lcsc="", mirror="", mpn="", show=True, rp=None, vp=None, dnp=False):
    x, y = g(x), g(y)
    k, ps = libsym(lib, name)
    pos = {}
    for num, (px, py, pn, pt) in ps.items():
        if mirror == "x":
            py = -py
        if mirror == "y":
            px = -px
        a = math.radians(rot)
        rx, ry = px * math.cos(a) - py * math.sin(a), px * math.sin(a) + py * math.cos(a)
        pos[num] = (round(x + rx, 4), round(y - ry, 4))
    placed[ref] = pos
    val = val or name
    power = ref.startswith("#")
    horiz = rot in (90, 270) if name in ("R", "C", "L", "FerriteBead", "C_Polarized") else rot in (0, 180)
    small = name in ("R", "C", "L", "FerriteBead", "C_Polarized", "D_Schottky", "D_Zener", "D_TVS", "1N4148W", "LED")
    if rp is None:
        rp = (0, -3.3) if small and horiz else (2.4, -1.1) if small else (0, -9)
    if vp is None:
        vp = (0, 3.3) if small and horiz else (2.4, 1.4) if small else (0, 9)
    just = "" if (small and horiz) or not small else " (justify left)"
    ra = 90 if rot in (90, 270) else 0
    s = [f'\t(symbol (lib_id "{k}") (at {x} {y} {rot})' + (f" (mirror {mirror})" if mirror else "") + f' (unit 1) (exclude_from_sim no) (in_bom {"no" if power or not lcsc else "yes"}) (on_board {"no" if power else "yes"}) (dnp {"yes" if dnp else "no"}) (uuid "{uid()}")']
    def prop(n, v, dx, dy, hide):
        s.append(f'\t\t(property "{n}" "{esc(v)}" (at {round(x + dx, 3)} {round(y + dy, 3)} {ra}) (effects (font (size 1.27 1.27)){just}{" (hide yes)" if hide else ""}))')
    prop("Reference", ref, *rp, power)
    prop("Value", val, *vp, not show or (power and name == "PWR_FLAG"))
    prop("Footprint", fp, 0, 0, True)
    prop("Datasheet", "", 0, 0, True)
    prop("Description", "", 0, 0, True)
    if lcsc:
        prop("LCSC", lcsc, 0, 0, True)
        prop("MPN", mpn, 0, 0, True)
        parts.append(dict(ref=ref, value=val, fp=fp, lcsc=lcsc, mpn=mpn, dnp=dnp))
    for num in ps:
        s.append(f'\t\t(pin "{num}" (uuid "{uid()}"))')
    s.append(f'\t\t(instances (project "{NAME}" (path "/{ROOT}" (reference "{ref}") (unit 1))))\n\t)')
    items.append("\n".join(s))
    return pos


def P(ref, num):
    return placed[ref][str(num)]


def wire(*pts):
    pts = [(round(a, 4), round(b, 4)) for a, b in pts]
    for a, b in zip(pts, pts[1:]):
        if a != b:
            assert a[0] == b[0] or a[1] == b[1], (a, b)
            wires.append((a, b))


def label(net, x, y, rot=0):
    if net in ("GND", "+3V3"):
        return (gnd if net == "GND" else v33)(x, y)
    just = {0: "left bottom", 180: "right bottom", 90: "left bottom", 270: "right bottom"}[rot]
    items.append(f'\t(label "{net}" (at {round(x, 4)} {round(y, 4)} {rot}) (effects (font (size 1.27 1.27)) (justify {just})) (uuid "{uid()}"))')


def tag(net, pt, dx=0, dy=0):
    """Label at the end of a short stub from a pin."""
    q = (pt[0] + dx * G, pt[1] + dy * G)
    wire(pt, q)
    label(net, *q, 180 if dx < 0 else 0)


def nc(pt):
    items.append(f'\t(no_connect (at {pt[0]} {pt[1]}) (uuid "{uid()}"))')


_pw = 0


def gnd(x, y):
    global _pw
    _pw += 1
    put(f"#PWR{_pw:03d}", "power", "GND", x, y, show=False)


def v33(x, y):
    global _pw
    _pw += 1
    put(f"#PWR{_pw:03d}", "power", "+3V3", x, y, vp=(0, -3.6))


def flag(x, y):
    global _pw
    _pw += 1
    put(f"#FLG{_pw:03d}", "power", "PWR_FLAG", x, y)


def text(t, x, y, size=1.8, bold=False):
    items.append(f'\t(text "{esc(t)}" (exclude_from_sim no) (at {x} {y} 0) (effects (font (size {size} {size}){" (bold yes)" if bold else ""}) (justify left top)) (uuid "{uid()}"))')


def box(x0, y0, x1, y1, title):
    items.append(f'\t(rectangle (start {x0} {y0}) (end {x1} {y1}) (stroke (width 0.3) (type dash)) (fill (type none)) (uuid "{uid()}"))')
    text(title, x0 + 2, y0 + 2, 3, True)


# ---------------------------------------------------------------- part shortcuts
R6, R12, R25 = "Resistor_SMD:R_0603_1608Metric", "Resistor_SMD:R_1206_3216Metric", "Resistor_SMD:R_2512_6332Metric"
C6, C12 = "Capacitor_SMD:C_0603_1608Metric", "Capacitor_SMD:C_1210_3225Metric"
SMA, SMB, SMC, SOD = "Diode_SMD:D_SMA", "Diode_SMD:D_SMB", "Diode_SMD:D_SMC", "Diode_SMD:D_SOD-123"
LC = json.load(open(os.path.join(HERE, "parts.json")))


def res(ref, val, x, y, rot=0, fp=R6):
    p = LC[f"R {val} {fp.split('_')[2]}"]
    return put(ref, "Device", "R", x, y, rot, val, fp, p[0], mpn=p[1])


def cap(ref, val, x, y, rot=0, fp=C6):
    p = LC[f"C {val} {fp.split('_')[2]}"]
    return put(ref, "Device", "C", x, y, rot, val, fp, p[0], mpn=p[1])


def part(ref, lib, name, x, y, key, fp, rot=0, val=None, **k):
    p = LC[key]
    return put(ref, lib, name, x, y, rot, val or key, fp, p[0], mpn=p[1], **k)


def vgnd(ref, pin=2):
    gnd(*P(ref, pin))


# ================================================================ 1. harness
box(10, 12, 98, 98, "1. BIKE CONNECTOR")
part("J1", "Connector_Generic", "Conn_02x06_Top_Bottom", 52, 50, "Micro-Fit 2x6", "Connector_Molex:Molex_Micro-Fit_3.0_43045-1212_2x06_P3.00mm_Vertical", rp=(1, -11), vp=(1, 11))
for n, net in {2: "IM2_BEAM", 3: "IM3_TURN_L", 4: "IM4_TURN_R", 6: "VIN_RAW", 7: "J1850_BUS", 8: "IM8_SPARE", 9: "IM9_OIL", 10: "IM10_NEUTRAL", 11: "IM11_FUEL", 12: "IM12_ACC"}.items():
    tag(net, P("J1", n), -4 if n <= 6 else 4)
nc(P("J1", 1))
a = P("J1", 5)
wire(a, (a[0] - 4 * G, a[1]))
label("GND", a[0] - 4 * G, a[1], 180)
text("Pin number = IM connector pin number\n1  constant +12V: NOT connected, cannot drain the battery\n6  switched +12V, through the 2 A harness fuse F1\n8  empty on this motorcycle, wired here as a spare input", 14, 72)

# ================================================================ 2. power
box(102, 12, 410, 98, "2. SUPPLY  12 V to 5 V, 2 A.  Survives reversed battery, 24 V jump start and load dump")
Y = g(38)
x0 = g(112)
label("VIN_RAW", x0, Y, 180)
part("D1", "Device", "D_TVS", 122, Y + 6 * G, "SMCJ28CA", SMC, 90, rp=(-3.5, -1.8), vp=(-10.5, 3.6))
cap("C1", "100nF/100V", 140, Y + 6 * G)
part("D2", "Device", "D_Schottky", 156, Y, "SS510B", SMB, 180)
wire((x0, Y), (P("D1", 2)[0], Y), (P("C1", 1)[0], Y), P("D2", 2))
for r in ("D1", "C1"):
    top = min(P(r, 1), P(r, 2), key=lambda q: q[1])
    bot = max(P(r, 1), P(r, 2), key=lambda q: q[1])
    wire(top, (top[0], Y))
    gnd(*bot)
flag(g(116), Y)
VX = {"C2": 172, "C3": 187, "C4": 202}
cap("C2", "4.7uF/100V", VX["C2"], Y + 6 * G, fp=C12)
cap("C3", "4.7uF/100V", VX["C3"], Y + 6 * G, fp=C12)
cap("C4", "100nF/100V", VX["C4"], Y + 6 * G)
res("R1", "10", 219, Y + 6 * G, fp=R25)
part("D3", "Device", "D_Schottky", 232, Y + 6 * G, "SS510B", SMB, 270)
part("C5", "Device", "C_Polarized", 219, Y + 17 * G, "470uF/63V", "Capacitor_THT:CP_Radial_D12.5mm_P5.00mm")
wire(P("D2", 1), (P("D3", 1)[0], Y))
for r in ("C2", "C3", "C4", "R1"):
    wire(P(r, 1), (P(r, 1)[0], Y))
    if r != "R1":
        gnd(*P(r, 2))
wire(P("D3", 1), (P("D3", 1)[0], Y))
wire(P("R1", 2), P("C5", 1))
m = (P("R1", 2)[0], g(P("R1", 2)[1] + 3 * G))
wire(P("D3", 2), (P("D3", 2)[0], m[1]), m)
vgnd("C5")
flag(g(180), Y)
label("VIN", g(210), Y)

part("U1", "Regulator_Switching", "TPS54360DDA", 272, Y + 4 * G, "TPS54360B-Q1", "Package_SO:Texas_HSOP-8-1EP_3.9x4.9mm_P1.27mm_ThermalVias", rp=(-6, -11), vp=(6, -11))
wire((P("D3", 1)[0], Y), P("U1", 2))
res("R2", "620k", 246, Y + 7 * G)
res("R3", "150k", 246, Y + 17 * G)
wire(P("R2", 1), (P("R2", 1)[0], Y))
wire(P("R2", 2), P("R3", 1))
en = P("U1", 3)
wire(en, (P("R2", 2)[0], en[1]))
vgnd("R3")
res("R4", "162k", 256, Y + 17 * G)
rt = P("U1", 4)
wire(rt, (P("R4", 1)[0], rt[1]), P("R4", 1))
vgnd("R4")
gx = P("U1", 7)
wire(gx, P("U1", 9))
gnd(*gx)
# power stage
L1x = 306
sw = P("U1", 8)
part("L1", "Device", "L", L1x, sw[1], "10uH 7.8A", "Inductor_SMD:L_Changjiang_FXL1040", 90)
cap("C6", "100nF", 291, P("U1", 1)[1], 90)
wire(P("U1", 1), P("C6", 1))
swx = g(298)
wire(sw, P("L1", 1))
wire(P("C6", 2), (swx, P("C6", 2)[1]), (swx, sw[1]))
part("D4", "Device", "D_Schottky", 298, sw[1] + 7 * G, "SS510B", SMB, 270, rp=(2.4, -1.1), vp=(2.4, 1.4))
wire(P("D4", 1), (P("D4", 1)[0], sw[1]))
vgnd("D4")
label("SW", swx + G, sw[1])
y5 = sw[1]
for i, r in enumerate(("C7", "C8")):
    cap(r, "47uF/10V", 318 + 13 * i, y5 + 7 * G, fp=C12)
    wire(P(r, 1), (P(r, 1)[0], y5))
    gnd(*P(r, 2))
res("R5", "53.6k", 344, y5 + 7 * G)
res("R6", "10.2k", 344, y5 + 17 * G)
wire(P("R5", 1), (P("R5", 1)[0], y5))
wire(P("R5", 2), P("R6", 1))
vgnd("R6")
wire(P("L1", 2), (P("R5", 1)[0], y5))
fb = (P("R5", 2)[0], g(P("R5", 2)[1] + 2 * G))
wire(fb, (fb[0] - 4 * G, fb[1]))
label("FB", fb[0] - 4 * G, fb[1], 180)
tag("FB", P("U1", 5), 2)
# compensation
cx = g(290)
cp = P("U1", 6)
res("R7", "13k", 290, Y + 20 * G)
cap("C9", "6.8nF", 290, Y + 28 * G)
cap("C10", "39pF", 306, Y + 24 * G)
wire(cp, (cp[0] + 1 * G, cp[1]), (cp[0] + 1 * G, g(Y + 15 * G)), (P("R7", 1)[0], g(Y + 15 * G)), P("R7", 1))
wire(P("R7", 2), P("C9", 1))
wire((P("R7", 1)[0], g(Y + 15 * G)), (P("C10", 1)[0], g(Y + 15 * G)), P("C10", 1))
vgnd("C9")
wire(P("C10", 2), (P("C10", 2)[0], P("C9", 2)[1]), P("C9", 2))
# eFuse
part("U2", "zeppl", "TPS25940", 374, y5 + 8 * G, "TPS25940A-Q1", "Package_DFN_QFN:Texas_RVC0020A_WQFN-20-1EP_3x4mm_P0.5mm_EP1.6x2.6mm_ThermalVias", rp=(0, -14.5), vp=(0, -17))
wire((P("R5", 1)[0], y5), P("U2", 9))
label("5V_BUCK", g(350), y5)
flag(g(354), y5)
for a, b in ((9, 10), (10, 11), (11, 12), (12, 13), (4, 5), (5, 6), (6, 7), (7, 8)):
    wire(P("U2", a), P("U2", b))
for n in (20, 2, 19):
    nc(P("U2", n))
tag("EF_EN", P("U2", 14), -1)
tag("EF_OVP", P("U2", 15), -1)
tag("EF_ILIM", P("U2", 17), 0, 2)
tag("EF_DVDT", P("U2", 18), 0, 4)
wire(P("U2", 3), P("U2", 1), P("U2", 16), P("U2", 21))
gnd(*P("U2", 16))
o = P("U2", 4)
wire(o, (g(394), o[1]))
label("+5V", g(394), o[1])

# eFuse programming
bx, by = 362, 76
for i, (r, v, net, d) in enumerate((("R8", "27k", "EF_EN", "R9"), ("R10", "49.9k", "EF_OVP", "R11"))):
    x = bx - 40 + i * 18
    res(r, v, x, by)
    res(d, "10k", x, by + 6 * G)
    tag("5V_BUCK", P(r, 1), 0, -1)
    wire(P(r, 2), P(d, 1))
    label(net, *P(r, 2))
    gnd(*P(d, 2))
res("R12", "36k", bx - 4, by + 6 * G)
label("EF_ILIM", *P("R12", 1))
vgnd("R12")
cap("C11", "10nF", bx + 11, by + 6 * G)
label("EF_DVDT", *P("C11", 1))
vgnd("C11")
cap("C12", "22uF/10V", bx + 28, by + 6 * G, fp="Capacitor_SMD:C_0805_2012Metric")
label("+5V", *P("C12", 1))
vgnd("C12")
cap("C13", "100nF", bx + 41, by + 6 * G)
label("+5V", *P("C13", 1))
vgnd("C13")
text("U2 cuts the display off above about 5.9 V or 2.5 A and blocks current\ncoming back from the display's USB port.", 324, 91.5, 1.5)
text("Starts at about 5.5 V, keeps running\ndown to about 4 V (cranking)", 106, 66)
text("C5 charges through R1 so the 2 A fuse\nsees no surge; it discharges through D3", 106, 76)

# ================================================================ 3. inputs
box(10, 102, 250, 292, "3. EIGHT ISOLATED INPUTS  (light only, no copper path from 12 V to the processor)")
CH = [("LEFT TURN", "IM3_TURN_L", "GND", 32), ("RIGHT TURN", "IM4_TURN_R", "GND", 52), ("HIGH BEAM", "IM2_BEAM", "GND", 51), ("NEUTRAL", "IM10_NEUTRAL", "GND", 30),
      ("OIL PRESSURE", "VIN_RAW", "IM9_OIL", 49), ("KEY ON", "VIN_RAW", "GND", 31), ("ACCESSORY", "IM12_ACC", "GND", 2), ("SPARE", "IM8_SPARE", "GND", 3)]
for i, (nm, hi, lo, gp) in enumerate(CH):
    X, y = 10 + 120 * (i % 2), 124 + 44 * (i // 2)
    k = i + 1
    text(nm, X + 4, y - 9, 1.8, True)
    res(f"R{k}01", "1.5k", X + 24, y, 90, R12)
    res(f"R{k}02", "1.5k", X + 37, y, 90, R12)
    U = part(f"U{k}01", "Isolator", "LTV-357T", X + 74, y + 2 * G, "LTV-217-B-G", "Package_SO:SOP-4_4.4x2.6mm_P1.27mm", rp=(0, -6), vp=(0, 6))
    lx, ly = P(f"R{k}01", 1)
    wire((lx, ly), (lx - 2 * G, ly))
    label(hi, lx - 2 * G, ly, 180)
    wire(P(f"R{k}01", 2), P(f"R{k}02", 1))
    wire(P(f"R{k}02", 2), P(f"U{k}01", 1))
    res(f"R{k}03", "2.2k", X + 47, y + 5 * G)
    part(f"D{k}01", "Diode", "1N4148W", X + 58, y + 5 * G, "1N4148W", SOD, 270, rp=(2.0, -1.8), vp=(-6, 9))
    yk = g(y + 11 * G)
    for r in (f"R{k}03", f"D{k}01"):
        q = sorted((P(r, 1), P(r, 2)), key=lambda t: t[1])
        wire(q[0], (q[0][0], P(f"U{k}01", 1)[1]))
        wire(q[1], (q[1][0], yk))
    u2 = P(f"U{k}01", 2)
    wire(u2, (u2[0], yk), (P(f"R{k}03", 1)[0], yk))
    if lo == "GND":
        gnd(P(f"R{k}03", 1)[0], yk)
    else:
        wire((P(f"R{k}03", 1)[0], yk), (P(f"R{k}03", 1)[0] - 4 * G, yk))
        label(lo, P(f"R{k}03", 1)[0] - 4 * G, yk, 180)
    if lo != "GND":  # contact wetting: about 14 mA keeps a damp or oxidised switch readable
        res("R506", "1k", X + 14, y + 14 * G, fp=R25)
        label(hi, *P("R506", 1))
        label(lo, *P("R506", 2))
    c = P(f"U{k}01", 4)
    wire(c, (c[0], c[1] - 2 * G))
    v33(c[0], c[1] - 2 * G)
    e = P(f"U{k}01", 3)
    res(f"R{k}04", "10k", X + 86, e[1] + 5 * G)
    res(f"R{k}05", "1k", X + 95, e[1], 90)
    cap(f"C{k}01", "100nF", X + 103, e[1] + 5 * G)
    wire(e, P(f"R{k}05", 1))
    wire(P(f"R{k}04", 1), (P(f"R{k}04", 1)[0], e[1]))
    vgnd(f"R{k}04")
    wire(P(f"R{k}05", 2), (g(X + 105), e[1]))
    wire(P(f"C{k}01", 1), (P(f"C{k}01", 1)[0], e[1]))
    vgnd(f"C{k}01")
    label(f"GPIO{gp}", g(X + 105), e[1])

# ================================================================ 4. J1850
box(254, 102, 410, 206, "4. J1850 VPW BUS")
text("TRANSMIT: Q1/Q2 topology as used on the bike. U3 cuts any pulse longer than 1 ms, so a hung\nprocessor cannot jam the bus. D7 keeps an unpowered or shorted board off the bus.", 257, 109, 1.6)
label("J1850_TX", g(262), g(132), 180)
yt = g(132)
res("R20", "10k", 268, yt + 5 * G)
wire((g(262), yt), (P("R20", 1)[0], yt))
wire(P("R20", 1), (P("R20", 1)[0], yt))
vgnd("R20")
part("U3", "zeppl", "LVC1G123", 298, yt + 2.54, "SN74LVC1G123", "Package_SO:VSSOP-8_2.3x2mm_P0.5mm", rp=(7, -10), vp=(11, 10))
part("U4", "74xGxx", "74LVC1G08", 334, yt + 8 * G, "SN74LVC1G08", "Package_TO_SOT_SMD:SOT-23-5", rp=(7, -6), vp=(10, 6))
wire((P("R20", 1)[0], yt), P("U3", 2))
A = P("U3", 1)
wire(A, (A[0] - 2 * G, A[1]))
label("GND", A[0] - 2 * G, A[1], 180)
q3 = P("U3", 3)
wire(q3, (q3[0] - 2 * G, q3[1]))
label("+3V3", q3[0] - 2 * G, q3[1], 180)
tag("TX_RC", P("U3", 7), -2)
tag("TX_C", P("U3", 6), -2)
v33(*P("U3", 8))
gnd(*P("U3", 4))
tag("TX_OK", P("U3", 5), 2)
i1, i2 = P("U4", 1), P("U4", 2)
wire(i1, (i1[0] - G, i1[1]))
label("TX_OK", i1[0] - G, i1[1], 180)
wire(i2, (i2[0] - G, i2[1]))
label("J1850_TX", i2[0] - G, i2[1], 180)
v33(*P("U4", 5))
gnd(*P("U4", 3))
res("R21", "10k", 262, 160)
cap("C20", "100nF", 274, 160)
v33(*P("R21", 1))
tag("TX_RC", P("R21", 2), 0, 1)
label("TX_RC", *P("C20", 1))
tag("TX_C", P("C20", 2), 0, 1)
cap("C21", "100nF", 288, 160)
v33(*P("C21", 1))
vgnd("C21")
cap("C22", "100nF", 300, 160)
v33(*P("C22", 1))
vgnd("C22")
out = P("U4", 4)
part("Q1", "Transistor_FET", "BSS138", 366, out[1], "BSS138", "Package_TO_SOT_SMD:SOT-23", rp=(6, -1.5), vp=(8, 1.5))
res("R22", "10k", 354, out[1] + 5 * G)
wire(out, P("Q1", 1))
wire(P("R22", 1), (P("R22", 1)[0], out[1]))
vgnd("R22")
gnd(*P("Q1", 2))
dq = P("Q1", 3)
res("R23", "10k", dq[0], dq[1] - 6 * G)
wire(P("R23", 2), dq)
yb = P("R23", 1)[1]
part("Q2", "Transistor_BJT", "Q_PNP_BEC", 384, yb, "MMBT2907A", "Package_TO_SOT_SMD:SOT-23", mirror="x", rp=(7, -1.5), vp=(9, 1.5))
wire(P("R23", 1), P("Q2", 1))
res("R24", "10k", 374, yb - 5 * G)
wire(P("R24", 2), (P("R24", 2)[0], yb))
E_ = P("Q2", 2)
wire(P("R24", 1), (P("R24", 1)[0], g(yb - 9 * G)), (E_[0], g(yb - 9 * G)), E_)
label("VIN", P("R24", 1)[0], g(yb - 9 * G))
tag("TX_DRV", P("Q2", 3), 0, 1)
yo = g(180)
label("TX_DRV", g(262), yo, 180)
res("R25", "150", 270, yo, 90, R25)
# D9 is there for a lost ground wire: without it the board's own supply current
# would return through D6 and D7 into the bus and hold it high.
part("D9", "Diode", "1N4148W", 282, yo + 6 * G, "1N4148W", SOD, 90, rp=(-6, -1.1), vp=(-11, 1.4))
part("D6", "Device", "D_Zener", 282, yo + 13 * G, "1SMA4736A 6.8V", SMA, 270, rp=(2.4, -1.1), vp=(2.4, 1.4))
part("D7", "Device", "D_Schottky", 296, yo, "SS510B", SMB, 180)
wire((g(262), yo), P("R25", 1))
wire(P("R25", 2), P("D7", 2))
wire(P("D9", 2), (P("D9", 2)[0], yo))
wire(P("D9", 1), P("D6", 1))
vgnd("D6")
part("D8", "Device", "D_TVS", 308, yo + 6 * G, "SMAJ24CA", SMA, 90, rp=(2.4, -1.8), vp=(2.4, 3.4))
res("R26", "10k", 324, yo, 90)
res("R27", "3.3k", 334, yo + 6 * G)
cap("C23", "1nF", 344, yo + 6 * G)
res("R28", "4.7k", 354, yo, 90)
wire(P("D7", 1), P("R26", 1))
label("J1850_BUS", g(311), yo)
dt = sorted((P("D8", 1), P("D8", 2)), key=lambda t: t[1])
wire(dt[0], (dt[0][0], yo))
gnd(*dt[1])
wire(P("R26", 2), P("R28", 1))
part("D5", "zeppl", "BAV199", 334, yo - 7 * G, "BAV199", "Package_TO_SOT_SMD:SOT-23", rp=(0, -4), vp=(8, 3.6))
wire(P("D5", 3), (P("D5", 3)[0], yo))
gnd(*P("D5", 1))
v33(*P("D5", 2))
for r in ("R27", "C23"):
    wire(P(r, 1), (P(r, 1)[0], yo))
    vgnd(r)
part("U5", "Comparator", "LMV331", 372, yo + 2 * G, "LMV331", "Package_TO_SOT_SMD:SOT-23-5", rp=(6, -5), vp=(6, 7))
wire(P("R28", 2), P("U5", 1))
v33(*P("U5", 5))
gnd(*P("U5", 2))
res("R29", "180k", 372, yo - 12 * G, 90)
fbx = P("R28", 2)[0] + G
wire(P("R29", 1), (fbx, P("R29", 1)[1]), (fbx, yo))
oc = P("U5", 4)
ox = g(384)
wire(oc, (ox, oc[1]), (ox, P("R29", 2)[1]), P("R29", 2))
res("R30", "4.7k", ox + 4 * G, yo - 5 * G)
v33(*P("R30", 1))
wire(P("R30", 2), (P("R30", 2)[0], oc[1]), (ox, oc[1]))
res("R31", "1k", 397, oc[1], 90)
wire((P("R30", 2)[0], oc[1]), P("R31", 1))
tag("GPIO20", P("R31", 2), 1)
tag("RX_REF", P("U5", 3), -1)
res("R32", "10k", 318, 160)
res("R33", "4.22k", 318, 160 + 6 * G)
v33(*P("R32", 1))
wire(P("R32", 2), P("R33", 1))
label("RX_REF", *P("R32", 2))
vgnd("R33")
cap("C24", "100nF", 332, 160)
v33(*P("C24", 1))
vgnd("C24")
text("RECEIVE thresholds at the bus: 1 above 4.1 V, 0 below 3.6 V", 310, 200, 1.6)

# ================================================================ 5. analog
box(254, 210, 410, 292, "5. FUEL SENDER AND BATTERY VOLTAGE")
for j, (net, rt_, rb_, c_, gp, y, pre, cv) in enumerate((("IM11_FUEL", "100k", "100k", "330nF", 22, 232, 4, "330nF"), ("VIN_RAW", "100k", "12k", "100nF", 21, 264, 5, "100nF"))):
    y = g(y)
    res(f"R{pre}0", rt_, 288, y, 90, R12)
    res(f"R{pre}1", rb_, 300, y + 6 * G)
    cap(f"C{pre}0", cv, 314, y + 6 * G)
    res(f"R{pre}2", "1k", 352, y, 90)
    part(f"D{pre}0", "zeppl", "BAV199", 332, y - 6 * G, "BAV199", "Package_TO_SOT_SMD:SOT-23", rp=(0, -4), vp=(8, 3.6))
    wire(P(f"R{pre}0", 1), (P(f"R{pre}0", 1)[0] - 2 * G, y))
    label(net, P(f"R{pre}0", 1)[0] - 2 * G, y, 180)
    wire(P(f"R{pre}0", 2), P(f"R{pre}2", 1))
    for r in (f"R{pre}1", f"C{pre}0"):
        wire(P(r, 1), (P(r, 1)[0], y))
        vgnd(r)
    wire(P(f"D{pre}0", 3), (P(f"D{pre}0", 3)[0], y))
    gnd(*P(f"D{pre}0", 1))
    v33(*P(f"D{pre}0", 2))
    tag(f"GPIO{gp}", P(f"R{pre}2", 2), 2)
text("0 to 6.5 V at the sender becomes 0 to 3.2 V.\nFull is about 1.0 V, empty about 3.9 V (extrapolated).", 257, 248, 1.6)
text("16 V becomes 1.71 V. Lets the software see cranking and a weak battery.", 257, 281, 1.6)

# ================================================================ 6. display
box(414, 12, 584, 150, "6. DISPLAY BOARD  (plugs straight into its 40-pin socket J8)")
part("J2", "Connector_Generic", "Conn_02x20_Odd_Even", 492, 72, "Header 2x20", "Connector_PinHeader_2.54mm:PinHeader_2x20_P2.54mm_Vertical", rp=(1, -27), vp=(1, 29))
J8 = {1: "GND", 3: None, 5: 52, 7: None, 9: 32, 11: 51, 13: None, 15: "GND", 17: "J1850_TX", 19: 2, 21: 3, 23: "3V3_IN", 25: 28, 27: 20, 29: 21, 31: "GND", 33: 29, 35: None, 37: None, 39: "3V3_IN",
      2: 30, 4: None, 6: 31, 8: "GND", 10: None, 12: "GND", 14: None, 16: 49, 18: None, 20: None, 22: "GND", 24: None, 26: None, 28: "GND", 30: 22, 32: None, 34: None, 36: "GND", 38: "+5V", 40: "+5V"}
for n, v in J8.items():
    q = P("J2", n)
    if v is None:
        nc(q)
    else:
        d = 8 if v == "GND" else 3
        tag(v if isinstance(v, str) else f"GPIO{v}", q, -d if n % 2 else d)
res("R60", "10", 436, 120, 90)  # a resistor, not a bead: a short on this board must not drag the display's 3.3 V down
wire(P("R60", 1), (P("R60", 1)[0] - 2 * G, P("R60", 1)[1]))
label("3V3_IN", P("R60", 1)[0] - 2 * G, P("R60", 1)[1], 180)
y3 = P("R60", 2)[1]
cap("C30", "10uF", 452, y3 + 5 * G, fp="Capacitor_SMD:C_0805_2012Metric")
cap("C31", "100nF", 466, y3 + 5 * G)
wire(P("R60", 2), (g(474), y3))
for r in ("C30", "C31"):
    wire(P(r, 1), (P(r, 1)[0], y3))
    vgnd(r)
v33(g(470), y3)
flag(g(474), y3)
text("J1850 transmit moved from GPIO24 to GPIO50 (pin 17): on the display\nboard GPIO24/25 are also the USB data lines.\nPins 18, 20 and 10 (GPIO36, 35, 34) are left alone: boot configuration pins.\nPins 3, 4, 7 (GPIO47, 46, 48) are not used: the display board powers GPIO39-48\nfrom a regulator that is on only while the SD card is in use.", 418, 132, 1.6)

# ================================================================ 7. extras
box(414, 154, 584, 292, "7. EXTRAS")
part("J3", "Connector_Generic", "Conn_01x04", 450, 178, "PH 4-pin", "Connector_JST:JST_PH_B4B-PH-K_1x04_P2.00mm_Vertical", rp=(1, -6), vp=(1, 9))
tag("+5V", P("J3", 1), -3)
tag("GND", P("J3", 2), -8)
tag("GPIO28", P("J3", 3), -3)
tag("GPIO29", P("J3", 4), -3)
text("Optional GPS or debug serial port.\n3 = into the processor, 4 = out", 456, 172, 1.6)
res("R61", "1k", 430, 208)
part("D60", "Device", "LED", 430, 208 + 7 * G, "LED green", "LED_SMD:LED_0603_1608Metric", 90, rp=(4, -1), vp=(4, 1.6))
label("+5V", *P("R61", 1))
led = sorted((P("D60", 1), P("D60", 2)), key=lambda t: t[1])
wire(P("R61", 2), led[0])
gnd(*led[1])
text("5 V present", 437, 206, 1.6)
for i, net in enumerate(("VIN", "5V_BUCK", "+5V", "+3V3", "GND", "J1850_BUS", "GPIO20", "J1850_TX")):
    x, y = 470 + 26 * (i % 4), 204 + 18 * (i // 4)
    put(f"TP{i + 1}", "Connector", "TestPoint", x, y, 0, net, "TestPoint:TestPoint_Pad_D1.5mm", rp=(2, -3.5), vp=(2, -1.2), show=False)
    q = P(f"TP{i + 1}", 1)
    if net == "+3V3":
        put(f"#PWR9{i:02d}", "power", "+3V3", q[0], q[1], 180, vp=(0, 4.5))
    elif net == "GND":
        gnd(*q)
    else:
        wire(q, (q[0], q[1] + 2 * G))
        label(net, q[0], q[1] + 2 * G)
for i in range(4):
    put(f"H{i + 1}", "Mechanical", "MountingHole", 430 + 22 * i, 256, 0, "3.2 mm", "MountingHole:MountingHole_3.2mm_M3", rp=(0, -4), vp=(0, 4))
text("Mounting holes: positions follow the display board, see README", 420, 264, 1.6)
flag(g(560), g(250))
gnd(g(560), g(250))

# ================================================================ junctions
ends = {}
for a, b in wires:
    for q in (a, b):
        ends[q] = ends.get(q, 0) + 1
for pos in placed.values():
    for q in pos.values():
        if q in ends:
            ends[q] += 1
def inside(q, a, b):
    if a[0] == b[0] == q[0]:
        return min(a[1], b[1]) < q[1] < max(a[1], b[1])
    return a[1] == b[1] == q[1] and min(a[0], b[0]) < q[0] < max(a[0], b[0])
pinpts = {q for pos in placed.values() for q in pos.values()}
for q in set(ends) | pinpts:
    mid = sum(inside(q, a, b) for a, b in wires)
    if ends.get(q, 0) >= 3 or (mid and (q in ends or q in pinpts)):
        items.append(f'\t(junction (at {q[0]} {q[1]}) (diameter 0) (color 0 0 0 0) (uuid "{uid()}"))')
for a, b in wires:
    items.append(f'\t(wire (pts (xy {a[0]} {a[1]}) (xy {b[0]} {b[1]})) (stroke (width 0) (type default)) (uuid "{uid()}"))')

out = [f'(kicad_sch\n\t(version 20250114)\n\t(generator "zeppl_generate")\n\t(uuid "{ROOT}")\n\t(paper "A2")',
       '\t(title_block (title "Zeppl cluster carrier, rev A") (date "2026-12-25") (rev "A-draft1") (comment 1 "NOT REVIEWED, NOT BUILT") (comment 2 "Generated by generate_schematic.py; do not edit by hand"))',
       "\t(lib_symbols"] + ["\t" + b.replace("\n", "\n\t") for b, _ in used.values()] + ["\t)"] + items + ['\t(sheet_instances (path "/" (page "1")))\n\t(embedded_fonts no)\n)']
open(os.path.join(HERE, NAME + ".kicad_sch"), "w").write("\n".join(out) + "\n")
with open(os.path.join(HERE, "zeppl.kicad_sym"), "w") as f:
    f.write('(kicad_symbol_lib\n\t(version 20241209)\n\t(generator "zeppl_generate")\n' + "\n".join(CUSTOM.values()) + "\n)\n")
# Project-level tables, so checks run the same on a machine where KiCad was never opened.
fps = sorted({p["fp"].split(":")[0] for p in parts} | {"TestPoint", "MountingHole"})
sys_ = sorted({k.split(":")[0] for k in used} - {"zeppl"})
row = '  (lib (name "{0}")(type "KiCad")(uri "{1}")(options "")(descr ""))'
with open(os.path.join(HERE, "sym-lib-table"), "w") as f:
    f.write("(sym_lib_table\n  (version 7)\n" + row.format("zeppl", "${KIPRJMOD}/zeppl.kicad_sym") + "\n" + "\n".join(row.format(n, "${KICAD10_SYMBOL_DIR}/" + n + ".kicad_sym") for n in sys_) + "\n)\n")
with open(os.path.join(HERE, "fp-lib-table"), "w") as f:
    f.write("(fp_lib_table\n  (version 7)\n" + "\n".join(row.format(n, "${KICAD10_FOOTPRINT_DIR}/" + n + ".pretty") for n in fps) + "\n)\n")
pro = os.path.join(HERE, NAME + ".kicad_pro")
# 0.15 mm clearance is inside JLCPCB's 4-layer limits; the eFuse
# and U3 (0.5 mm pitch) need it. Drills under 0.3 mm cost extra there.
cls = {"name": "Default", "clearance": 0.15, "track_width": 0.2, "via_diameter": 0.5, "via_drill": 0.3}
json.dump({"meta": {"filename": NAME + ".kicad_pro", "version": 3}, "sheets": [[ROOT, "Root"]],
           "board": {"design_settings": {"rules": {"min_clearance": 0.12, "min_track_width": 0.13, "min_copper_edge_clearance": 0.3, "min_through_hole_diameter": 0.3, "min_via_diameter": 0.4, "min_text_height": 0.5, "min_text_thickness": 0.08}}},
           "net_settings": {"classes": [cls, {**cls, "name": "Vehicle", "clearance": 0.25, "priority": 0}],
                            "netclass_patterns": [{"netclass": "Vehicle", "pattern": p} for p in ("/VIN", "/VIN_RAW", "/IM*", "/J1850_BUS", "/TX_DRV")]}}, open(pro, "w"), indent=2)
bom = {}
for p in parts:
    bom.setdefault((p["lcsc"], p["value"], p["fp"].split(":")[1], p["mpn"]), []).append(p["ref"])
with open(os.path.join(HERE, "bom.csv"), "w") as f:
    f.write("Comment,Designator,Footprint,LCSC Part #,MPN,Qty\n")
    for (l, v, fp, m), refs in sorted(bom.items(), key=lambda t: t[1][0]):
        f.write(f'"{v}","{",".join(refs)}","{fp}",{l},"{m}",{len(refs)}\n')
print(len(parts), "parts,", len(bom), "BOM lines")
