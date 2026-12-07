# Decisions (architecture decision records)

Every significant technical decision is recorded here with date, reason and
consequences. Add new entries at the bottom. Never delete an entry – mark it as
*superseded* instead.

---

## ADR-001 – Control surfaces: rudder + elevator, wing with dihedral

*21 Nov 2026 · decided by Claude (tech lead), delegated by Miloh*

**Decision:** The flagship has **rudder and elevator** (2 servos) and **no ailerons**.
The wing gets **dihedral** (V-shape, both wing tips raised), high-wing layout,
~70 cm span, 15 cm chord.

**Why:**
- Classic layout for slow beginner trainers: with dihedral, rudder input makes the
  plane roll into the turn by itself, and the plane levels out on its own.
- Wing has **no servos, no hinges, no cables** → faster and lighter to build, the wing
  can be attached with rubber bands and snaps off in a crash instead of breaking.
- Both servos sit in the fuselage next to the breadboard → no extension cables.
- Only 2 servo outputs → simpler wiring and firmware; enough for the stabilisation goal
  (roll via rudder, pitch via elevator).

**Alternatives rejected:** ailerons + elevator (3 servos, servos and cables in the wing,
more build time); ailerons only (no pitch control, risky landings).

**Consequences:** stabilisation of roll works indirectly through rudder (slower than
ailerons, acceptable). Spare servo: 1.

## ADR-002 – Radio: ESP-NOW between two Nano ESP32

*Nov 2026*

**Decision:** No separate radio module, no commercial RC receiver. Both Nano ESP32 use
their built-in Wi-Fi radio with **ESP-NOW**.

**Why:** fits the goal "own remote control with microcontroller and radio", no extra
parts or soldering, bidirectional (telemetry for free), ~100–200 m line of sight is
enough for a park flyer flown within sight. Range is measured in the range tests.

## ADR-003 – Toolchain: Arduino core for ESP32 via PlatformIO, in CLion

*Nov 2026*

**Decision:** C++17 on the Arduino core for ESP32 (2.0.x), built with PlatformIO,
edited in CLion.

**Why:** ready libraries exist for all three sensors (SparkFun), large community, easy
for AI-assisted development. Pure ESP-IDF in C would need own sensor drivers.

## ADR-004 – Wiring without soldering: breadboard + Dupont + Qwiic

*Nov 2026*

**Decision:** Flagship: mini breadboard (170) in the fuselage; servo and ESC plugs
connected with M/M jumpers; sensors daisy-chained with Qwiic cables.

**Risks:** connections can loosen through vibration. **Mitigation:** tape every plug,
fix jumpers with a drop of hot glue once the wiring is final, check wiring before
every flight (preflight checklist).

## ADR-005 – Flight computer powered by the ESC's BEC at VIN

*Nov 2026*

**Decision:** BEC 5 V → VIN. Arduino specifies VIN 5–18 V (recommends 6–21 V), so 5 V
is at the lower edge.

**Verification:** bench test F2 (servos moving hard while monitoring resets).
**Fallback (no soldering):** VIN from the battery's balance plug (outer pins = 7.4 V)
with two jumpers, GND shared.

## ADR-006 – Ground station controls

*21 Nov 2026*

**Decision:** Joystick 1 (right hand): X = rudder, Y = elevator, button = stabilisation
on/off. Joystick 2 (left hand): Y = throttle (**incremental**: the self-centring stick
changes the throttle instead of setting it), button = arm / motor kill.

**Why:** the sticks spring back to centre; an absolute throttle would drop to 0 when
the stick is released. Incremental throttle holds the value and is still safe because
of the kill button and the failsafe.

## ADR-007 – Testable architecture: pure logic in `lib/`, unit tests, CI

*21 Nov 2026*

**Decision:** All logic without hardware access (protocol, stick mapping, PID,
watchdog, later attitude estimation and mixing) lives in `firmware/lib/` without
Arduino includes and is unit tested on the PC (`pio test -e native`). GitHub Actions
runs tests and both firmware builds on every push.

**Why:** time is short and hardware tests are slow. Bugs in logic must be found on the
PC, not in the air.

## ADR-008 – 3D parts: CAD as code

*21 Nov 2026 · **superseded by ADR-009***

**Decision (proposed):** 3D-printed parts are modelled as parametric code (e.g.
CadQuery or OpenSCAD) in `cad/`, generated with AI assistance, printed and load-tested
by Ben.

**VA note:** the signed goal "Modellieren und 3D-Druck" says *own sketches* are turned
into CAD models. To keep the *Eigenanteil*: Ben draws the hand sketches with the
dimensions, prints, does the load test and the optimisation; the AI assistance for the
CAD code is declared in `ai-usage.md` and in the VA's list of aids. If the split of
work changes compared to the goal agreement, inform the ABU teacher.

## ADR-009 – No 3D printing: airframe completely from balsa

*21 Nov 2026 · decided by Miloh · **superseded by ADR-012** (29 Nov 2026)*

**Decision:** No modelling and no 3D-printed parts. Every part of the airframe
(fuselage, wing, tail, motor mount, electronics tray, servo mounts, control horns) is
built from balsa wood (and plywood/glue where balsa is too weak).

**Why:** no one in the team can do the CAD modelling in the remaining time; balsa is
known from the Caveman and is light.

**Consequences:**
- The signed VA goal *"Modellieren und 3D-Druck"* can no longer be met. The VA guide
  says changes to goals must be justified and **approved by the ABU teacher** →
  Miloh/Ben talk to Mr. Stohler and propose how to replace or adapt the goal.
- Parts that would have been printed need a balsa solution: motor mount (plywood
  plate or hard balsa block glued to the nose), electronics tray (balsa plate, breadboard
  stuck on with its adhesive back), servo mounts (balsa frame, servos held with a drop of
  hot glue or double-sided tape), control horns (bought or plywood).
- Weight budget gets easier: balsa is lighter than PLA.

## ADR-010 – Servo/ESC signals with the ESP32's LEDC hardware, bench motor via serial keys

*22 Nov 2026*

**Decision:**
1. The three PWM outputs (ESC D2, elevator D3, rudder D4) are generated directly with
   the ESP32's LEDC hardware (`ledcSetup` / `ledcAttachPin` / `ledcWrite`), wrapped in a
   tiny class `PwmOutput` (`src/flight/pwm_output.*`). 50 Hz, 14 bit (≈ 1.2 µs steps).
   No servo library.
2. In stage 1 (no radio yet) the motor is controlled with keys in the serial monitor.
   The safety rules (arm first, max 30 %, every unknown key stops, command expires after
   15 s) live in `lib/control/bench_motor.*` and are unit tested.

**Why:**
- LEDC is built into the core: no extra dependency, and the conversion µs → duty is a
  pure function (`pulseUsToDuty`) that can be unit tested. The class is ~20 lines the
  students can explain completely. Servo libraries hide exactly the part we want to
  explain (how a servo pulse is made).
- The 15 s command expiry behaves like the radio failsafe that comes in stage 2: no
  fresh command → motor off. Pulling the USB cable is a realistic "link lost" test.

**Consequences:** `PwmOutput` is reused unchanged in all later stages. The LEDC API
changes in Arduino core 3.x (`ledcAttach`), which is one more reason to keep the platform
pinned to 6.13.0 / core 2.0.17.

## ADR-011 – Radio link: ESP-NOW broadcast, failsafe and motor interlock

*28 Nov 2026*

**Decision:**
1. Both boards send ESP-NOW **broadcasts** on a fixed Wi-Fi channel
   (`protocol::kRadioChannel` = 1). No MAC addresses are configured ("no pairing").
   Foreign packets are dropped by the checks in `protocol::decode()` (length, version,
   type, CRC-16).
2. Control 50 Hz ground → flagship, telemetry 10 Hz flagship → ground.
3. Failsafe on the flagship (`control::FlightControl`): no valid control packet for
   500 ms → throttle 0, surfaces neutral. Also the state after power-up.
4. Motor interlock: the motor is enabled only after a packet with *armed* **and**
   throttle 0 – after power-up and after every disarm. A short link loss does not need
   a new arming: when the link returns, the motor continues with the received throttle.
5. The ground station holds the throttle at 0 while disarmed, so arming always starts
   at 0. The arm button toggles arm / disarm (disarm = motor kill).
6. RSSI is measured with Wi-Fi promiscuous mode (ESP-NOW frames are recognised by
   Espressif's vendor ID), because the ESP-NOW receive callback of Arduino core 2.0.x
   does not report it.

**Why:**
- Broadcast means no MAC addresses to copy between boards and no automatic re-sending:
  for control, the next fresh packet is better than a late repetition, and the range
  tests measure the real packet loss (unicast would hide loss behind retries).
- Neutral surfaces are the simplest safe glide for a stable high-wing with dihedral.
  "Stabilised glide" can replace it in stage 4.
- Resuming after a short loss matters in the air: forcing a re-arm after a 1 s dropout
  would mean a dead-stick landing for no reason. The interlock still prevents the
  dangerous case (motor starting at high throttle after a restart on the ground).

**Risks:** another ESP-NOW device sending exactly our packet format on the same channel
(practically impossible). If a busy Wi-Fi network shares channel 1, change the channel
in `protocol.h` (both boards).

## ADR-012 – 3D-printed parts are used after all (supersedes ADR-009)

*29 Nov 2026 · decided by Miloh*

**Decision:** The flagship has 3D-printed parts (the flight computer already sits
behind them in the fuselage). The team tries to reach the VA goal *"Modellieren und
3D-Druck"* again (`goals.md` §7).

**Consequences:**
- The goal stays as signed; no change request to the ABU teacher is needed for it.
- The goal requires ≥ 2 own sketches → CAD → print → load test → ≥ 1 optimisation
  iteration. The team documents this outside the firmware (no software requirements).
- Range test v1 was done with the board behind the printed parts (realistic
  installation, `range-tests.md`).
- Open: which parts are printed, their mass (weight budget < 250 g – later exceeded, see ADR-017), and whether a part
  near the board shields the antenna (see range test observation 4: board orientation).

## ADR-013 – No long-range mode, flight radius limited to 50 m

*29 Nov 2026 · decided by Miloh*

**Decision:** The radio stays as tested in range test v1 (standard ESP-NOW, no
long-range mode, no second range test version). Flights stay **within about 50 m** of
the ground station, in sight, low and slow. Planned: 5 flights of about 2 minutes.

**Why:** little time left until the documentation deadline; every firmware change to
the radio would need a new range test. Range test v1 (realistic installation):

| Situation | Control loss < 10 % up to |
|---|---|
| Line of sight (T1) | 75 m |
| Plane on the ground / body in the way / Wi-Fi hotspot (T2, T3, T5) | 50 m |
| Link limit (control 25 % loss) | 119 m |

50 m is the distance at which the control link was reliable in **every** tested
situation, so it keeps a safety margin of more than 2× to the limit.

**Consequences:**
- If the plane leaves the 50 m radius: turn back immediately. If the link is lost
  anyway, the failsafe (motor off, surfaces neutral) lets the plane glide down.
- Telemetry on the ground breaks off earlier than control (~100 m). Gaps in the flight
  logs at the edge of the radius are expected and are not a loss of control.
- The flight logs (telemetry with RSSI and packet loss) also give the range data **in
  flight**, which the VA goal "range tests on the ground and in flight" asks for.
- Long-range mode (`WIFI_PROTOCOL_LR`) remains an option if range turns out to be a
  problem in flight.

## ADR-014 – Sensors: SparkFun libraries, own complementary filter, flight log on the ground

*29 Nov 2026*

**Decision:**
1. Sensor drivers from SparkFun, pinned exactly in `platformio.ini`:
   LSM6DSV16X 1.0.2, BMP581 1.0.2, u-blox GNSS **v2** 2.2.29 (v3 of the GNSS library no
   longer supports u-blox M8 modules like our SAM-M8Q).
2. Attitude (roll, pitch) with an **own complementary filter** (`lib/control/attitude.*`)
   at 240 Hz, not with the IMU's on-chip sensor fusion (SFLP).
3. Altitude from the barometer relative to the take-off point (reference = pressure at
   arming). GPS home = position at arming (or the first fix). Distance with a flat-earth
   approximation (fine for a few km).
4. Protocol v3: telemetry carries attitude, rates, altitude, GPS position / speed /
   distance and sensor status bits.
5. Flight data is logged on the **ground station**: one `T,` line per telemetry packet
   (10 Hz), recorded with `pio device monitor -f log2file`. No log in the flagship's
   flash yet.

**Why:**
- The complementary filter is ~40 lines the students can explain completely (gyro for
  fast changes, accelerometer against drift) and it is unit tested. The on-chip fusion
  would be a black box in the oral exam.
- Logging on the ground needs no extra code in the plane and gives one file per flight
  day with everything needed for the VA graphs (with / without stabilisation, altitude,
  speed, range in flight).

**Risks / consequences:**
- In long steady turns the filter's roll slowly tends towards 0 (documented in
  `attitude.h`). Acceptable for 2-minute flights within 50 m.
- If telemetry breaks off (range, ADR-013), the ground log has gaps. A backup log in the
  flagship's flash (`goals.md`) remains an option for stage 5 if time allows.
  → Dropped, see ADR-016.
- The IMU mounting (`kImuAxes`) and trim values are only known after bench test S1.

## ADR-015 – Stabilisation: angle mode with two PID controllers, D from the gyro

*29 Nov 2026*

**Decision:**
1. Stabilisation mode is **angle mode** (self-levelling): with stabilisation ON the
   elevator stick sets the wanted pitch angle (±20°), the rudder stick the wanted bank
   angle (±30°). Sticks centred → plane levels itself.
2. Two PID controllers (`lib/control/stabiliser.*`, PID in `control.h`):
   pitch error → elevator, roll error → **rudder** (no ailerons, ADR-001: rudder yaws
   the plane, the dihedral turns that into roll). No yaw controller.
3. The D part uses the **gyro rate** (p, q) directly instead of differentiating the
   angle error (`Pid::updateWithRate`).
4. Active only when requested **and** IMU ok **and** no failsafe. In failsafe the
   surfaces go neutral as before (ADR-011) – no "stabilised glide" for now.
5. Gains are constants in `src/flight/config.h`, start values pitch kp 20 / ki 5 / kd 4,
   roll kp 25 / ki 2 / kd 3. Tuned between flights by re-flashing, not over the radio.
6. Telemetry flag bit 7 `stab_active`; the ground log gets a column `stab_active`.
   Packet layout unchanged (protocol stays v3).
7. Flight programme: first flights with stabilisation OFF, first switch-on at safe
   height with the button as "escape" (bench test P1).

**Why:**
- Angle mode gives the clearest difference in the VA comparison (with vs. without:
  attitude variance), and it is what makes a small plane easier to fly.
- D from the gyro: less noise and no jump of the surfaces when the stick moves; and it
  is easy to explain ("the gyro measures how fast the plane turns, D brakes that").
- Neutral surfaces in failsafe are already tested (L1); a stabilised glide with
  untested gains could make a link loss worse.
- Gain changes over the radio would need protocol and ground-station UI work – no time
  before 3 Dec.

**Risks / consequences:**
- The start gains are estimates, not measured. The first switch-on in flight is the
  real test; the pilot must be ready to switch it off.
- Roll via rudder reacts slowly; too much roll kp can make the plane swing left-right.
- The yaw sign (`r`) was not checked on hardware (S1 step 4); not used by the
  controllers, only logged.

## ADR-016 – No backup flight log in the flagship's flash

*29 Nov 2026*

**Decision:** The flight data is only logged on the ground station (`T,` lines,
ADR-014). There is no second log in the flagship's flash memory.

**Why:**
- Flights stay within 50 m (ADR-013). Range test v1 showed telemetry gaps only from
  about 100 m, so the ground log should be complete.
- Writing to flash during flight would be new, untested code shortly before the first
  flight (planned 1 Dec), and the documentation deadline is 3 Dec.

**Consequences:** If telemetry breaks off in flight, those seconds are missing in the
data. Gaps are visible in the log (`seq` jumps, `LOST` lines) and are mentioned in the
analysis instead of being filled.

## ADR-017 – Take-off weight above 250 g: liability insurance and SMV code of good practice

*3 Dec 2026*

**Context:** The weight budget aimed at < 250 g (CLAUDE.md constraint 7). Housing with
electronics and battery alone weighed 221.90 g (29 Nov); the plane weighed **261 g**
during the build (not yet the final weight).

**Decision:** Fly above 250 g. Before the test flights Miloh took out the **liability
insurance** required for model aircraft above 250 g and signed the **SMV code of good
practice** (SMV = Swiss model aircraft association). The plane is still kept as light
as possible.

**Why:**
- Getting below 250 g would need a lighter battery, motor or housing – a redesign that
  is not possible before the flights on 5 Dec.
- Above 250 g is not a flight problem (hand launch, wing loading ≈ 25 g/dm²), it is a
  legal and safety question. The insurance covers damage to third parties; the code
  of good practice sets the rules for safe flying (place, distance to people, line of
  sight).

**Consequences:**
- Constraint 7 in CLAUDE.md is updated: the 250 g limit is replaced by "insured and
  code of good practice signed".
- The flight rules of ADR-013 (50 m radius, line of sight, nobody in the flight area)
  stay and fit the code of good practice.
- For the documentation: the weight development (target ≈ 210–230 g → 221.90 g
  housing with electronics → 261 g) and this decision are a finding of goal 6
  (mass / aerodynamics) and of the project management.

## ADR-018 – Publish the combined flight analysis on GitHub Pages

*7 Dec 2026*

**Context:** The printed VA documentation can only show a selection of the graphs.
The complete raw analysis (`data/flights/gesamtauswertung/index.html`: all flights,
all graphs, CSV data) should be reachable through a link in the documentation.

**Decision:** A GitHub Actions workflow (`.github/workflows/pages.yml`) publishes the
committed folder `data/flights/gesamtauswertung/` unchanged on GitHub Pages:
https://milohzwahlen.github.io/gibb-abu-flagship/. It runs on every push to `main` that changes the folder, or by hand.

**Why:**
- The repository is public anyway; Pages costs nothing and needs no extra server.
- The page is a plain HTML file with SVG graphs (no build step), so publishing is a
  copy. The analysis is still made on the laptop and committed, so the published page
  is exactly the committed evidence.

**Consequences:**
- One-time setup on GitHub: *Settings → Pages → Source: GitHub Actions*.
- A new analysis appears online only after commit and push.
- The flight logs on the page contain GPS positions of the flying field (public).
