# Bench tests

Hardware tests on the table, in the order they must be passed. Each test lists what to
wire, what to upload, what you should see, and what to do if it fails.

**Always:** propeller **off**. Wire with power **off** (no USB, no battery). Record the
result and date in the table at the end.

---

## G1 – Ground station: board and joysticks

**Wiring:** ground station complete as in `wiring.md` (Nano, both joysticks).
**Upload:** `pio run -e ground -t upload` (Nano of the ground station connected).
**Monitor:** `pio device monitor`

**Procedure and expected result:**
1. After reset, *do not touch the sticks* for 1 second. The monitor shows
   `Calibrating stick centres...` and a centre value per axis, typically 1700–2300.
2. Then 10 lines per second like
   `rudder 2010 ->     0 | elevator 1987 ->     0 | throttle ... | stab - | arm -`
3. Move joystick 1 left/right → `rudder` changes from about −1000 to +1000.
4. Move joystick 1 up/down → `elevator` changes.
5. Move joystick 2 up/down → `throttle` changes.
6. Press each stick down → `stab PRESSED` / `arm PRESSED` while pressed.

**If it fails:**
- A value is stuck at 0 or 4095 → that VRx/VRy wire is in the wrong strip or loose.
- All values stuck → joystick power: is "+5V" on the + rail and the rail on **3V3**?
- Direction reversed (e.g. up gives −1000) → fine for now, note it; it is fixed with
  `inverted = true` in the calibration later.
- Button always PRESSED → SW wire on a GND strip by mistake.

## F1 – Flagship: board and sensors (USB power only)

**Wiring:** only the Nano and the Qwiic chain (flagship hole plan #2–7 in `wiring.md`). ESC, servos
and battery **not** connected.
**Upload:** `pio run -e flight -t upload` (Nano of the flagship connected).

**Expected result:**
1. Banner `=== Flagship flight firmware - stage 0 (bring-up) ===` with CPU 240 MHz.
   PSRAM shows about 8 MB or 0 (0 only means PSRAM is not enabled in the build yet – fine for now).
2. Built-in LED blinks once per second.
3. Every 2 seconds:
   ```
   I2C scan:
     0x42  GPS (SAM-M8Q)        found
     0x47  Barometer (BMP581)   found
     0x6B  IMU (LSM6DSV16X)     found
   ```

**If it fails:**
- All `MISSING` → check the breadboard jumper colours: blue = A4, yellow = A5,
  red = 3V3, black = GND. Swapped SDA/SCL is the most common mistake.
- One sensor `MISSING` → reseat its Qwiic cables (they must click in).
- An `unknown device` appears → note the address and tell Claude Code.

## Planned tests (written when the firmware stage exists)

| ID | Test | Firmware stage |
|---|---|---|
| F2 | Servos + ESC on BEC power, Nano stays stable at 5 V VIN (no resets while servos move) | stage 1 |
| F3 | ESC arming and throttle response, **propeller off** | stage 1 |
| L1 | Radio link: sticks move the servos, failsafe when the ground station is switched off | stage 2 |
| L2 | Range test on the ground (≥ 5 measurements) | stage 2 |
| S1 | Sensor readout: attitude, altitude, GPS fix outdoors | stage 3 |
| S2 | Stabilisation on the bench: tilt the plane by hand, surfaces counter-steer | stage 4 |
| P1 | Preflight checklist | before first flight |

## Results

| Date | Test | Result | Notes |
|---|---|---|---|
| 22 Nov 2026 | G1 | **passed** | All 4 axes about −1000 … +1000, 0 at rest; both buttons show `PRESSED`. Tested by Miloh. |
| 22 Nov 2026 | F1 | **passed** | 0x42 (GPS), 0x47 (baro), 0x6B (IMU) all `found`. USB power only. Tested by Miloh. |
