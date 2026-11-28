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

*21 Nov 2026 · decided by Miloh (status: assumption, may change)*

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

