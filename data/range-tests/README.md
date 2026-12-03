# Range test logs

Raw ground-station logs of the range tests (bench test L2), one file per test day.
Summarise with `python3 tools/range_summary.py <file>`; results go into
`docs/range-tests.md`.

| File | Content |
|---|---|
| `2026-11-29-feld-1.log` | Aborted first attempt (wrong marks), not evaluated |
| `2026-11-29-feld-2.log` | Range test version 1: stations 10–125 m, tests T1–T5 |
| `2026-11-29-feld.log` | Copy of `feld-2.log` (same content, saved separately on the field) |
