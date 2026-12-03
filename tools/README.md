# Tools

PC-side tools (Python 3, standard library only – nothing to install).

| Tool | Purpose |
|---|---|
| `range_summary.py` | Summarises a range-test log of the ground station (one Markdown row per `# mark`). Usage: `python3 tools/range_summary.py <logfile>`. See `docs/bench-tests.md` L2. |

Flight logs: the ground station prints one `T,` line per telemetry packet (10 Hz).
Extract them as CSV with `grep '^T,' <logfile> > flight.csv` (see `docs/bench-tests.md`,
"Recording flights").

| `flight_analysis.py` | Finds the flights in a flight-day log of the ground station, computes flight time, altitude, speed, distance, radio quality and stability with vs. without stabilisation, writes tables (`report.md`, `index.html`, `summary.csv`) and SVG graphs – report and graph labels in German (for the VA documentation). Usage: `python3 tools/flight_analysis.py <logfile>`. See `docs/bench-tests.md`, "Recording flights". |

Tests (synthetic flight log, no hardware): `python3 -m unittest discover -s tools/tests -v`

Range test logs are evidence for the VA and are committed to `data/range-tests/`,
flight logs (CSV) to `data/flights/`.
