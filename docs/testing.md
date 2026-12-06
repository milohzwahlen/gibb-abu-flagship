# Testing strategy

Four levels, from fast and cheap to slow and risky. A feature is only "done" when it
passed every level that applies to it.

| Level | What | Where | When |
|---|---|---|---|
| 1. Unit tests | Pure logic in `firmware/lib/` (protocol, stick mapping, PID, watchdog, …) | PC: `pio test -e native`, and GitHub Actions | every change in `lib/` |
| 2. Build | Both firmwares compile without errors | PC + GitHub Actions | every commit |
| 3. Bench tests | Hardware on the table, propeller off | `docs/bench-tests.md` | every hardware feature |
| 4. Flight tests | Real flights with a protocol | `bench-tests.md` P1 (preflight checklist + flight programme) | after all bench tests passed |

## Rules

- Logic that can be separated from hardware **must** be in `lib/` and have unit tests.
- Every new hardware feature gets a bench test entry **before** it is used in flight.
- Unit tests document behaviour: test names say what is expected
  (`test_watchdog_timeout`, not `test2`).
- A failing CI on GitHub blocks flying with that firmware version.

## Current coverage

| Library | Tests | Status (29 Nov 2026) |
|---|---|---|
| `protocol` | 7 (CRC reference value, round trips, corruption, length, version/type, lost-packet counting) | passing |
| `control` | 23 (axis mapping, pulses, µs → LEDC duty, triangle sweep, incremental throttle, watchdog incl. millis overflow, PID) | passing |
| `control` / `bench_motor` | 8 (arming, throttle limit, stop on any key, line endings ignored, 15 s command expiry) | passing |
| `control` / `link` | 12 (packet loss per second incl. wrap-around and restart, failsafe, interlock, resume after short loss, clamping) | passing |
| `control` / `ground_controls` | 7 (button debouncing, arm / stab toggles, throttle held at 0 while disarmed, kill) | passing |
| `tools/flight_analysis.py`, `flight_analysis_all.py` | 12 (Python, synthetic flight log: flight detection, short arming ignored, launch after motor check, stability with vs. without stabilisation, telemetry gap and loss, GPS path, ground station restart, outputs written, several logs together, mark before a short arming, date order of the all-script, airborne time from throw to rest, empty log) – `python3 -m unittest discover -s tools/tests` | passing |
| `control` / `stabiliser` | 13 (PID with gyro-rate D, no derivative kick, active only with IMU + link, signs nose down → up elevator / right wing down → left rudder, stick → wanted angle, pitch offset, clamping, I part + reset, bad time steps) | passing |
| `control` / `attitude`, `navigation` | 19 (axis mapping, accelerometer angles and signs, complementary filter, gyro bias, barometric altitude and zeroing, GPS distance, home position) | passing |
