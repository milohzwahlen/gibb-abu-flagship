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

## L1 – Radio link: sticks move the servos, failsafe (**propeller off**)

**Prerequisite:** G1, F2, F3 passed. Flagship fully wired (part C), **propeller off**,
motor taped to the table. Servo horns on, pushrods not connected.

**Upload (one board at a time on USB, so the right board gets the right firmware):**
1. Flagship: connect the **battery first**, then USB → `pio run -e flight -t upload`.
   Then unplug USB (battery stays). The flagship LED now blinks **fast** = failsafe,
   because there is no ground station yet. Servos stay in the centre, motor off.
2. Ground station: plug USB → `pio run -e ground -t upload`, then `pio device monitor`.
   **Do not touch the sticks** for the first second (centre calibration).

**Procedure and expected result** (boards about 1 m apart):
1. Monitor shows `radio: ESP-NOW ready on channel 1, my MAC ...`, then once per second
   a CSV line (the header is repeated every 30 lines):
   ```
   time_s,link,ctrl_rssi_dbm,ctrl_lost,tlm_rssi_dbm,tlm_rx,tlm_lost,armed,stab,cmd_elev,...
   12,OK,-38,0,-40,10,0,0,0,0,0,0,0,0,0,0,0
   ```
   - `link OK`, `ctrl_rssi_dbm` and `tlm_rssi_dbm` about −30 … −60, `tlm_rx` 10,
     `ctrl_lost` and `tlm_lost` 0 (1–2 now and then is fine).
   - Flagship LED blinks **slowly** = link OK, motor off. Ground LED is **on**.
2. Move joystick 1: the servos follow. `cmd_elev`/`cmd_rud` (sent) and
   `out_elev`/`out_rud` (what the flagship really outputs) show the same values.
   Write down: stick right → rudder servo turns which way? Stick up → elevator servo?
3. *Disarmed throttle:* push joystick 2 up. `cmd_thr` stays **0**, motor does not move.
4. *Arm:* press joystick 2 down → `> ARMED`, `armed 1`, `motor_enabled 1`, flagship LED
   **on**. Push joystick 2 up for a moment → `cmd_thr` rises, motor starts. Release the
   stick → throttle **stays**. Pull it down → throttle goes back to 0.
5. *Kill:* throttle at about 200, press joystick 2 → `> DISARMED`, motor stops at once.
6. *Stabilisation switch:* press joystick 1 → `> stabilisation ON`, `stab 1`; press
   again → OFF. (Nothing else happens yet – stabilisation comes in stage 4.)
7. *Failsafe:* arm, throttle about 200, hold joystick 1 in a corner (servos deflected).
   **Unplug the ground station's USB.** Within half a second: motor stops, both servos
   go to the centre, flagship LED blinks **fast**.
   Plug USB back in (don't touch the sticks – calibration), open the monitor:
   `link OK` again, `armed 0`, motor stays off, servos follow the sticks again.
8. *Interlock:* arm, throttle about 200 (motor runs). Unplug the **flagship battery**,
   wait 3 s, plug it in again. The flagship restarts and gets the link back, but the
   motor must **not** start: `motor_enabled 0` while `armed 1`. Pull the throttle to 0
   → `motor_enabled 1`; now throttle up works again.

**Pass:** all steps as described, `ctrl_lost`/`tlm_lost` mostly 0 at 1 m.

**If it fails:**
- `link LOST` all the time → check for `radio: ... FAILED` on the monitor. Are both
  boards on the stage-2 firmware? (Stage 0/1 on the flagship does not answer.) To see
  the flagship's own output, plug it into USB (after the battery) and open its monitor:
  it should print `link OK` and `rx 50/s`.
- `link OK` but `ctrl_rssi_dbm` / `tlm_rssi_dbm` always 0 → link works, only the RSSI
  measurement does not. Note it and tell Claude Code (needed for the range tests).
- Throttle goes **down** when you push joystick 2 up → set `kInvertThrottleStick = true`
  in `src/ground/config.h`, upload the ground station again. Same for the other sticks.
- A servo moves the "wrong" way → just note it. The direction is set when the servos
  are built into the plane (`kReverseElevator` / `kReverseRudder` in
  `src/flight/config.h`).
- Motor does not stop in step 7 → **unplug the battery immediately** and tell Claude
  Code. Do not continue.

## L2 – Range tests on the ground (≥ 5 test runs)

Measures how far the radio link reaches and what disturbs it: 5 tests (T1 … T5) at every
distance. This is a measurement, not a pass/fail test. Results go into `range-tests.md` (VA measurement protocol).

**Prerequisite:** L1 passed. **Both boards on the current stage-2 firmware** (upload both
again: the packet format changed to v2 on 29 Nov 2026 – a board with the old firmware
is ignored by the other). Flagship battery charged.

**Safety:** propeller off. The flagship stays **disarmed** the whole time (never press
joystick 2). When the link breaks, the flagship goes to failsafe – that is expected.

**Place:** open field with free line of sight for ≥ 200 m (e.g. sports field). Two
people: Miloh at the laptop, Ben carries the flagship. Phones to talk.

**Distances (prepared with Google Earth):** at home, open the field in Google Earth,
choose the ground station's spot and use the ruler tool to find landmarks (goal post,
lamp post, tree, field line) at about 10, 25, 50, 75, 100, 150, 200, 250 m. Write the
list down (landmark + exact distance). These are the **stations**.

**Start logging** (ground station on the laptop, at the chosen spot, ~1 m high):
```
cd firmware
pio device monitor -f log2file
```
Everything the monitor shows is also written to a file
`firmware/logs/device-monitor-<yymmdd>-<hhmmss>.log` (a new file every time the monitor
is started).

**At every station all 5 tests, one after the other** (20 s each):

| Test | What Ben does with the flagship (interference source) |
|---|---|
| T1 | Reference: stands facing the ground station, flagship at chest height (~1 m), board flat |
| T2 | Puts the flagship **on the ground** |
| T3 | Picks it up again, turns his **back** to the ground station (body between the boards) |
| T4 | Faces the ground station again, holds the board **turned 90°** (standing on its edge) |
| T5 | Like T1, but Miloh puts a phone with a **2.4 GHz hotspot** right next to the ground station and streams a video over it |

For T5: the phone hotspot must use 2.4 GHz (iPhone: "Maximise compatibility" on;
Android: hotspot band 2.4 GHz). Switch the hotspot off again after T5.

Per test:
1. Ben is in position, holds still and says "ready".
2. Miloh types the mark **`<distance>m T<test>`** and presses Enter, e.g. `50m T3`. The
   typed letters are not shown, but after Enter a line `# mark,<time>,50m T3` appears.
   Use exactly this form – the summary script sorts the tables by it.
3. Wait **20 seconds** (20 CSV lines), then the next test. After T5 Ben walks to the
   next station.

If a station is already `LOST` in T1: Ben walks back slowly until it is `OK` again,
measure that spot in Google Earth later and mark it as e.g. `limit 230m`. Then stop.

**Afterwards:**
1. Stop the monitor (Ctrl+C). Copy the log file(s) from `firmware/logs/` to
   `data/range-tests/` with a clear name, e.g. `2026-11-30-sportplatz.log`.
2. Create the tables:
   ```
   python3 tools/range_summary.py data/range-tests/2026-11-30-sportplatz.log
   ```
   It prints one table per test (T1 … T5), sorted by distance (the first 3 s after each
   mark are skipped, while Ben is still settling). Paste them into `range-tests.md`.
3. Give Claude Code the log file → evaluation of the interference sources together.

**Expected:** at 10 m RSSI about −40 … −55 dBm and ~0 % loss. Loss rises clearly below
about −85 dBm. Line-of-sight range typically 100–250 m; body and ground reduce it a lot.

**If something is odd:**
- `LOST` already at a few metres → is the flagship on stage-2 firmware v2? Is its LED
  blinking slowly (link OK) before you start?
- RSSI column 0 while `OK` → RSSI measurement not working, tell Claude Code (loss values
  are still valid).
- No `# mark` line after Enter → click into the monitor window first, then type.

## S1 – Sensors: attitude, altitude, GPS (**propeller off**)

**Prerequisite:** L1 passed. Upload stage 3 to **both** boards (packet format v3 – an
old firmware on one board is ignored by the other):
1. Flagship: battery first, then USB → `pio run -e flight -t upload`.
2. Ground station: `pio run -e ground -t upload`.

**Set-up:** plane complete (electronics in the housing), on a table, **propeller off**.
Unplug and re-plug the flagship battery, then **do not move the plane for 2 s**
(gyroscope calibration). Then plug the flagship's USB and run `pio device monitor`.
Once per second:
```
start #12 brownouts 0 | up 35 s | link OK rssi -30 rx 50 lost 0 | motor off | imu ok roll +0.4 pitch -1.2 p +0.0 q -0.1 r +0.0 | baro ok alt +0.03 m | gps ok msg   170 fix 0 sat 0 --- spd 0.0 m/s home 0.0 m
```
`gps ok msg 123` – `msg` counts the position messages from the GPS and must rise by
about 5 per second, even indoors without satellites (stays 0 → the GPS sends
nothing, check the Qwiic cable). `imu`, `baro`, `gps` must say `ok` (`cal` for the first seconds is fine; `MISSING` =
sensor not found → check its Qwiic cable).

**Procedure and expected result:**
1. *Level:* plane standing level (wings and fuselage horizontal). `roll` and `pitch`
   within ±3°. Write down both values – they become `kRollTrimDeg` / `kPitchTrimDeg`.
2. *Nose up:* lift the nose by about 30° and hold. `pitch` about **+30**, `roll` stays
   near 0. While lifting, `q` is **positive**.
3. *Right wing down:* tilt the plane so the right wing (seen from behind) goes down by
   about 30°. `roll` about **+30**, `pitch` near 0. While tilting, `p` is **positive**.
4. *Turn right (yaw):* the plane stays lying flat on the table, wings level. Turn it
   like a turntable / compass needle around the vertical axis, so the nose moves to
   the right and the tail to the left (seen from above). This is **not** the same as
   step 3: there the wing goes down, here nothing tilts. While turning, `r` is
   **positive**; roll and pitch stay near 0.
5. *Drift:* leave the plane still for 1 minute. `roll` / `pitch` change by less than 1°.
6. *Altitude:* `alt` near 0 (±0.3 m). Lift the plane from the floor to above your head
   (~2 m) and hold for 5 s → `alt` about **+2**. Back on the floor → about 0.
7. *GPS:* go outside with free view of the sky (battery only, no USB needed – watch the
   ground station instead, step 9). After 1–5 minutes (first fix after a long pause can
   take longer): `fix 3`, `sat` ≥ 5, `FIX`. Standing still: `spd` < 0.5 m/s. Walk ~20 m
   away from where the fix started → `home` about 20.
8. *Arming resets altitude and home:* propeller off, motor taped down. Arm on the ground
   station (joystick 2), throttle stays 0 → `alt` jumps to 0, and `home` becomes 0 at
   the next GPS update. Disarm again.
9. *Flight log on the ground station:* ground station monitor with
   `pio device monitor -f log2file`. Besides the 1-per-second CSV line there are now
   10 lines per second starting with `T,` (header line `T,ground_ms,plane_ms,...`).
   They show the same roll / pitch / alt / GPS values, and `imu_ok`, `baro_ok` are 1
   (`gps_fix` 1 outside).

**If it fails:**
- Step 2 or 3 shows the wrong sign, or roll moves when you pitch → the IMU board is
  mounted differently than assumed. Write down for steps 2–4 which value moved and with
  which sign, and tell Claude Code: `kImuAxes` in `src/flight/config.h` gets adapted.
- Level values (step 1) bigger than ±3° → fine, they are taken out with the trim values.
- Step 5 drifts several degrees → the plane was moved during the 2 s calibration:
  re-plug the battery and keep it still.
- `alt` jumps by more than ±0.5 m at rest → note it (wind on the sensor? cover the
  barometer's hole loosely with foam – never airtight).
- Indoors `sat 0` is normal: GPS signals barely get through roofs and walls.
- No GPS fix after 10 minutes outside → is the GPS antenna (ceramic square) facing up,
  and nothing metal / carbon / battery on top of it?

## S2 – Stabilisation on the bench (**propeller off**)

**Prerequisite:** S1 steps 1–3 passed. Upload stage 4 to **both** boards (the ground
station log has a new column `stab_active`):
1. Flagship: battery first, then USB → `pio run -e flight -t upload`.
2. Ground station: `pio run -e ground -t upload`.

**Set-up:** plane complete, servos with horns / linkages to the surfaces, **propeller
off**. Flagship battery out and in again, keep still for 2 s. Flagship USB in,
`pio device monitor` in one terminal; ground station `pio device monitor` in a second
one. The flagship status line now shows `stab off` / `stab ON` / `stab NO IMU` after
`motor`. **Do not arm** in this test (not needed: the stabilisation also works
disarmed, the motor stays off).

Directions are always seen **from behind** the plane (as the pilot sees it).

**Part A – directions with stabilisation OFF** (must be right before part B means
anything):
1. Pull the elevator stick **towards you** (= nose up). Ground CSV: `cmd_elev`
   **positive**, and the elevator's trailing edge goes **up**.
2. Rudder stick **right**. `cmd_rud` **positive**, the rudder's trailing edge goes
   **right**.
   - `cmd_*` has the wrong sign → `kInvertElevatorStick` / `kInvertRudderStick` in
     `src/ground/config.h` to `true`, re-upload the ground station.
   - `cmd_*` sign is right but the surface moves the wrong way → `kReverseElevator` /
     `kReverseRudder` in `src/flight/config.h` to `true`, re-upload the flagship.
   - Measured on 29 Nov: a positive command turns both servo horns **left** (seen from
     above, cable entering from below). Build the linkages so that this moves the
     elevator trailing edge up and the rudder trailing edge right – then no reverse is
     needed.

**Part B – stabilisation ON** (press joystick 1; ground shows `> stabilisation ON`,
flagship `stab ON`). Sticks released:
3. *Level:* elevator and rudder stay near the centre (`out_elev`, `out_rud` within
   about ±60; the I part slowly adds a little if the plane is not exactly level).
4. *Nose down* by ~15°: elevator trailing edge goes **up** (`out_elev` about +300).
   Nose up by ~15°: elevator goes **down**. Back to level → back to centre.
5. *Right wing down* by ~15°: rudder trailing edge goes **left** (`out_rud` about
   −375). Left wing down: rudder goes **right**.
6. *Damping:* tip the nose down quickly and stop: while moving the elevator deflects
   more than when holding still (D part reacts to the rotation speed).
7. *Stick = wanted angle:* plane level, pull the elevator stick fully towards you →
   elevator goes **up** (the plane "wants" +20° nose up). Rudder stick fully right →
   rudder goes **right** (wants 30° right bank).
8. *Switch off:* press joystick 1 again → `stab off`, surfaces follow the sticks
   directly again (as in part A).
9. *Failsafe beats stabilisation:* stab ON, unplug the ground station's USB → within
   0.5 s `FAILSAFE`, surfaces **neutral** (also when the plane is tilted). Plug in
   again → `stab ON` again (the button state starts at off after a restart of the
   ground station – press once more).

**If it fails:**
- `stab NO IMU`: the IMU is missing or still calibrating → see S1 (`imu` must say `ok`).
- Part B surfaces move the **wrong way** although part A is right → do NOT fly, tell
  Claude Code (sign error in the stabilisation).
- Surfaces buzz / jitter at rest with stab ON → note it; usually harmless noise of
  a few µs. If clearly visible: lower `kd` in `src/flight/config.h`.

## P1 – Preflight checklist and flight programme (flight day)

German step-by-step version for the field: `flugtag-anleitung.md`.

**At home, the day before:**
- [ ] S2 passed with the firmware that will fly (write down the commit: `git log -1`).
- [ ] Flight battery and ground station battery / laptop charged (LiPo only in the bag).
- [ ] **Weigh the complete plane with battery** and write the weight down (final
      take-off weight for the documentation). Insurance and SMV code of good practice
      are done (ADR-017): take the insurance confirmation along.
- [ ] Centre of gravity: plane balanced on two fingers at about 1/4 to 1/3 of the
      chord from the leading edge (4–5 cm on the 15 cm chord). Nose heavy is safer
      than tail heavy.
- [ ] Laptop: `cd firmware`, both environments build, USB cable for the flagship
      packed (for re-trimming or gain changes in the field).
- [ ] Laptop: **sleep / suspend and screen lock off**, battery full. The ground station
      gets its power from the laptop's USB – laptop asleep = no control = failsafe.
- [ ] Roles: **pilot** (sticks, eyes on the plane) and **co-pilot** at the laptop
      (types the marks, watches the `T,` lines, films or organises the video).

**At the field, before every flight:**
1. Wind light (leaves barely move). Nobody within the 50 m flight area (ADR-013).
2. Ground station on the laptop: `pio device monitor -f log2file` – **started before**
   the flagship is switched on, and left running for the whole day.
3. Co-pilot types a mark so the flight can be found later, e.g. `flight 1 stab off`
   + Enter (into the running monitor, max. 31 characters, no commas). The analysis tool
   names the flight after the last mark before arming.
4. Propeller on. Flagship battery in, plane **still for 2 s** (gyro calibration).
5. Ground log `T,` lines: `imu_ok 1`, `baro_ok 1`, `failsafe 0`. `gps_fix` 1 if
   possible (give it a few minutes outside; without fix the flight still works, only
   speed / distance are missing).
6. Control check, stab OFF: elevator and rudder move the right way (P1 = S2 part A).
7. Stab check: stab ON, tilt the plane → surfaces counter-steer (S2 steps 4–5). Then
   set stab as planned for this flight.
8. Arm (joystick 2), throttle up briefly, throttle back to 0. Hand-launch into the wind
   with moderate throttle, wings level.
9. Fly about 2 minutes within 50 m. Include **hands-off phases**: at safe height, in
   straight flight, release both sticks (elevator / rudder) for about 5–10 s – also
   with stabilisation OFF (shorter there, ready to take over). These phases are the
   fair comparison with vs. without stabilisation in the analysis.
10. Land, **disarm right after landing** (the analysis counts until the disarm),
    battery out.

**Flight programme** (VA needs data with and without stabilisation):

| Flight | Stabilisation | Purpose |
|---|---|---|
| 1 | OFF | Trim: does it fly straight with sticks centred? Feeling for the controls. |
| 2 | OFF | Data without stabilisation (straight lines, a few turns, one gust if any). |
| 3 | OFF at launch, **ON at safe height** (> 15 m) | First test of the PID. Plane wobbles, turns away or dives → **press joystick 1 immediately** (stab off) and fly manually. |
| 4 | ON | Data with stabilisation (same manoeuvres as flight 2). |
| 5 | ON (or OFF if 3/4 went badly) | Repeat for a second data set. |

**After the flights:** Ctrl+C in the monitor, then the analysis (see "Recording
flights" below). Check the summary table on the field if there is time: a flight with
0 % GPS fix or a lot of telemetry loss can still be repeated.

**Between flights:** if the stabilisation wobbles, lower `kp` in `src/flight/config.h`
by about 30 %; if it is too lazy, raise it by 30 %. Upload (battery first, then USB),
note the change as a mark (`flight 4 pitch kp 14`).

**If the link breaks off in the air:** after 0.5 s the flagship goes to failsafe (motor
off, surfaces neutral) and glides down. `LOST` on the ground only means *telemetry*
lost – control usually still arrives (range test v1).

## Recording flights (stage 3 on)

Everything is collected automatically by the ground station. For every flight day:
1. Ground station on the laptop, `cd firmware`, then `pio device monitor -f log2file`
   **before** the flagship is switched on.
2. Fly. Do not close the monitor between the flights; arming / disarming is in the log.
3. Afterwards Ctrl+C, copy `firmware/logs/device-monitor-*.log` to `data/flights/`
   with a clear name (e.g. `2026-12-05-flights.log`). If the monitor was restarted
   during the day there are several files – pass all of them in time order.
4. Analysis with graphs (from the repository root):
   ```
   python3 tools/flight_analysis.py data/flights/2026-12-05-flights.log
   ```
   Result in `data/flights/2026-12-05-flights/`: open `index.html` in the browser.
   All flight days together (every `data/flights/*.log`, in date order of the file
   names): `python3 tools/flight_analysis_all.py` → `data/flights/gesamtauswertung/`.
   Commit and push it: GitHub Pages then publishes it at
   https://milohzwahlen.github.io/gibb-abu-flagship/ (ADR-018).
   Flight time and the numbers in the tables count only the time in the air (from the
   throw until the plane lies still); the graphs show the whole armed phase with the
   throw and the landing / impact marked.
   `report.md` has the tables for the documentation, the `*.svg` graphs can be
   inserted into Word / LibreOffice, `flight-<n>.csv` holds the data of each flight.
   How flights are found and what each number means: comment at the top of
   `tools/flight_analysis.py`.
5. Only the raw flight data as one CSV file (opens in any spreadsheet):
   ```
   grep '^T,' data/flights/2026-12-05-flights.log > data/flights/2026-12-05-flights.csv
   ```
   Columns: see the `T,` header. `stab` = pilot switched stabilisation on,
   `stab_active` = it was really running (stage 4); with `stab_active 1` the `out_*`
   columns are the PID's output, `cmd_*` the stick. The `# mark` lines (flight names)
   are in the `.log` file, not in the CSV.

## Planned tests (written when the firmware stage exists)

| ID | Test | Firmware stage |
|---|---|---|
| – | (S2 and P1 are written above.) | |

## Results

| Date | Test | Result | Notes |
|---|---|---|---|
| 22 Nov 2026 | G1 | **passed** | All 4 axes about −1000 … +1000, 0 at rest; both buttons show `PRESSED`. Tested by Miloh. |
| 22 Nov 2026 | F1 | **passed** | 0x42 (GPS), 0x47 (baro), 0x6B (IMU) all `found`. USB power only. Tested by Miloh. |
| 28 Nov 2026 | F2 part A (USB) | **passed** | ESC beeps "dö dö dö döööö" on battery connect; both servos sweep 1000–2000 us in opposite directions, `c`/`s` work, `start #0 (brownouts 0)` over ~95 s of logged sweep. Tested by Miloh. |
| 28 Nov 2026 | F2 part B (battery only) | **passed** | ~2 min on battery only, no fast blink seen; after plugging USB the first status line shows `up 119 s`, `start #0 (brownouts 0)` → no restart. Tested by Miloh. |
| 28 Nov 2026 | F3 | **passed** | Arming, throttle 10/20/30 %, stop on space, 15 s timeout and USB-pull stop all as described. Motor first turned clockwise seen from the front; two motor–ESC wires swapped → now **counter-clockwise seen from the front** (correct for a tractor propeller). Tested by Miloh. |
| 29 Nov 2026 | L1 | **passed** (all 8 steps, Miloh) | At ~1 m: `link OK` the whole time, RSSI −25 … −51 dBm both ways, loss 0–1 packets/s, `tlm_rx` 9–10/s. Sticks → servos (`cmd_*` = `out_*`), throttle held at 0 while disarmed, arm/kill and incremental throttle work, throttle direction correct (no inversion). Step 6: stab toggles ON/OFF (`stab` 1/0). Step 7 failsafe passed per Miloh. Step 8 interlock: after the flagship restart `armed 1`, `cmd_thr 247…1000` but `motor_enabled 0`, `out_thr 0` → motor stayed off; released by disarm + arm. Flagship restart took ~8 s of `LOST` (battery off ~3 s + boot incl. 2 s serial wait). Servo directions (stick → servo horn, seen from above, cable from below): elevator stick up → servo left, down → right; rudder stick left → left, right → right. |
| 29 Nov 2026 | L2 (v1) | done | 6 stations 10–125 m × T1–T5. Control < 10 % loss up to 75 m (T1), telemetry lost from ~100 m. Details: `range-tests.md`. Miloh + Ben. |
| 29 Nov 2026 | S1 steps 1–3, 5, 6 | **passed** (indoors, Miloh) | Housing on the desk, battery + USB. Step 1 level: roll +0.9, pitch +0.6 → trim values set. Step 2 nose up ~30°: pitch +24…+28, q +22 while lifting, roll stays < 2°. Step 3 right wing down ~30°: roll +29…+31, p +19 while tilting, pitch < 1°. → `kImuAxes` default is correct. Step 5: roll/pitch constant to 0.1° over 5 min (gyro bias good). Step 6 with ~20 cm instead of 2 m: alt rises ~+0.15…0.17 m; at rest the reading slowly drifts −0.2 m in 5 min (weather, pressure falling before rain) – taken out by zeroing on arm. |
| 29 Nov 2026 | S1 step 7 | open | Indoors (ground floor) 5 min: `fix 0 sat 0` – expected without sky view; repeat outside. Firmware now shows `msg` count to prove the GPS is sending. |
| 29 Nov 2026 | S1 step 4 (attempt 2) | **not possible** | After re-flashing (start #23) the status line showed `imu MISSING` from boot – no attitude data, yaw sign not checked. Barometer ok. `gps ok msg` rose by ~5.6/s → **GPS sends data** (indoors `sat 0`). Probable cause: I2C bus stuck after the upload reset (IMU powered through, interrupted transfer). Fix in stage 4: I2C bus clear + 3 init attempts with reason on the monitor. To re-check at the start of S2. Yaw (`r`) is not used by the stabilisation. |
| | S1 steps 7, 8, 9 | open | GPS fix outside not possible (rain until flight day) → checked on the flight day (P1 step 5). Steps 8, 9 in S2 / P1. |
| 29 Nov 2026 | S1 step 4 | **passed** (Miloh) | After stage-4 upload `imu ok` (start #25, retest after the MISSING incident). With trim: level shows roll/pitch 0.0. Turning on the table: `r` +26 / +15 one way, −14 / −17 back; roll/pitch stay < 1°. |
| 29 Nov 2026 | S2 (first run, servos not yet linked to the surfaces) | **partly** | Servo horns seen from above, cable from below. Elevator: stick "hochziehen" → servo left; stab ON nose down → servo left. Rudder: stick right → servo right; stab ON right wing down → servo **right** too. Right wing down must give a negative rudder command (unit tested), so stick right gave a negative command → `kInvertRudderStick = true` (ground). Elevator consistent if "hochziehen" = towards the pilot – to confirm with `cmd_elev` positive. Step 9 (ground USB pulled → surfaces neutral) **passed**. Open: repeat part A with the `cmd_*` columns after the ground upload, surface directions once linked (`kReverse*`). |
| 29 Nov 2026 | S2 part A repeat (ground with `kInvertRudderStick = true`) | **rudder passed, elevator inverted** | Ground log `T,` lines: stick right → `cmd_rud` **+1000** ✓ (stab ON: `out_rud` +800 = output limit, servo horn turns left seen from above); right wing down → servo right (negative) ✓ – stick and stabilisation now agree. Stick towards the pilot → `cmd_elev` **−1000** ✗ (must be +) → `kInvertElevatorStick = true`. With it the earlier observation fits too ("hochziehen" was pushing the stick away). Side notes: `out_elev` −609 = P −409 + I −200 (limit) as expected; roll 87.7° in that log = plane lying on its side, hence `out_rud` −800; `lat`/`lon` show nonsense while `gps_fix` is 0 (ignore them in the analysis); `alt` drifted to −2.4 m over ~20 min at rest (weather, zeroed on arm). |
| 7 Dec 2026 | P1 flight 5 (stab **ON** from the start) | **flown, crashed** (Miloh + Ben) | Air time 1.4 s, max. 0.4 m, 7.9 m/s, ~60 % throttle. Already **before the throw** the stabilisation commanded down-elevator that grew from about −180 to −430: the plane was held with the nose ~5–10° up, so the pitch PID (mainly its I term) wound up in the hand. At the throw the elevator was strongly down → nose dropped to about −20°, crash after ~1.4 s. Short full-up input from the pilot at the end. Finding: the integrator should only run once the plane is in the air (not changed any more before submission). Radio 0 % loss, GPS fix 100 %. |
| 7 Dec 2026 | P1 flight 4 (stab OFF, ~60 % throttle) | **longest flight** (Miloh + Ben) | Air time **10.9 s**, max. 3.1 m, 8.2 m/s, up to 25 m from the launch point, GPS path 52 m. Launched with ~64 % throttle instead of full. The plane climbed with the nose 20–40° up the whole time; short down-elevator pulses (−530, −673) did not hold it level; roll slowly drifted left to about −80° → crash. Pitch-up tendency confirmed even at reduced throttle. Radio 0 % telemetry loss, RSSI ≥ −77 dBm, GPS fix 100 %. |
| 6 Dec 2026 | P1 flights 2 and 3 (stab OFF, headwind) | **flown, both crashed** (Miloh + Ben) | Analysis `data/flights/gesamtauswertung/`. Flight 2: air time 3.3 s, max. 2.3 m, 6.9 m/s; elevator held at about +330 (up) at full throttle, after the throw pitch rate up to ~276 °/s → loop, crash. Flight 3: 2.4 s, max. 4.0 m, 5.8 m/s; **no** elevator input at full throttle, the plane pitched up by itself (q up to ~254 °/s) → loop, crashed inverted; motor kept running ~12 s after the impact until the disarm. Radio perfect (0 % telemetry loss, RSSI ≥ −63 dBm), GPS fix 100 %, no failsafe. |
| 5 Dec 2026 | P1 flight 1 (stab OFF) | **flown, crashed** (Miloh + Ben), repairs needed | Air time 1.8 s, max. 0.4 m, 8.3 m/s. Pitch about −12° already before the throw, no elevator input; after the throw the nose dropped to about −63°, roll flipped, impact after ~2 s. Radio 0 % loss, GPS fix 100 %. |
| 1 Dec 2026 | Surface directions re-check from **behind** (flight firmware with both `kReverse*`) | **passed** (Miloh) | All 8 checks correct: stick towards / away → elevator trailing edge up / down; stick right / left → rudder right / left; stab ON: nose down → elevator up, nose up → down, right wing down → rudder left, left wing down → rudder right. Controls ready for P1. |
| 1 Dec 2026 | Surface directions after the build-in (seen from the **front**) | **both reversed** (Miloh) | Stick towards pilot → elevator trailing edge **down** (must be up); stick away → up. Stick right → rudder trailing edge to the viewer's right = the plane's **left** (must be the plane's right). Stab ON: nose down → elevator down, right wing down → rudder to the viewer's right – both also wrong and consistent with the sticks (S2: stick and PID agree). → `kReverseElevator = true`, `kReverseRudder = true` (flight). To re-check from **behind** after the upload. |
| 29 Nov 2026 | S2 complete re-run (ground with both sticks inverted), servos not yet linked | **passed** (Miloh) | Stab OFF: stick towards pilot → `cmd_elev` **+1000**, `out_elev` +1000 ✓; stick right → `cmd_rud` + ✓. Servo horns (seen from above, cable from below): **positive command = horn turns left**, on both servos. Stab ON: nose down → elevator servo left (= positive = nose up) ✓; right wing down → rudder servo right (= negative = nose left) ✓. Stick, IMU and stabilisation now agree on both axes; the earlier back and forth came from the two stick inversions. **Still open:** linkage to the surfaces – when building in, a left-turning horn must move the elevator trailing edge **up** and the rudder trailing edge **right**; otherwise `kReverseElevator` / `kReverseRudder = true` (checked again in P1 step 6). |
