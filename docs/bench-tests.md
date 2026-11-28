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

## Part C wiring (needed for F2 and F3)

Prerequisite: F1 passed, flagship Nano + Qwiic chain wired (hole plan #1–7).

1. **Upload stage 1 first**, while only USB is connected (before ESC and servos are
   plugged in): `pio run -e flight -t upload`. Then unplug USB.
2. Everything unplugged (no USB, no battery). **Propeller off.**
3. Plug part C as in `wiring.md`, flagship hole plan #8–16:
   - ESC servo plug: signal (white/orange) → h11 (D2), red → b17, black/brown → g17
   - Elevator servo: orange → h10 (D3), red → c17, brown → h17
   - Rudder servo: orange → h9 (D4), red → d17, brown → i17
4. Check: nothing in column 12 (**VBUS**), nothing in column 16, red wires
   only in column 17 rows a–e, black/brown only in column 17 rows f–j.
5. Servo horns may be on, **pushrods not connected** (the sweep uses the full travel).
6. Check the LiPo with the LiPo checker: at least 7.4 V.

**Power order from now on** (as long as part C is wired):
*connect battery first, then USB · unplug USB first, then battery.*
Reason: the servos must get their power from the ESC's BEC, not via the Nano from the
laptop's USB port.

## F2 – Flagship: servos on BEC power, Nano stays stable at 5 V on VIN

Checks three things: the servos accept the 3.3 V signal, the BEC can power Nano +
servos, and the Nano does **not restart** when the servos draw current (ADR-005).

**Firmware:** stage 1 (`pio run -e flight -t upload`).

**Procedure and expected result:**

*Part A – with USB (watch the monitor)*
1. Connect the battery to the ESC (XT30). Expected: the ESC beeps a few times; the Nano's
   LED blinks **fast** for 3 s, then **slowly**; both servos move to the centre, then
   after 3 s start sweeping slowly in **opposite** directions (one full sweep = 4 s).
2. Plug USB, run `pio device monitor`. Press `r` (reset counters). Twice per second:
   ```
   start #0 (brownouts 0) | up    42 s | elev  +500 1750 us | rud  -500 1250 us | motor off     0% 1000 us
   ```
   `elev` runs −1000 … +1000 (1000 … 2000 us), `rud` the opposite. `motor` stays
   `off 0% 1000 us`.
3. Press `c`: both servos stop in the centre (1500 us). Press `s`: sweep again.
4. While sweeping, gently brake one servo horn with your fingers for 2 s (more current).
   `up` keeps counting, `start #` and `brownouts` do not change.

*Part B – battery only (the real test: no USB helping with power)*
5. Unplug USB (battery stays connected). Servos keep sweeping, LED blinks slowly.
6. Let it run for **2 minutes** and watch the LED and the servos. A restart looks like:
   LED blinks fast for 3 s **and** both servos stop in the centre for 3 s.
7. Plug USB back in, open the monitor. `brownouts` must still be **0**.
   (If `start #` went up by exactly 1, plugging the USB cable may have restarted the
   board – fine, as long as no fast blink was seen in step 6.)

**Pass:** servos follow the sweep smoothly, no restart in step 6, `brownouts 0`.

**If it fails:**
- No LED at all on battery → BEC does not reach the Nano: ESC red in b17, black in g17,
  jumpers a15 (VIN) → a17 and a14 (GND) → f17.
- Monitor shows changing `us` values but a servo does not move → its orange wire is not
  in h10 / h9, or its red/brown are not in column 17.
- Servo shakes or buzzes at the ends of the sweep → note it (end stop reached); travel
  will be limited later. Buzzing in the centre → note it and tell Claude Code.
- Servos move jerkily **and** the LED blinks fast again / `brownouts` > 0 → the Nano
  restarts because 5 V is too little. **Stop**, write down what you saw and tell Claude
  Code. Fallback: `hardware.md` "Known risks" (VIN from the balance plug).

## F3 – Flagship: ESC arming and throttle response (**propeller off**)

**Prerequisite:** F2 passed. **Propeller off.** Motor fixed to the table (tape or clamp)
so it cannot jump around; nothing near the motor.
**Firmware:** stage 1. Keys work without Enter.

**Procedure and expected result:**
1. Battery to ESC, then USB, then `pio device monitor`. When the battery was connected,
   the ESC beeped and ended with a beep that means "armed" (it has seen 1000 us = zero
   throttle). Write down the beep pattern.
2. Press `1` (not armed yet) → nothing happens, `motor off 0%`.
3. Press `a` → `> motor ARMED`, LED stays **on**, `motor ARMED 0% 1000 us`. Motor still.
4. Press `1` → `10% 1100 us`, motor turns slowly. (If it does not start at 10 %, press
   `2` – some ESCs need a bit more to start.)
5. Press `2`, then `3` → `20% 1200 us`, `30% 1300 us`, clearly faster.
6. Press **space** → `> motor STOPPED`, motor stops immediately, LED blinks again.
7. *Timeout:* `a`, `1`, then don't touch anything → after **15 s** the motor stops by
   itself (`> motor STOPPED` is not printed, but the status shows `off`).
8. *Cable pulled (failsafe preview):* `a`, `2`, then unplug USB → motor stops after at
   most 15 s.
9. Look at the shaft direction and write it down (seen from the front of the plane).

**Pass:** motor runs only after `a`, follows 1/2/3, stops on space, after 15 s and after
unplugging USB.

**If it fails:**
- ESC beeps continuously / never gives the "armed" beep → it does not see a valid zero
  signal: ESC signal wire in h11 (D2)? Write down the beep pattern and tell Claude Code
  (the ESC might need a throttle calibration – **do not** try that alone).
- Motor stutters at 10 % → normal near the start threshold, use `2`.
- Motor turns the wrong way → fine for now, note it. It is fixed by swapping any two of
  the three motor–ESC wires (plugs, no soldering) before the propeller goes on.
- The Nano restarts when the motor starts (`start #` goes up) → note it, tell Claude Code.

## Planned tests (written when the firmware stage exists)

| ID | Test | Firmware stage |
|---|---|---|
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
| 28 Nov 2026 | F2 part A (USB) | **passed** | ESC beeps "dö dö dö döööö" on battery connect; both servos sweep 1000–2000 us in opposite directions, `c`/`s` work, `start #0 (brownouts 0)` over ~95 s of logged sweep. Tested by Miloh. |
| 28 Nov 2026 | F2 part B (battery only) | **passed** | ~2 min on battery only, no fast blink seen; after plugging USB the first status line shows `up 119 s`, `start #0 (brownouts 0)` → no restart. Tested by Miloh. |
| 28 Nov 2026 | F3 | **passed** | Arming, throttle 10/20/30 %, stop on space, 15 s timeout and USB-pull stop all as described. Motor first turned clockwise seen from the front; two motor–ESC wires swapped → now **counter-clockwise seen from the front** (correct for a tractor propeller). Tested by Miloh. |
