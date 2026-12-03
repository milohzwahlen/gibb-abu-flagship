# Hardware

All parts are bought and on hand (status 21 Nov 2026). Nothing is soldered; everything
is plugged together.

## Flagship (airborne)

| Part | Qty | Role | Key facts |
|---|---|---|---|
| Arduino Nano ESP32 with headers (ABX00083) | 1 | Flight computer + radio | ESP32-S3, 240 MHz, 512 KB SRAM, 8 MB PSRAM, 16 MB flash, Wi-Fi/BLE (used for ESP-NOW). **3.3 V logic.** VIN accepts 5–18 V (Arduino recommends 6–21 V). |
| Pichler PULSAR Shocky Pro Power Set | 1 | Drive | Motor 2204 / 1800 kV (2S LiPo), ESC PULSAR A-15 (15 A cont., 25 A peak), **BEC 5 V / 2 A**, XT30. Plug & play. For models 150–250 g, > 400 g static thrust. |
| Propeller 8×4.3 (GWS slow fly) | 1 + 2 spare | Propeller | |
| LiPo LemonRC XT 350 mAh 2S 35C | 3 (+1 from the set, if included) | Flight battery | 7.4 V nominal (8.4 V full, never below 6.6 V under load), XT30 power plug, JST-XH balance plug. |
| WaveShare micro servo SG90 | 2 + 1 spare | Elevator, rudder | 9 g, 4.8–6 V, standard 3-pin servo plug (brown = GND, red = +5 V, orange = signal). ~25 cm cable. |
| SparkFun 6DoF IMU LSM6DSV16X (Qwiic) | 1 | Gyro + accelerometer | I2C address **0x6B**, 3.3 V, on-chip sensor fusion (SFLP). |
| SparkFun pressure sensor BMP581 (Qwiic) | 1 | Altitude | I2C address **0x47**, 3.3 V. |
| SparkFun GPS SAM-M8Q (Qwiic) | 1 | Ground speed, position, distance | I2C address **0x42**, 3.3 V, integrated patch antenna (mount antenna facing up). |
| Mini breadboard 170 contacts | 1 | Wiring board in the fuselage | 17 columns, rows a–e and f–j, **no power rails**. |
| Stahldraht 1 mm (stainless) | 8 m | Pushrods | Ends bent as Z-bends. |

## Ground station

| Part | Qty | Role | Key facts |
|---|---|---|---|
| Arduino Nano ESP32 with headers | 1 | Transmitter + telemetry receiver | Powered by USB from the laptop. |
| XY joystick module | 2 | Sticks | Two potentiometers + push button. Pins: GND, +5V, VRx, VRy, SW. **Power it from 3V3** (label says 5 V – ignore it, see `wiring.md`). Button has no pull-up → use `INPUT_PULLUP`. |
| Breadboard half size, 400 contacts | 1 | Wiring board | With + / − power rails on both sides. |

## Shared / tools

| Part | Qty | Role |
|---|---|---|
| SparkFun Qwiic cable kit | 1 | Qwiic cables incl. *breadboard jumper* (flagship) and *female jumper* |
| Dupont jumpers 30 cm M/M, M/F | 40 each | Breadboard wiring |
| Pin header 2.54 mm, long pins | 1 | Spare (not needed in the current wiring) |
| USB-C data cable | 2 | Programming + telemetry |
| SkyRC e430 charger | 1 | Charges via the balance plug (2–4S) |
| LiPo safe bag, LiPo checker 1–8S | 1 each | Safe charging, voltage check before/after each flight |
| Precision scale 0.01 g / 500 g | 1 | Mass of every part and every variant (goal: aerodynamics) |

## Power budget (flagship)

| Consumer | Typical | Peak |
|---|---|---|
| Nano ESP32 incl. radio | ~100 mA | ~350 mA (TX bursts) |
| 2× SG90 | ~20 mA idle | ~700 mA (both stalling) |
| Sensors (IMU, baro, GPS) | ~30 mA | ~40 mA |
| **Total from BEC (5 V / 2 A)** | | **≈ 1.1 A** → OK |

## Weight budget (flagship)

| Group | Mass |
|---|---|
| Electronics + drive + battery (parts list) | ≈ 122 g |
| **Measured 29 Nov 2026:** 3D-printed housing with all electronics (**battery included**, Miloh 29 Nov) | **221.90 g** |
| Airframe (balsa, 3D prints, pushrods, glue) target | 90–110 g |
| Take-off weight target (original) | ≈ 210–230 g (< 250 g) |
| **Measured during the build (Dec 2026):** complete plane, not yet final | **261 g** |

The 250 g limit could not be kept: the team took out the required liability insurance
and signed the SMV code of good practice (ADR-017). Final take-off weight: weigh before
the flights (P1) and note it here.

Wing 70 × 15 cm = 10.5 dm² → wing loading at 261 g ≈ 25 g/dm² (planned ≈ 21 g/dm²;
still fine for a hand-launched trainer, it flies a little faster).

## Known risks to verify on the bench

1. Nano ESP32 runs stable on 5 V at VIN (lower edge of the spec) while servos move.
   Fallback without soldering: feed VIN from the battery balance plug (7.4 V) via two
   jumpers (outer pins of the JST-XH plug = full pack voltage). See `bench-tests.md`.
2. SG90 servos and the ESC accept the 3.3 V control signal (normally yes).
