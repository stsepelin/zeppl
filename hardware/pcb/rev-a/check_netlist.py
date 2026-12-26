#!/usr/bin/env python3
"""Compares KiCad's netlist with the connections the design is meant to have.

INTENT is written by hand from the datasheets, not derived from the generator,
so a drawing mistake (missed junction, swapped pin) shows up as a difference.
Usage: check_netlist.py <netlist.net exported with kicad-cli sch export netlist>
"""
import re
import sys

# D1 and D8 are bidirectional, so which of their pins is grounded is arbitrary.
INTENT = {
    "VIN_RAW": "J1.6 D1.2 C1.1 D2.2 R506.1 R501.1 R601.1 R50.1",
    "VIN": "D2.1 C2.1 C3.1 C4.1 R1.1 D3.1 R2.1 U1.2 R24.1 Q2.2 TP1.1",
    "BULK": "R1.2 D3.2 C5.1",
    "BUCK_EN": "R2.2 R3.1 U1.3",
    "BUCK_RT": "R4.1 U1.4",
    "BUCK_BOOT": "U1.1 C6.1",
    "SW": "U1.8 C6.2 L1.1 D4.1",
    "FB": "U1.5 R5.2 R6.1",
    "BUCK_COMP": "U1.6 R7.1 C10.1",
    "BUCK_COMP2": "R7.2 C9.1",
    "5V_BUCK": "L1.2 C7.1 C8.1 R5.1 U2.9 U2.10 U2.11 U2.12 U2.13 R8.1 R10.1 TP2.1",
    "EF_EN": "U2.14 R8.2 R9.1",
    "EF_OVP": "U2.15 R10.2 R11.1",
    "EF_ILIM": "U2.17 R12.1",
    "EF_DVDT": "U2.18 C11.1",
    "+5V": "U2.4 U2.5 U2.6 U2.7 U2.8 C12.1 C13.1 J2.38 J2.40 J3.1 R61.1 TP3.1",
    "LED": "R61.2 D60.2",
    "3V3_IN": "J2.23 J2.39 R60.1",
    "+3V3": "R60.2 C30.1 C31.1 U3.8 U3.3 U4.5 U5.5 R21.1 C21.1 C22.1 C24.1 R30.1 R32.1 D40.2 D50.2 D5.2 TP4.1 " + " ".join(f"U{k}01.4" for k in range(1, 9)),
    # J1850
    "J1850_TX": "J2.17 R20.1 U3.2 U4.2 TP8.1",
    "TX_RC": "U3.7 R21.2 C20.1",
    "TX_C": "U3.6 C20.2",
    "TX_OK": "U3.5 U4.1",
    "TX_GATE": "U4.4 R22.1 Q1.1",
    "TX_PULL": "Q1.3 R23.2",
    "TX_BASE": "R23.1 R24.2 Q2.1",
    "TX_DRV": "Q2.3 R25.1",
    "TX_CLAMP": "R25.2 D9.2 D7.2",
    "TX_ZENER": "D9.1 D6.1",
    "J1850_BUS": "J1.7 D7.1 D8.2 R26.1 TP6.1",
    "RX_NODE": "R26.2 R27.1 C23.1 R28.1 D5.3",
    "RX_IN": "R28.2 U5.1 R29.1",
    "RX_REF": "U5.3 R32.2 R33.1",
    "RX_OUT": "U5.4 R29.2 R30.2 R31.1",
    "GPIO20": "R31.2 J2.27 TP7.1",
    # analog
    "IM11_FUEL": "J1.11 R40.1",
    "FUEL_NODE": "R40.2 R41.1 C40.1 D40.3 R42.1",
    "GPIO22": "R42.2 J2.30",
    "BAT_NODE": "R50.2 R51.1 C50.1 D50.3 R52.1",
    "GPIO21": "R52.2 J2.29",
    "GPIO28": "J2.25 J3.3",
    "GPIO29": "J2.33 J3.4",
}
GND = ["J1.5 D1.1 C1.2 C2.2 C3.2 C4.2 C5.2 R3.2 R4.2 U1.7 U1.9 D4.2 C7.2 C8.2 R6.2 C9.2 C10.2",
       "U2.3 U2.1 U2.16 U2.21 R9.2 R11.2 R12.2 C11.2 C12.2 C13.2 C30.2 C31.2 J3.2 D60.1 TP5.1",
       "J2.1 J2.15 J2.31 J2.8 J2.12 J2.22 J2.28 J2.36",
       "R20.2 U3.1 U3.4 U4.3 C21.2 C22.2 R22.2 Q1.2 D6.2 D8.1 R27.2 C23.2 U5.2 R33.2 C24.2 D5.1",
       "R41.2 C40.2 D40.1 R51.2 C50.2 D50.1"]
# k: (GPIO, J2 pin, J1 pin feeding the top of the channel or None, low side)
CH = {1: (32, 9, "IM3_TURN_L", 3), 2: (52, 5, "IM4_TURN_R", 4), 3: (51, 11, "IM2_BEAM", 2), 4: (30, 2, "IM10_NEUTRAL", 10),
      5: (49, 16, None, None), 6: (31, 6, None, None), 7: (2, 19, "IM12_ACC", 12), 8: (3, 21, "IM8_SPARE", 8)}
for k, (gp, jp, net, im) in CH.items():
    if net:
        INTENT[net] = f"J1.{im} R{k}01.1"
    INTENT[f"CH{k}_MID"] = f"R{k}01.2 R{k}02.1"
    INTENT[f"CH{k}_A"] = f"R{k}02.2 U{k}01.1 R{k}03.1 D{k}01.1"
    low = f"U{k}01.2 R{k}03.2 D{k}01.2"
    if k == 5:
        INTENT["IM9_OIL"] = "J1.9 R506.2 " + low
    else:
        GND.append(low)
    INTENT[f"CH{k}_E"] = f"U{k}01.3 R{k}04.1 R{k}05.1"
    INTENT[f"GPIO{gp}"] = f"R{k}05.2 C{k}01.1 J2.{jp}"
    GND.append(f"R{k}04.2 C{k}01.2")
INTENT["GND"] = " ".join(GND)
# deliberately unconnected
NC = "J1.1 U2.2 U2.19 U2.20 J2.13 J2.3 J2.7 J2.4 J2.35 J2.37 J2.10 J2.14 J2.18 J2.20 J2.24 J2.26 J2.32 J2.34"

s = open(sys.argv[1]).read()
nets = {}
for b in re.split(r"\n\s*\(net\s", s[s.index("(nets"):])[1:]:
    name = re.search(r'\(name "([^"]*)"', b)[1]
    nets[name] = {f"{r}.{p}" for r, p in re.findall(r'\(node\s*\(ref "([^"]+)"\)\s*\(pin "([^"]+)"\)', b)}
bad = 0
where = {p: n for n, ps in nets.items() for p in ps}
seen = set()
for name, want in INTENT.items():
    want = set(want.split())
    assert not (want & seen), (name, want & seen)
    seen |= want
    got = {}
    for p in want:
        got.setdefault(where.get(p), set()).add(p)
    real = max(got, key=lambda n: len(got[n]))
    have = nets.get(real, set())
    if have != want:
        bad += 1
        print(f"{name}: KiCad net {real!r}\n   missing {sorted(want - have)}\n   extra   {sorted(have - want)}")
for p in NC.split():
    if len(nets.get(where.get(p), {p})) > 1:
        bad += 1
        print("should be unconnected:", p, "is on", where[p])
left = set(where) - seen - set(NC.split())
if left:
    bad += 1
    print("not covered by INTENT:", sorted(left))
print("NETLIST", "FAIL" if bad else "OK", f"- {len(INTENT)} nets, {len(seen)} pins checked")
sys.exit(bool(bad))
