# Progress and handover

Living status of the project. **Update at the end of every work session.** The next
session (human or Claude) starts by reading this file.

## Status – 3 Dec 2026

Firmware complete for the flight day (stages 0–4). On real hardware: G1, F1, F2, F3,
L1, range test v1 (L2), S1 (except GPS fix outside, arming reset, ground flight log)
and S2 passed; the plane is built and all control surface directions (manual and
stabilised) are correct (1 Dec). **Not yet verified:** first flight, GPS fix outdoors,
stabilisation gains in flight, final take-off weight. No flight results are recorded
in this repository yet.

### Done

- Hardware complete (see `hardware.md`).
- Architecture decided (`decisions.md` ADR-001 … ADR-016).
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

1. Range test v1 done (29 Nov): control < 10 % loss up to 75 m (line of sight), 50 m
   in every situation, limit 119 m. **No further range tests, no long-range mode**
   (ADR-013): flights stay within 50 m. Still to write in `range-tests.md`: the
   interference source texts and the conclusion in the students' own words.
2. S2 passed (29 Nov) with both sticks inverted on the ground station. Build-in check
   (1 Dec): both surfaces moved the wrong way → `kReverseElevator` and `kReverseRudder`
   set to `true`, re-checked from behind: **all 8 directions correct** (Miloh).
   Before the first flight: weigh, centre of gravity, trim with the fuselage level, P1.
   Analysis note: `lat`/`lon` are only valid with `gps_fix` 1.
3. Re-check the trim once the housing sits in the fuselage (S1 step 1).
4. Flight day (planned 1 Dec, after the rain): **P1** checklist and flight programme
   (flights 1–2 stab off, 3 switch-on at height, 4–5 stab on). GPS fix and S1 steps
   7–9 get checked there.
5. Stage 5 (3 Dec): `tools/flight_analysis.py` written and tested with a synthetic log
   (**not yet with a real flight log**). After the flights: run it on the day's log,
   use `report.md` and the SVG graphs in the documentation. No backup log in the
   flagship's flash (ADR-016).
6. Schedule: test flights **5 Dec**, print order **6 Dec**, submission incl. video
   **10 Dec, 10:30**.

### Open questions / risks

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
- **Weight:** housing with electronics **and battery** = **221.90 g** (Miloh, 29 Nov).
  That leaves **28 g** for wing, tail and fuselage – very tight (a 70 × 15 cm wing from
  1.5 mm balsa alone is roughly 20–25 g). The 250 g limit is not about flying (hand
  launch is fine) but legal: above 250 g a liability insurance is required (CLAUDE.md
  constraint 7). To clarify **before the first flight**: weigh the finished plane; if
  > 250 g, check whether the (family's) private liability insurance covers model
  aircraft > 250 g.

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
| 3 Dec 2026 | Claude Code | New schedule (flights 5 Dec, print 6 Dec, submission 10 Dec); stage 5 flight analysis tool with tests; P1 extended (laptop sleep, roles, hands-off phases, analysis) |
