#!/usr/bin/env python3
"""Analyse ALL flight days at once: every `*.log` in data/flights/, oldest first.

The log files are named by date (e.g. 2026-12-05-flights.log, 2026-12-06-flights.log),
so sorting them by name puts them in time order. The analysis itself is done by
flight_analysis.py (same tables and graphs); the result goes to
data/flights/gesamtauswertung/ (open index.html in the browser).

Usage (from the repository root):
    python3 tools/flight_analysis_all.py
    python3 tools/flight_analysis_all.py --out <folder>
"""

import argparse
import glob
import os
import sys

import flight_analysis

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLIGHTS_DIR = os.path.join(REPO, "data", "flights")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--dir", default=FLIGHTS_DIR, help="folder with the .log files")
    parser.add_argument("--out", help="output folder (default: <dir>/gesamtauswertung)")
    args = parser.parse_args(argv)

    logs = sorted(glob.glob(os.path.join(args.dir, "*.log")))
    if not logs:
        print(f"Keine .log-Dateien in {args.dir}")
        return 1
    print("Logs (in dieser Reihenfolge):")
    for log in logs:
        print(f"  {os.path.basename(log)}")
    out = args.out or os.path.join(args.dir, "gesamtauswertung")
    return flight_analysis.main(logs + ["--out", out])


if __name__ == "__main__":
    sys.exit(main())
