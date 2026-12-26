#!/bin/sh
# Writes the JLCPCB upload set to fab/ (not committed): gerbers.zip, bom.csv, cpl.csv.
set -e
cd "$(dirname "$0")"
K=/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli
# check_board.sh with a .dsn argument leaves an unrouted board under the same name.
"$K" pcb drc zeppl-rev-a.kicad_pcb --schematic-parity --severity-error --exit-code-violations -o /dev/null >/dev/null 2>&1 ||
	{ echo "board is unrouted, has DRC errors or does not match the schematic: run check_board.sh" >&2; exit 1; }
rm -rf fab && mkdir -p fab/g
"$K" pcb export gerbers zeppl-rev-a.kicad_pcb -o fab/g --layers F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts --subtract-soldermask >/dev/null 2>&1
"$K" pcb export drill zeppl-rev-a.kicad_pcb -o fab/g/ --excellon-separate-th >/dev/null 2>&1
"$K" pcb export pos zeppl-rev-a.kicad_pcb -o fab/pos.csv --format csv --units mm --side both >/dev/null 2>&1
(cd fab/g && zip -q ../gerbers.zip *)
cp bom.csv fab/bom.csv
"/Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3" - 2>/dev/null <<'P'
import csv
import pcbnew

# JLCPCB's zero angle per part, found by matching EasyEDA's footprint for each
# LCSC number to this board's pads (2026-12-26). Degrees added to KiCad's angle.
# The JLCPCB preview is the final check.
ADD = {"U1": 270, "U2": 270, "U3": 270, "U4": 180, "U5": 180, "Q1": 180, "Q2": 180, "D5": 180, "D40": 180, "D50": 180,
       "D60": 180, "J1": 180, "J3": 180, "J2": 270, **{f"U{k}01": 180 for k in range(1, 9)}}
b = pcbnew.LoadBoard("zeppl-rev-a.kicad_pcb")
want = {r for row in csv.DictReader(open("bom.csv")) for r in row["Designator"].split(",")}
rows = {r["Ref"]: r for r in csv.DictReader(open("fab/pos.csv")) if r["Ref"] in want}
assert set(rows) == want, want ^ set(rows)
with open("fab/cpl.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
    for r, row in sorted(rows.items()):
        # KiCad exports pin 1 for connectors; JLCPCB wants the middle of the part.
        xs = [p.GetPosition() for p in b.FindFootprintByReference(r).Pads() if p.GetNumber()]
        x = (min(q.x for q in xs) + max(q.x for q in xs)) / 2e6
        y = (min(q.y for q in xs) + max(q.y for q in xs)) / 2e6
        w.writerow([r, f"{x:.3f}", f"{-y:.3f}", row["Side"].capitalize(), f"{(float(row['Rot']) + ADD.get(r, 0)) % 360:g}"])
print(len(rows), "parts; bottom side:", [r for r in rows if rows[r]["Side"] == "bottom"])
P
rm fab/pos.csv
