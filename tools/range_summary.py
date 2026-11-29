#!/usr/bin/env python3
"""Summarise a range test log from the ground station.

The ground station prints one CSV line per second and a line
    # mark,<time_s>,<text>
whenever you type a text in the serial monitor and press Enter (e.g. "50m").
Every mark starts a new measurement; all seconds until the next mark belong to it.

Usage:
    python3 tools/range_summary.py <logfile> [<logfile> ...] [--skip 3]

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


# Column names of the ground station's CSV (stage 2, packet format v2). Used until the
# first header line appears: a log file can start in the middle of the output.
DEFAULT_HEADER = ("time_s,link,ctrl_rssi_dbm,ctrl_rx,ctrl_lost,tlm_rssi_dbm,tlm_rx,tlm_lost,"
                  "armed,stab,cmd_elev,cmd_rud,cmd_thr,out_elev,out_rud,out_thr,"
                  "motor_enabled,failsafe").split(",")


def parse(paths):
    """Return the list of measurements found in the log files (in the given order)."""
    measurements = []
    for path in paths:
        measurements.extend(parse_file(path, measurements[-1:]))
    return measurements


def parse_file(path, previous):
    """Parse one file. `previous` holds the last measurement of the file before, so rows
    at the start of a file (before its first mark) continue that measurement."""
    measurements = list(previous)
    header = DEFAULT_HEADER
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
    return measurements[len(previous):]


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
    parser.add_argument("logfiles", nargs="+", help="one or more log files, in time order")
    parser.add_argument("--skip", type=int, default=3,
                        help="seconds to ignore after each mark (default 3)")
    args = parser.parse_args()

    measurements = parse(args.logfiles)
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
