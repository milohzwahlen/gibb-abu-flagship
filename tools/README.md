# Tools

PC-side tools (Python 3, standard library only).

| Tool | Purpose |
|---|---|
| `range_summary.py` | Summarises a range-test log of the ground station (one Markdown row per `# mark`). Usage: `python3 tools/range_summary.py <logfile>`. See `docs/bench-tests.md` L2. |

Planned:

- `telemetry/` – reads the ground station's serial output, saves CSV files per flight,
  creates plots for the VA documentation.

Range test logs are evidence for the VA and are committed to `data/range-tests/`,
flight logs (CSV) to `data/flights/`.
