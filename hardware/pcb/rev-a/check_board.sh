#!/bin/sh
# Builds the routed board: placement, hand-drawn power copper, imported signal
# tracks (routing.ses), ground pour. Then KiCad's DRC, including a comparison of
# the board with the schematic.
#
# routing.ses is valid only for the placement it was made with. After moving a
# part run `./check_board.sh out.dsn`, autoroute out.dsn with Freerouting (2.3.0
# was used, inner layers off), and save the session as routing.ses.
set -e
cd "$(dirname "$0")"
A=/Applications/KiCad/KiCad.app/Contents
P="$A/Frameworks/Python.framework/Versions/Current/bin/python3"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
"$A/MacOS/kicad-cli" sch export netlist zeppl-rev-a.kicad_sch -o "$T/n.net" >/dev/null 2>&1
"$P" generate_board.py "$T/n.net" 2>/dev/null
"$P" route_power.py ${1:+"$1"} 2>/dev/null
[ -n "$1" ] || "$P" finish_board.py 2>/dev/null
"$A/MacOS/kicad-cli" pcb drc zeppl-rev-a.kicad_pcb --schematic-parity --format json -o "$T/d.json" >/dev/null 2>&1
python3 - "$T/d.json" <<'EOF'
import collections, json, sys
d = json.load(open(sys.argv[1]))
v = d["violations"]
print("unrouted:", len(d["unconnected_items"]), " errors:", sum(x["severity"] == "error" for x in v))
for k, n in collections.Counter((x["type"], x["severity"]) for x in v).items():
    print("  ", n, *k)
print("schematic parity:", dict(collections.Counter((x["type"] + " " + x["severity"]) for x in d.get("schematic_parity", []))) or "OK")
for x in d.get("schematic_parity", [])[:6]:
    print("  ", x["description"], [i["description"][:60] for i in x["items"]])
EOF
