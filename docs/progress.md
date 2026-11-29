# Progress and handover

Living status of the project. **Update at the end of every work session.** The next
session (human or Claude) starts by reading this file.

## Status – 29 Nov 2026

Stages 0 and 1 work on real hardware (G1, F1, F2, F3 passed). Stage 2 (radio link,
failsafe, link statistics) passed bench test L1 on 29 Nov 2026.

### Done

- Hardware complete (see `hardware.md`).
- Architecture decided (`decisions.md` ADR-001 … ADR-014).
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
  **Untested on hardware.**
- Stage-3 firmware (ADR-014): IMU / barometer / GPS drivers (`src/flight/sensors.*`),
  complementary filter + gyro bias (`lib/control/attitude.*`), barometric altitude,
  GPS distance and home (`lib/control/navigation.*`), telemetry v3, 10 Hz `T,` flight
  log lines on the ground station, no serial wait at boot (faster restart). Bench test
  S1 written. **S1 partly passed (29 Nov, indoors):** attitude signs, trim, drift,
  barometer work on hardware. GPS fix, yaw sign, arming reset and ground flight log
  still untested.
- After S1 (29 Nov): trim roll 0.9° / pitch 0.6° set (housing on desk, re-check in the
  fuselage), GPS message counter `msg` in the status line. **Untested on hardware.**

### Verified

| What | How | Result |
|---|---|---|
| Unit tests (76) | `pio test -e native` | all passing |
| Flight + ground firmware compile | `pio run` with espressif32 6.13.0 | both SUCCESS; flash ~10 %, RAM ~10 % |
| **G1** ground station: joysticks + buttons | real hardware, Miloh, 22 Nov 2026 | **passed** – all axes −1000 … +1000, 0 at rest, both buttons |
| **F1** flagship: board + I2C sensors | real hardware, Miloh, 22 Nov 2026 | **passed** – 0x42, 0x47, 0x6B found |
| **F2** servos on BEC power, Nano stable at 5 V VIN | real hardware, Miloh, 28 Nov 2026 | **passed** – with USB and 2 min battery only, brownouts 0 |
| **F3** ESC arming + throttle, propeller off | real hardware, Miloh, 28 Nov 2026 | **passed** – motor reversed (2 wires swapped), now CCW seen from front |
| **L1** radio link, arm/kill, failsafe | real hardware, Miloh, 29 Nov 2026 | **passed** – RSSI −25 … −51 dBm at 1 m, loss 0–1/s, failsafe and interlock work |
| **S1** sensors (steps 1–3, 5, 6) | real hardware indoors, Miloh, 29 Nov 2026 | **passed** – pitch/roll signs correct, `kImuAxes` default kept, no drift in 5 min, baro reacts to 20 cm |
| **L2** range test v1 (5 tests × 6 stations) | field, Miloh + Ben, 29 Nov 2026 | done – control < 10 % loss up to 75 m (T1), telemetry lost from ~100 m; `range-tests.md` |

### Next steps

1. Range test v1 done (29 Nov): control < 10 % loss up to 75 m (line of sight), 50 m
   in every situation, limit 119 m. **No further range tests, no long-range mode**
   (ADR-013): flights stay within 50 m. Still to write in `range-tests.md`: the
   interference source texts and the conclusion in the students' own words.
2. Stage 3: S1 steps 1–3, 5, 6 passed. Flash the flagship again (trim + `msg`
   counter), then the rest of **S1**: step 4 (yaw sign), step 7 GPS fix **outside**,
   step 8 (arming resets alt/home), step 9 (`T,` lines on the ground station). Re-check
   the trim once the housing sits in the fuselage.
3. Stage 4: stabilisation (PID) on/off from the ground.

### Open questions / risks

- Unknown whether the Nano's USB 5 V reaches the VIN pin (and with it the servos) when
  only USB is plugged in. Until clarified: with part C wired, always battery first, then
  USB (documented in `bench-tests.md`).
- PULSAR A-15 throttle range: factory default works (F3: arms on 1000 us, starts at
  10 % = 1100 us). No calibration needed so far.
- Flagship boot waits up to 2 s for a serial monitor before starting the radio. After
  an in-flight restart (brownout) this adds 2 s of failsafe. Consider starting the radio
  first / not waiting without USB (seen in L1 step 8: ~8 s `LOST` incl. 3 s battery off).
- I2C scan shows an extra `0x7E unknown device` on Miloh's setup (since 28 Nov). Miloh:
  artefact of his VM setup, ignore. Watch it if a sensor ever misbehaves.
- 3D-printed part: the **housing** for all electronics, motor mounted at its front;
  the Nano sits directly in the housing (range test v1 was done like that).
- **Weight:** housing with electronics = **221.90 g** (Miloh, 29 Nov). Plus the balsa
  airframe the take-off weight will very likely be **above 250 g**. The 250 g limit is
  not about flying (hand launch is fine) but legal: above 250 g a liability insurance
  is required (CLAUDE.md constraint 7). To clarify: does 221.90 g include the battery?
  Does an existing liability insurance cover model aircraft > 250 g?

## Firmware stages (overview)

| Stage | Content | Status |
|---|---|---|
| 0 | Bring-up: banner, LED, I2C scan, joystick readout | **done** – G1, F1 passed on hardware |
| 1 | Servo + ESC outputs on the flagship (local test pattern) | **done** – F2, F3 passed on hardware |
| 2 | Radio link ground → flagship, failsafe, link statistics | L1 passed, range test v1 done (~75 m reliable) |
| 3 | Sensors: attitude, altitude, GPS; telemetry to the ground | code ready, unit tested, **untested on hardware** |
| 4 | Stabilisation (PID), on/off from the ground | planned |
| 5 | Telemetry logging to CSV on the laptop, plots | planned |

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
