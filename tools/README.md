# Tools

PC-side tools (Python 3, standard library only – nothing to install).

| Tool | Purpose |
|---|---|
| `range_summary.py` | Summarises a range-test log of the ground station (one Markdown row per `# mark`). Usage: `python3 tools/range_summary.py <logfile>`. See `docs/bench-tests.md` L2. |

Flight logs: the ground station prints one `T,` line per telemetry packet (10 Hz).
Extract them as CSV with `grep '^T,' <logfile> > flight.csv` (see `docs/bench-tests.md`,
"Recording flights").

| `flight_analysis.py` | Finds the flights in a flight-day log of the ground station, computes flight time, altitude, speed, distance, radio quality and stability with vs. without stabilisation, writes tables (`report.md`, `index.html`, `summary.csv`) and SVG graphs – report and graph labels in German (for the VA documentation). Usage: `python3 tools/flight_analysis.py <logfile> [<logfile> …]` (several logs in time order → one combined report in `data/flights/gesamtauswertung/`). Flight time and statistics count only the time in the air (throw until the plane lies still). See `docs/bench-tests.md`, "Recording flights". |
| `flight_analysis_all.py` | Combined report over **all** flight days: takes every `data/flights/*.log`, sorted by name (= date, `YYYY-MM-DD-…`), and runs `flight_analysis.py` on them together. Usage: `python3 tools/flight_analysis_all.py` (options `--dir`, `--out`). Result: `data/flights/gesamtauswertung/index.html`, published after a push to `main` on GitHub Pages: https://milohzwahlen.github.io/gibb-abu-flagship/ |

Tests (synthetic flight log, no hardware): `python3 -m unittest discover -s tools/tests -v`

Range test logs are evidence for the VA and are committed to `data/range-tests/`,
flight logs (CSV) to `data/flights/`.
