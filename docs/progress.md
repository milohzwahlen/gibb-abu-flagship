# Progress and handover

Living status of the project. **Update at the end of every work session.** The next
session (human or Claude) starts by reading this file.

## Status – 7 Dec 2026 (flights finished)

Firmware complete (stages 0–4). On real hardware: G1, F1, F2, F3, L1, range test v1
(L2), S1 and S2 passed; the plane is built and all control surface directions are
correct (1 Dec). **Flights 1–5 flown** (5, 6 and 7 Dec; 1–4 stabilisation OFF, 5 ON).
Every flight ended in a crash; the longest (flight 4) stayed **10.9 s** in the air and
flew up to 25 m away. Radio link, telemetry and GPS fix (100 %) worked in all flights,
no failsafe. The documentation was printed on 7 Dec; what is left is the video
(submission 10 Dec, 10:30). Combined raw analysis online: https://milohzwahlen.github.io/gibb-abu-flagship/
(ADR-018). **Not verified:** a controlled flight, the stabilisation gains in the air,
the cause of the pitch-up (hypotheses only).

### Done

- Hardware complete (see `hardware.md`).
- Architecture decided (`decisions.md` ADR-001 … ADR-018).
- Repository scaffold: `CLAUDE.md`, documentation, PlatformIO project with environments
  `flight`, `ground`, `native`. Pushed to GitHub (`milohzwahlen/gibb-abu-flagship`).
- CLion + PlatformIO + Claude Code set up on Miloh's Linux machine.
- `lib/protocol`: packet format with CRC-16 and sequence numbers. 7 unit tests.
- `lib/control`: stick mapping, pulse conversion, incremental throttle, link watchdog,
  PID. 19 unit tests.
- Stage-0 bring-up firmware for both boards (serial banner, LED, I2C scan / joystick
  readout).
- `wiring.md`: exact hole plan for both breadboards, checked against the real board
  (Nano USB left, A-row in row c, D-row in row g, VIN in c15; column 16 covered by the
  Nano, so the flagship's +5 V / GND buses are on column 17).
- `.gitignore` (build output `.pio/` is no longer at risk of being committed).
- `platformio.ini`: `espressif32` pinned to exactly **6.13.0** (Arduino core 2.0.17).
- Stage-1 flight firmware (ADR-010): PWM outputs via LEDC (`src/flight/pwm_output.*`),
  servo sweep test pattern, motor from serial keys with safety rules
  (`lib/control/bench_motor.*`), start/brownout counter in flash. Bench tests F2, F3
  written (`bench-tests.md`). To repeat F2/F3, check out commit `88068d4` (stage 1);
  the current firmware no longer has the serial motor keys.
- Stage-2 firmware (ADR-011): ESP-NOW broadcast (`src/common/radio.*`), ground station
  sends sticks 50 Hz and prints a CSV line per second, flagship with failsafe + motor
  interlock (`lib/control/link.*`), telemetry 10 Hz with RSSI and packet loss, ground
  input logic (`lib/control/ground_controls.*`). Bench test L1 written.
- Range-test support (29 Nov): telemetry v2 with `controlPacketsReceived`, RSSI reported
  as 0 when older than 1 s, `# mark` lines typed in the ground monitor,
  `tools/range_summary.py`, protocol template `range-tests.md`, bench test L2.
  Used in range test v1 (29 Nov) – works.
- Stage-3 firmware (ADR-014): IMU / barometer / GPS drivers (`src/flight/sensors.*`),
  complementary filter + gyro bias (`lib/control/attitude.*`), barometric altitude,
  GPS distance and home (`lib/control/navigation.*`), telemetry v3, 10 Hz `T,` flight
  log lines on the ground station, no serial wait at boot (faster restart). Bench test
  S1 written. **S1 partly passed (29 Nov, indoors):** attitude signs, trim, drift,
  barometer work on hardware; yaw sign passed after the stage-4 upload. GPS fix
  outdoors, arming reset of alt/home still untested. Ground `T,` flight log lines work
  (seen in S2).
- After S1 (29 Nov): trim roll 0.9° / pitch 0.6° set (housing on desk, re-check in the
  fuselage), GPS message counter `msg` in the status line. `msg` verified on hardware
  (~5.6 messages/s indoors → GPS sends). Second S1 attempt: `imu MISSING` after the
  upload (start #23) – probably a stuck I2C bus; GPS fix outside not possible (rain).
- Stage-4 firmware (29 Nov, ADR-015): angle-mode stabilisation with two PID controllers
  (`lib/control/stabiliser.*`, `Pid::updateWithRate`), active only with IMU ok and no
  failsafe, status `stab ON/off/NO IMU`, telemetry bit `stab_active` + ground log
  column. Sensor init with I2C bus clear and 3 attempts. Bench tests S2 and P1
  (preflight + flight programme) written. S2 passed on the bench (29 Nov, after
  inverting both sticks on the ground station); IMU init fine since (start #25).
  Both servos reversed after the build-in (1 Dec), directions verified. Gains
  **untested in flight**.

### Verified

| What | How | Result |
|---|---|---|
| Unit tests (89) | `pio test -e native` | all passing |
| Flight + ground firmware compile | `pio run` with espressif32 6.13.0 | both SUCCESS; flash ~10 %, RAM ~10 % |
| **G1** ground station: joysticks + buttons | real hardware, Miloh, 22 Nov 2026 | **passed** – all axes −1000 … +1000, 0 at rest, both buttons |
| **F1** flagship: board + I2C sensors | real hardware, Miloh, 22 Nov 2026 | **passed** – 0x42, 0x47, 0x6B found |
| **F2** servos on BEC power, Nano stable at 5 V VIN | real hardware, Miloh, 28 Nov 2026 | **passed** – with USB and 2 min battery only, brownouts 0 |
| **F3** ESC arming + throttle, propeller off | real hardware, Miloh, 28 Nov 2026 | **passed** – motor reversed (2 wires swapped), now CCW seen from front |
| **L1** radio link, arm/kill, failsafe | real hardware, Miloh, 29 Nov 2026 | **passed** – RSSI −25 … −51 dBm at 1 m, loss 0–1/s, failsafe and interlock work |
| Surface directions, manual + stabilised (built in) | real hardware, Miloh, 1 Dec 2026 | **passed** – both servos reversed in software, all 8 checks from behind correct |
| **S2** stabilisation directions (servos not linked) | real hardware, Miloh, 29 Nov 2026 | **passed** – stick, IMU and PID signs agree on both axes, failsafe beats stabilisation |
| **S1** sensors (steps 1–6) | real hardware indoors, Miloh, 29 Nov 2026 | **passed** – pitch/roll signs correct, `kImuAxes` default kept, no drift in 5 min, baro reacts to 20 cm |
| **L2** range test v1 (5 tests × 6 stations) | field, Miloh + Ben, 29 Nov 2026 | done – control < 10 % loss up to 75 m (T1), telemetry lost from ~100 m; `range-tests.md` |

### Next steps

1. **Video documentation** (Miloh) until the submission on **10 Dec 2026, 10:30**.
   Graphs and numbers: `data/flights/gesamtauswertung/` or the online raw analysis
   https://milohzwahlen.github.io/gibb-abu-flagship/.
2. Flight days done: flights 1–5 on 5, 6 and 7 Dec (see "Flight results"). The P1
   programme could not be completed (no controlled flight, so no stab switch-on at
   height and no fair stab ON / OFF comparison).
3. Documentation printed on 7 Dec. Range test (29 Nov, ADR-013) and flight results are
   the measurements for the VA goals.
4. Only if the project continues after the VA: see "Open questions / risks" (centre of
   gravity, thrust line, I term only in the air).

### Flight results (5–7 Dec 2026)

Combined analysis: `python3 tools/flight_analysis_all.py` →
`data/flights/gesamtauswertung/` (logs `data/flights/2026-12-05-flights.log`,
`2026-12-06-flights.log`, `2026-12-07-flights-1.log`, `-2.log`). Times count only
the time in the air. Online: https://milohzwahlen.github.io/gibb-abu-flagship/

| # | Date | Air time | Max. alt. | Max. speed | What happened |
|---|---|---|---|---|---|
| 1 | 5 Dec | 1.8 s | 0.4 m | 8.3 m/s | Thrown with the nose ~12° down, no elevator input; nose dropped to −63°, roll flipped, crash. Repairs needed. |
| 2 | 6 Dec | 3.3 s | 2.3 m | 6.9 m/s | Headwind. Up-elevator (~+330) held at full throttle → pitch rate ~276 °/s → loop, crash. |
| 3 | 6 Dec | 2.4 s | 4.0 m | 5.8 m/s | Headwind. **No** elevator input at full throttle, still pitched up (~254 °/s) → loop, crashed inverted. Motor ran ~12 s after the impact until disarm. |
| 4 | 7 Dec | **10.9 s** | 3.1 m | 8.2 m/s | Stab OFF, ~64 % throttle. Climbed with the nose 20–40° up the whole time, down-elevator pulses did not hold it level, roll drifted left to −80° → crash. 25 m from the launch point, GPS path 52 m. |
| 5 | 7 Dec | 1.4 s | 0.4 m | 7.9 m/s | Stab **ON**, ~60 % throttle. The pitch PID wound up while the plane was held nose-up before the throw (elevator −430 = strong down) → nose dropped at the throw, crash. |

Interpretation (hypotheses, to be checked by the team): the plane has a strong
pitch-up tendency at full throttle (flight 3 without input) – possible causes are the
centre of gravity too far back, too much thrust / motor up-thrust, or elevator trim.
Flight 4 shows the pitch-up also at ~64 % throttle. Flight 1 was most likely a launch
with the nose down. Flight 5: the stabilisation worked as programmed, but its I term
already built up in the hand – it should only integrate once the plane is airborne
(possible improvement, not done before the submission). The comparison "stab ON vs
OFF" has only ~2 s of stab-ON data, so it is not meaningful. The attitude shown right
after a crash is not reliable (the filter needs ~2 s to settle after violent motion).

### Open questions / risks

- **No controlled flight** (see "Flight results"). For a possible later continuation:
  move the centre of gravity forward, check motor thrust line and elevator trim, reset
  the stabiliser's I term until the throw is detected (unit-tested change in
  `lib/control`), then retry stab ON.
- **Safety:** after a crash disarm **immediately** – in flight 3 the motor kept running
  for ~12 s on the ground.

- Unknown whether the Nano's USB 5 V reaches the VIN pin (and with it the servos) when
  only USB is plugged in. Until clarified: with part C wired, always battery first, then
  USB (documented in `bench-tests.md`).
- PULSAR A-15 throttle range: factory default works (F3: arms on 1000 us, starts at
  10 % = 1100 us). No calibration needed so far.
- Fixed in stage 3: the flagship no longer waits for a serial monitor at boot.
- **IMU MISSING once after an upload** (29 Nov, start #23). Stage 4 adds I2C bus clear
  and retries; if it ever happens on battery power alone, check the Qwiic cable. Without
  IMU the plane flies manually only (`stab NO IMU`).
- **Stabilisation gains are untested estimates** (ADR-015). First switch-on only at
  safe height, button ready.
- **GPS fix never seen yet** (indoors only, rain). The GPS sends data (`msg` rises).
  First outdoor fix on the flight day; without fix the flight data lacks speed /
  distance only.
- I2C scan shows an extra `0x7E unknown device` on Miloh's setup (since 28 Nov). Miloh:
  artefact of his VM setup, ignore. Watch it if a sensor ever misbehaves.
- 3D-printed part: the **housing** for all electronics, motor mounted at its front;
  the Nano sits directly in the housing (range test v1 was done like that).
- **Weight (resolved, ADR-017):** housing with electronics and battery 221.90 g
  (29 Nov), complete plane **261 g** during the build (not final). Above 250 g →
  Miloh took out the required **liability insurance** and signed the **SMV code of
  good practice**. Final take-off weight: weigh on the flight day (P1).

## Firmware stages (overview)

| Stage | Content | Status |
|---|---|---|
| 0 | Bring-up: banner, LED, I2C scan, joystick readout | **done** – G1, F1 passed on hardware |
| 1 | Servo + ESC outputs on the flagship (local test pattern) | **done** – F2, F3 passed on hardware |
| 2 | Radio link ground → flagship, failsafe, link statistics | L1 passed, range test v1 done (~75 m reliable) |
| 3 | Sensors: attitude, altitude, GPS; telemetry to the ground | S1 passed indoors (attitude, yaw, trim, baro, GPS sends); GPS fix outdoors open |
| 4 | Stabilisation (PID), on/off from the ground | S2 passed on the bench; gains untested in flight |
| 5 | Telemetry logging to CSV on the laptop, plots | logging done; analysis tool with graphs done (tested with synthetic data only); no flash backup log (ADR-016) |

## Session log

| Date | Who | What |
|---|---|---|
| 21 Nov 2026 | Claude (claude.ai) | Scaffold created, tests and compile verified (see above) |
| 21 Nov 2026 | Claude (claude.ai) | No 3D printing (ADR-009), Linux dev setup with udev rules |
| 22 Nov 2026 | Claude Code + Miloh | G1/F1 passed, exact hole plan, `.gitignore`, platform pinned to 6.13.0, stage 1 started |
| 28 Nov 2026 | Claude Code + Miloh | F2 and F3 passed, motor direction reversed; stage 2 written (untested on hardware) |
| 29 Nov 2026 | Claude Code + Miloh | L1 passed (radio link, arm/kill, stab toggle, failsafe, interlock) |
| 29 Nov 2026 | Claude Code | Range-test support (telemetry v2, marks, summary tool, L2 procedure) |
| 29 Nov 2026 | Claude Code + Miloh + Ben | Range test v1 on the field, protocol filled in (draft observations) |
| 29 Nov 2026 | Claude Code + Miloh | Range test place/weather, ADR-012 (3D printing back), ADR-013 (no long range, 50 m radius) |
| 29 Nov 2026 | Claude Code | Stage 3 written: sensors, attitude filter, altitude, GPS, telemetry v3, flight log (untested on hardware) |
| 29 Nov 2026 | Claude Code + Miloh | S1 partly passed (attitude signs, trim, drift, baro); trim set, GPS `msg` counter; IMU MISSING after upload |
| 29 Nov 2026 | Claude Code | Stage 4 written: angle-mode stabilisation (PID), robust sensor init, S2 + P1, ADR-015 (untested on hardware) |
| 29 Nov 2026 | Claude Code + Miloh | S1 yaw passed, S2 passed; rudder and elevator sticks inverted on the ground station; ADR-016 (no flash backup log) |
| 1 Dec 2026 | Claude Code + Miloh | Plane built; surface directions wrong → both servos reversed in the flight firmware, re-check from behind passed |
| 3 Dec 2026 | Claude Code | Documentation consistency pass (status, dates, test results) |
| 3 Dec 2026 | Claude Code + Miloh | Weight 261 g, insurance + SMV code of good practice (ADR-017); analysis output in German; German flight-day guide `docs/flugtag-anleitung.md` |
| 3 Dec 2026 | Claude Code | New schedule (flights 5 Dec, print 6 Dec, submission 10 Dec); stage 5 flight analysis tool with tests; P1 extended (laptop sleep, roles, hands-off phases, analysis) |
| 5–6 Dec 2026 | Miloh + Ben, Claude Code | Flights 1–3 flown (all crashed); analysis of several logs together (`flight_analysis_all.py`), air time from throw to rest, results documented |
| 7 Dec 2026 | Miloh + Ben, Claude Code | Flights 4 (10.9 s, stab off) and 5 (stab on) flown, both crashed; documentation printed; results documented, combined analysis on GitHub Pages (ADR-018) |
