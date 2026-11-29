#!/usr/bin/env python3
"""Summarise a range test log from the ground station.

The ground station prints one CSV line per second and a line
    # mark,<time_s>,<text>
whenever you type a text in the serial monitor and press Enter (e.g. "50m").
Every mark starts a new measurement; all seconds until the next mark belong to it.

Usage:
    python3 tools/range_summary.py <logfile> [--skip 3]

Marks in the form "<distance>m T<test>" (e.g. "50m T3") are grouped into one table
per test (T1 .. T5), sorted by distance - ready to paste into docs/range-tests.md.
Other marks (e.g. "back 180m") are listed in an extra table at the end.
Only the Python standard library is used.

Packet loss in percent = lost / (received + lost). "LOST s" counts the seconds in which
the ground station received no telemetry at all.
"""

import argparse
import csv
import re
import sys
from dataclasses import dataclass, field


@dataclass
class Measurement:
    label: str
    rows: list = field(default_factory=list)


def parse(path):
    """Return the list of measurements found in the log file."""
    measurements = []
    header = None
    with open(path, encoding="utf-8", errors="replace") as f:
        for raw in f:
            line = raw.strip()
            if line.startswith("time_s,"):
                header = line.split(",")
            elif line.startswith("# mark,"):
                parts = line.split(",", 2)
                measurements.append(Measurement(label=parts[2] if len(parts) > 2 else "?"))
            elif header and measurements and line[:1].isdigit():
                values = next(csv.reader([line]))
                if len(values) == len(header):
                    measurements[-1].rows.append(dict(zip(header, values)))
            # every other line (monitor banner, "> ARMED", ...) is ignored
    return measurements


def mean(values):
    return sum(values) / len(values) if values else None


def summarise(m, skip):
    # The first seconds after a mark are often still "walking": skip them.
    rows = m.rows[skip:] if len(m.rows) > skip else m.rows
    ok = [r for r in rows if r["link"] == "OK"]
    ctrl_rx = sum(int(r["ctrl_rx"]) for r in ok)
    ctrl_lost = sum(int(r["ctrl_lost"]) for r in ok)
    tlm_rx = sum(int(r["tlm_rx"]) for r in rows)
    tlm_lost = sum(int(r["tlm_lost"]) for r in rows)
    ctrl_rssi = mean([int(r["ctrl_rssi_dbm"]) for r in ok if r["ctrl_rssi_dbm"] != "0"])
    tlm_rssi = mean([int(r["tlm_rssi_dbm"]) for r in rows if r["tlm_rssi_dbm"] != "0"])

    def pct(lost, rx):
        return f"{100.0 * lost / (rx + lost):.1f} %" if rx + lost else "–"

    def dbm(value):
        return f"{value:.0f}" if value is not None else "–"

    return (f"| {m.label} | {len(rows)} | {dbm(ctrl_rssi)} | {pct(ctrl_lost, ctrl_rx)} | "
            f"{dbm(tlm_rssi)} | {pct(tlm_lost, tlm_rx)} | {len(rows) - len(ok)} |")


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logfile")
    parser.add_argument("--skip", type=int, default=3,
                        help="seconds to ignore after each mark (default 3)")
    args = parser.parse_args()

    measurements = parse(args.logfile)
    if not measurements:
        sys.exit("No '# mark' lines found. Type e.g. '50m' + Enter in the monitor.")

    # Sort marks like "50m T3" into tests; everything else goes to "other".
    pattern = re.compile(r"^\s*(\d+)\s*m\s+T(\d+)\s*$", re.IGNORECASE)
    tests = {}
    other = []
    for m in measurements:
        match = pattern.match(m.label)
        if match:
            tests.setdefault(int(match.group(2)), []).append((int(match.group(1)), m))
        else:
            other.append(m)

    def table(title, items):
        print(f"\n### {title}\n")
        print("| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) "
              "| Telemetry loss | LOST s |")
        print("|---|---|---|---|---|---|---|")
        for m in items:
            print(summarise(m, args.skip))

    for test in sorted(tests):
        table(f"T{test}", [m for _, m in sorted(tests[test], key=lambda item: item[0])])
    if other:
        table("Other marks", other)


if __name__ == "__main__":
    main()
