# Progress and handover

Living status of the project. **Update at the end of every work session.** The next
session (human or Claude) starts by reading this file.

## Status – 21 Nov 2026

All parts have arrived. Repository scaffold is created.

### Done

- Hardware complete (see `hardware.md`).
- Architecture decided (`decisions.md` ADR-001 … ADR-009).
- Repository scaffold: `CLAUDE.md`, documentation, PlatformIO project with environments
  `flight`, `ground`, `native`.
- `lib/protocol`: packet format with CRC-16 and sequence numbers. 7 unit tests.
- `lib/control`: stick mapping, pulse conversion, incremental throttle, link watchdog,
  PID. 19 unit tests.
- Stage-0 bring-up firmware for both boards (serial banner, LED, I2C scan / joystick
  readout).

### Verified

| What | How | Result |
|---|---|---|
| Unit tests (26) | g++ 13 + Unity, `-Wall -Wextra -Werror` | all passing |
| Flight + ground firmware compile | arduino-cli, ESP32 Arduino core 2.0.17, board `nano_nora`, both pin-numbering modes | compile, no warnings in project code; flash use ~9 %, RAM ~9 % |
| PlatformIO build (`pio run`) | – | **not yet verified** (first CI run on GitHub will verify) |
| Anything on real hardware | – | **not yet tested** |

### Next steps

1. Create GitHub repo `gibb-abu-flagship`, push, check CI is green (`dev-setup.md` §1).
2. Set up CLion + PlatformIO + Claude Code (`dev-setup.md`).
3. Wire the ground station and run bench test **G1**.
4. Wire the flagship sensors and run bench test **F1**.
5. Report results → Claude Code updates this file and starts stage 1
   (servo + ESC outputs).

### Open questions / risks

- Does the Nano run stable on 5 V at VIN with servos moving? (bench test F2)
- Do SG90 and ESC accept the 3.3 V signal? (bench test F2/F3)
- After the first successful PlatformIO build: pin the exact `espressif32` version in
  `platformio.ini`.
- No 3D printing any more (ADR-009): the VA goal "Modellieren und 3D-Druck" must be
  adapted together with the ABU teacher.

## Firmware stages (overview)

| Stage | Content | Status |
|---|---|---|
| 0 | Bring-up: banner, LED, I2C scan, joystick readout | code ready, untested on hardware |
| 1 | Servo + ESC outputs on the flagship (local test pattern) | planned |
| 2 | Radio link ground → flagship, failsafe, link statistics | planned |
| 3 | Sensors: attitude, altitude, GPS; telemetry to the ground | planned |
| 4 | Stabilisation (PID), on/off from the ground | planned |
| 5 | Telemetry logging to CSV on the laptop, plots | planned |

## Session log

| Date | Who | What |
|---|---|---|
| 21 Nov 2026 | Claude (claude.ai) | Scaffold created, tests and compile verified (see above) |
| 21 Nov 2026 | Claude (claude.ai) | No 3D printing (ADR-009), Linux dev setup with udev rules |
