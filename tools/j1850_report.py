#!/usr/bin/env python3
"""Digest J1850 capture logs into the Stage 3 worklist.

    ./j1850_report.py firmware/docs/captures/*.log

For every distinct message (grouped by its first three bytes — header +
mode, which is how the decode table is keyed) prints: count, share of
traffic, mean interval between repeats (the number Stage 4 IM replay
needs), payload variability, and the decode-table row it matches, if
any. Messages that repeat at a steady interval with the cluster
connected are the IM keep-alive candidates.

Reads the timestamped format j1850_capture.py writes; plain
`idf.py monitor` logs work too (no intervals without timestamps).
"""

import re
import statistics
import sys

# First-bytes prefixes from the roadmap's decode table
# (docs/reference/J1850-BUS.md, HarleyDroid-derived).
KNOWN = {
    "28 1B 10": "RPM = (HH<<8|LL)/4",
    "48 29 10": "speed = km/h-native counts (HH<<8|LL); /~195 -> mph (ride-1)",
    "48 3B 40": "neutral/clutch bits (bit5=N, bit7=clutch; ride-1 tentative)",
    "48 DA 40": "turn signals (bit1=L, bit0=R)",
    "68 88 10": "check engine / MIL (d3 & 0x80)",
    "A8 3B 10": "engine load / throttle (NOT gear on the V-Rod: no gear sensor)",
    "A8 49 10": "engine temp: C = raw - 40 (ride-1 confirmed)",
    "A8 69 10": "odometer ticks (~0.4 m each)",
    "A8 83 10": "fuel consumption ticks",
    "A8 83 61": "fuel gauge 0-6",
}

LINE_RE = re.compile(
    r"(?:^\s*(?P<ts>\d+\.\d+)\s+)?.*j1850: (?P<bytes>(?:[0-9A-F]{2} )+)\| CRC (?P<crc>OK|BAD)")

# Discrete-lane records written by the on-board ride log alongside the frames
# (firmware CONFIG_VROD_DISCRETE_INPUTS). Distinct record type, so it can never
# collide with LINE_RE above:
#   <sec>.<ms> disc: <lane> gpio=<n> raw=<0|1> logical=<0|1>
# Both raw and logical are recorded so the per-lane active-low setting can be
# checked against the wire instead of trusted.
DISC_RE = re.compile(
    r"^\s*(?P<ts>\d+\.\d+)\s+disc: (?P<lane>\S+) gpio=(?P<gpio>-?\d+) "
    r"raw=(?P<raw>[01]) logical=(?P<logical>[01])")


def main(paths: list[str]) -> int:
    if not paths:
        print(__doc__)
        return 2

    # key -> {count, bad, times per file, payloads set, example}
    groups: dict[str, dict] = {}
    total = bad_total = 0
    # Timestamps count from boot, so they only compare within one file.
    # (path, lane, gpio) -> {transitions, first_ts, last_ts, seen raw/logical pairs}
    lanes: dict[tuple[str, str, str], dict] = {}

    for path in paths:
        with open(path, encoding="utf-8", errors="replace") as f:
            for line in f:
                d = DISC_RE.search(line)
                if d:
                    lane = lanes.setdefault((path, d.group("lane"), d.group("gpio")), {
                        "n": 0,
                        "first": d.group("ts"), "last": d.group("ts"),
                        "pairs": set(),
                    })
                    lane["n"] += 1
                    lane["last"] = d.group("ts")
                    lane["pairs"].add((d.group("raw"), d.group("logical")))
                    continue

                m = LINE_RE.search(line)
                if not m:
                    continue
                total += 1
                data = m.group("bytes").split()
                key = " ".join(data[:3])
                g = groups.setdefault(key, {
                    "count": 0, "bad": 0, "times": {}, "payloads": set(),
                    "example": m.group("bytes").strip(),
                })
                g["count"] += 1
                if m.group("crc") == "BAD":
                    g["bad"] += 1
                    bad_total += 1
                if m.group("ts"):
                    g["times"].setdefault(path, []).append(float(m.group("ts")))
                g["payloads"].add(" ".join(data[3:]))

    if not total:
        print("no frames found in the given logs")
        return 1

    print(f"{total} frames, {bad_total} bad CRC, {len(groups)} distinct headers\n")
    hdr = f"{'header':<10} {'count':>6} {'share':>6} {'interval':>9} {'payloads':>8}  meaning"
    print(hdr)
    print("-" * len(hdr))
    for key, g in sorted(groups.items(), key=lambda kv: -kv[1]["count"]):
        deltas = [b - a for ts in map(sorted, g["times"].values()) for a, b in zip(ts, ts[1:])]
        interval = f"{statistics.median(deltas) * 1000:7.0f}ms" if deltas else "      —"
        meaning = KNOWN.get(key, "?")
        if g["bad"]:
            meaning += f"  [{g['bad']} bad CRC]"
        print(f"{key:<10} {g['count']:>6} {g['count'] / total:>5.0%} "
              f"{interval:>9} {len(g['payloads']):>8}  {meaning}")

    if lanes:
        print("\ndiscrete lanes (CONFIG_VROD_DISCRETE_INPUTS):")
        print(f"{'lane':<10} {'gpio':>5} {'edges':>6} {'window':>16}  raw->logical seen")
        print("-" * 62)
        shown = None
        for (path, name, gpio), l in sorted(lanes.items(), key=lambda kv: (kv[0][0], -kv[1]["n"])):
            if path != shown and len(paths) > 1:
                print(f"{path}:")
            shown = path
            pairs = " ".join(f"{r}->{g}" for r, g in sorted(l["pairs"]))
            window = f"{l['first']}..{l['last']}"
            print(f"{name:<10} {gpio:>5} {l['n']:>6} {window:>16}  {pairs}")
        print("  raw->logical shows the active-low mapping as it was applied;")
        print("  a lane that only ever shows one pair never changed state.")

    unknown = [k for k in groups if k not in KNOWN]
    if unknown:
        print("\nunknown headers (Stage 3 decode candidates / IM keep-alive suspects):")
        for k in sorted(unknown, key=lambda k: -groups[k]["count"]):
            print(f"  {k}   e.g. {groups[k]['example']}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
