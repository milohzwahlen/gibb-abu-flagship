# Use of AI

The VA requires every aid that influenced the content to be declared. This log records
what was created or changed with AI assistance. Add an entry for every Claude Code
session (date, what, who checked it).

| Date | Tool | What | Checked by |
|---|---|---|---|
| Nov 2026 | Claude (claude.ai) | Parts list and compatibility check of all components | Miloh |
| 21 Nov 2026 | Claude (claude.ai) | Repository scaffold: CLAUDE.md, docs, platformio.ini, protocol and control libraries with unit tests, stage-0 bring-up firmware, CI workflow | Miloh (pending) |
| 22 Nov 2026 | Claude Code | `.gitignore`, PlatformIO version pin, progress/bench-test updates, stage-1 firmware (servo + ESC outputs) and bench tests F2/F3 | Miloh (stage 1 pending hardware test) |
| 28 Nov 2026 | Claude Code | Stage-2 radio link: ESP-NOW wrapper, ground station and flight firmware, failsafe/interlock and link statistics logic with unit tests, bench test L1, ADR-011 | Miloh (pending hardware test) |
| 29 Nov 2026 | Claude Code | Range-test support: telemetry v2, RSSI expiry, mark lines, `tools/range_summary.py`, L2 procedure and protocol template `range-tests.md` | Miloh (pending) |
| 29 Nov 2026 | Claude Code | Stage 3: sensor drivers, complementary filter, altitude and GPS logic with unit tests, telemetry v3, ground flight log, bench test S1, ADR-012 … ADR-014 | Miloh (pending hardware test) |
| 29 Nov 2026 | Claude Code | Evaluated S1 logs (attitude signs, trim, barometer), set trim values, added GPS message counter, clarified the yaw step in S1 | Miloh (S1 steps 1–3, 5, 6 tested; rest pending) |
| 29 Nov 2026 | Claude Code | Stage 4: stabilisation (angle mode, two PID controllers) with unit tests, robust sensor init (I2C bus clear, retries), `stab_active` telemetry, bench tests S2 and P1 (preflight + flight programme), ADR-015 | Miloh (pending hardware test) |
| 29 Nov 2026 | Claude Code | Evaluated S1 retest and first S2 run, deduced the inverted rudder stick, weight note updated | Miloh (tested S2 partly) |
| 29 Nov 2026 | Claude Code | Evaluated S2 repeat logs (rudder verified, elevator stick inverted) | Miloh (tested) |
| 29 Nov 2026 | Claude Code | Evaluated the complete S2 re-run, documented servo direction for the build-in | Miloh (tested) |
| 29 Nov 2026 | Claude Code | ADR-016 (no flash backup log), list of files for the documentation chat | Miloh (decision) |
| 1 Dec 2026 | Claude Code | Evaluated surface directions after the build-in, reversed elevator and rudder | Miloh (tested, re-check pending) |
| 1 Dec 2026 | Claude Code | Documented the passed surface-direction re-check | Miloh (tested) |
| 3 Dec 2026 | Claude Code | Documentation consistency pass: status, dates, test results, session log | Miloh (review) |
| 3 Dec 2026 | Claude Code | Flight analysis tool `tools/flight_analysis.py` (tables + SVG graphs) with tests, P1 flight guide extended, schedule updated | Miloh (pending: real flight log) |
| 3 Dec 2026 | Claude Code | ADR-017 (weight 261 g, insurance, SMV code of good practice) documented, analysis output translated to German, German flight-day guide `docs/flugtag-anleitung.md` | Miloh (decisions: insurance, language) |
| 6 Dec 2026 | Claude Code | Combined analysis over several flight logs (`flight_analysis_all.py`), airborne-time detection, evaluated flights 1–3 (crash causes as hypotheses) | Miloh (flights flown by Miloh + Ben; interpretation to review) |
| 7 Dec 2026 | Claude Code | Evaluated flights 4 and 5, GitHub Pages workflow for the combined analysis (ADR-018), documentation update | Miloh (flights flown by Miloh + Ben; interpretation to review) |
