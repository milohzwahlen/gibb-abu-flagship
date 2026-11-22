# Progress and handover

Living status of the project. **Update at the end of every work session.** The next
session (human or Claude) starts by reading this file.

## Status – 22 Nov 2026

Ground station and flagship sensors work on real hardware (G1, F1 passed). Build
toolchain pinned. Stage-1 firmware (servo + ESC outputs) is written and unit tested,
**not yet tested on hardware** – next is wiring part C and bench tests F2/F3.

### Done

- Hardware complete (see `hardware.md`).
- Architecture decided (`decisions.md` ADR-001 … ADR-009).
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
  written (`bench-tests.md`).

### Verified

| What | How | Result |
|---|---|---|
| Unit tests (38) | `pio test -e native` | all passing |
| Flight + ground firmware compile | `pio run` with espressif32 6.13.0 | both SUCCESS; flash ~10 %, RAM ~10 % |
| **G1** ground station: joysticks + buttons | real hardware, Miloh, 22 Nov 2026 | **passed** – all axes −1000 … +1000, 0 at rest, both buttons |
| **F1** flagship: board + I2C sensors | real hardware, Miloh, 22 Nov 2026 | **passed** – 0x42, 0x47, 0x6B found |
| Stage 1 on hardware (servos, ESC, BEC power) | – | **not yet tested** (part C not wired yet) |

### Next steps

1. Upload stage-1 firmware (USB only), then wire part C of the flagship (ESC, both
   servos) – `bench-tests.md` "Part C wiring". **Propeller off.**
2. Run bench test **F2** (servos on BEC power, Nano stable), then **F3** (ESC arming +
   throttle, propeller off).
3. Report results → Claude Code updates this file and starts stage 2 (radio link).

### Open questions / risks

- Does the Nano run stable on 5 V at VIN with servos moving? (bench test F2)
- Do SG90 and ESC accept the 3.3 V signal? (bench test F2/F3)
- Unknown whether the Nano's USB 5 V reaches the VIN pin (and with it the servos) when
  only USB is plugged in. Until clarified: with part C wired, always battery first, then
  USB (documented in `bench-tests.md`).
- PULSAR A-15 throttle range is assumed to be 1000–2000 us (factory default). If F3
  shows it does not arm or start, a throttle calibration may be needed.
- There is **no CI workflow** in the repository (no `.github/workflows/`), although the
  21 Nov notes mention one. Either add one or drop the claim – decide in a later session.
- No 3D printing any more (ADR-009): the VA goal "Modellieren und 3D-Druck" must be
  adapted together with the ABU teacher.

## Firmware stages (overview)

| Stage | Content | Status |
|---|---|---|
| 0 | Bring-up: banner, LED, I2C scan, joystick readout | **done** – G1, F1 passed on hardware |
| 1 | Servo + ESC outputs on the flagship (local test pattern) | code ready, unit tested, **untested on hardware** |
| 2 | Radio link ground → flagship, failsafe, link statistics | planned |
| 3 | Sensors: attitude, altitude, GPS; telemetry to the ground | planned |
| 4 | Stabilisation (PID), on/off from the ground | planned |
| 5 | Telemetry logging to CSV on the laptop, plots | planned |

## Session log

| Date | Who | What |
|---|---|---|
| 21 Nov 2026 | Claude (claude.ai) | Scaffold created, tests and compile verified (see above) |
| 21 Nov 2026 | Claude (claude.ai) | No 3D printing (ADR-009), Linux dev setup with udev rules |
| 22 Nov 2026 | Claude Code + Miloh | G1/F1 passed, exact hole plan, `.gitignore`, platform pinned to 6.13.0, stage 1 started |
