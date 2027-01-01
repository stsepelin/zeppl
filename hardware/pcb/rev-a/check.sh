#!/bin/sh
# Regenerates the schematic, then runs KiCad's ERC and the netlist comparison.
set -e
cd "$(dirname "$0")"
K=${KICAD_CLI:-/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli}
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
python3 generate_schematic.py
"$K" sch export netlist zeppl-rev-a.kicad_sch -o "$T/n.net" >/dev/null 2>&1
python3 check_netlist.py "$T/n.net"
"$K" sch erc zeppl-rev-a.kicad_sch --severity-all --format report -o "$T/erc.rpt" >/dev/null 2>&1
grep -E "^\[|ERC messages" -A2 "$T/erc.rpt" | head -60
"$K" sch export pdf zeppl-rev-a.kicad_sch -o schematic.pdf >/dev/null 2>&1
