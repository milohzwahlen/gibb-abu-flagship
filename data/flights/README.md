# Flight logs

Ground-station logs of the test flights (one file per flight day) and the extracted
`T,` flight data as CSV. How to record: `docs/bench-tests.md`, "Recording flights".
`tools/flight_analysis.py <log>` writes the analysis (tables + graphs) into a folder
with the log's name next to it. `tools/flight_analysis_all.py` analyses all logs
together (date order of the file names) into `gesamtauswertung/`.

Logs: `2026-12-05-flights.log` (flight 1), `2026-12-06-flights.log` (flights 2, 3),
`2026-12-07-flights-1.log` (flight 4), `2026-12-07-flights-2.log` (flight 5).

The combined analysis is published on GitHub Pages (raw analysis for the VA
documentation): https://milohzwahlen.github.io/gibb-abu-flagship/ – it is updated automatically when a new
`gesamtauswertung/` is pushed to `main` (workflow `.github/workflows/pages.yml`,
ADR-018).
