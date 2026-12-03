# CLAUDE.md – Project context for Claude Code

Read this file completely before doing anything. It is the single source of truth for
how this project works. Details live in `docs/` – read the relevant doc before touching
an area.

## 1. What this project is

**Flagship** is the final iteration of a school project ("Vertiefungsarbeit", VA) by
two IT apprentices (Applikationsentwickler EFZ, gibb Bern, Switzerland):
**Miloh Zwahlen** (electronics, embedded software, video) and **Ben Röthlisberger**
(building, flight tests). Title: *"Vom Papierflieger zum Flaggschiff – Die Entwicklung eines
selbstgebauten Modellflugzeugs"*.

The project builds three model airplanes, each improving on the last:

| Iteration | Model | Notes |
|---|---|---|
| 0 | Paper plane | Done. Intro for the video. |
| 1 | "Caveman" | Balsa wood, rubber-band motor, no electronics. |
| 2 | **Flagship** (this repo) | Balsa wood with 3D-printed parts (ADR-012), own radio control, sensors, automatic stabilisation, telemetry. |

The VA is graded (target grade 6.0). The software is not graded on its own, but it must
**produce the measurements** the learning goals require (see `docs/goals.md`) and the
students must be able to **explain every part** of it in an oral exam.

## 2. Who you are working with

- **Miloh** drives the project. He is an application developer apprentice: comfortable
  with programming in general, but has **zero experience with embedded software,
  electronics or wiring**. Explain hardware steps explicitly (which pin, which cable,
  what to expect). Never assume he knows what a pull-up, PWM or I2C is – explain briefly
  the first time it comes up.
- Communicate with Miloh in **German (Swiss style, "ss" instead of "ß")**.
- **Everything in the repository is English**: code, comments, docs, commit messages.
  Exceptions (Miloh's decision, 3 Dec 2026): the field guide `docs/flugtag-anleitung.md`
  and the generated flight analysis (report, graph labels) are German, because they are
  used on the field and in the German VA documentation.
- Claude acts as **tech lead** (architecture, decisions, code, docs, tests).

## 3. Hard constraints

1. **No soldering.** Everything is plugged: breadboards, Dupont jumpers, Qwiic cables,
   servo plugs, XT30. If a solution needs soldering, find another one.
2. **3.3 V logic everywhere.** The ESP32-S3 pins tolerate max 3.3 V. Never connect a
   5 V signal to a GPIO. Joysticks are powered from **3V3**, never from 5 V or VBUS.
3. **Use Arduino pin names only** (`D2`, `A0`, `LED_BUILTIN` …), never raw GPIO numbers.
   The Nano ESP32 remaps pins; symbolic names work in every pin-numbering mode.
4. **Analog inputs only on A0–A3** (ADC1). A6/A7 are on ADC2 and stop working while the
   radio is on. A4/A5 are reserved for I2C.
5. **Failsafe is mandatory** in the flight firmware: no valid control packet for
   `kLinkTimeoutMs` → throttle off, surfaces neutral (or stabilised glide).
6. **Safety:** motor/propeller tests only with the propeller removed. The ESC arms only
   with throttle at zero. LiPos are charged only in the LiPo bag.
7. **Weight:** the original target was **below 250 g** (Swiss rules: above 250 g a
   liability insurance is required). The flagship weighed **261 g** during the build,
   so the team took out the **required liability insurance** and signed the **SMV
   code of good practice** (ADR-017). Keep the plane as light as possible anyway.
8. **Deadlines:** test flights of the flagship on **5 Dec 2026** (postponed from
   29 Nov because of rain), print order for the documentation **6 Dec 2026** (printed
   7 Dec), submission incl. video **10 Dec 2026, 10:30**. Status in
   `docs/progress.md`. Prefer simple and working over clever.

## 4. System overview

```
 Ground station (Nano ESP32 #2)                 Flagship (Nano ESP32 #1)
 ┌──────────────────────────────┐   ESP-NOW    ┌──────────────────────────────────┐
 │ 2× analog joystick (A0–A3)   │ ──control──▶ │ ESC (throttle) D2                │
 │ buttons D2 (stab), D3 (arm)  │   2.4 GHz    │ Servo elevator D3, rudder D4     │
 │ USB ↔ laptop (CSV telemetry) │ ◀─telemetry─ │ I2C (Qwiic): IMU, baro, GPS      │
 └──────────────────────────────┘              │ Power: ESC BEC 5 V → VIN         │
                                               └──────────────────────────────────┘
```

- **Airframe layout:** high wing with dihedral, **rudder + elevator** (no ailerons),
  ~70 cm span, 15 cm chord. Rationale in `docs/decisions.md` (ADR-001).
- **Radio:** ESP-NOW between the two boards (no extra radio module). Packet format in
  `firmware/lib/protocol/`.
- **Framework:** Arduino core for ESP32 (2.0.x) via **PlatformIO**, edited in CLion.
- **Developer machine:** Linux (Miloh). Upload via USB/DFU needs udev rules, see
  `docs/dev-setup.md`.

## 5. Repository map

| Path | Content |
|---|---|
| `firmware/platformio.ini` | Build environments: `flight`, `ground`, `native` (unit tests on PC) |
| `firmware/src/flight/` | Flagship firmware |
| `firmware/src/ground/` | Ground station firmware |
| `firmware/lib/protocol/` | Shared radio packet definitions + CRC (pure C++, no Arduino) |
| `firmware/lib/control/` | Pure logic: stick mapping, PID, link watchdog (pure C++, unit tested) |
| `firmware/test/` | Unity unit tests, run on the PC with `pio test -e native` |
| `docs/` | All documentation (start with `docs/README.md`) |
| `tools/` | PC-side tools: range test summary, flight analysis with graphs (Python, standard library) |

## 6. How to work in this repo (mandatory)

1. **Small steps.** One feature at a time, each one testable on the bench.
2. **Pure logic goes into `firmware/lib/`** without any Arduino include, so it can be
   unit tested on the PC. Hardware access stays in `src/`.
3. **Every change in `lib/` gets unit tests** in `firmware/test/`. Run before committing:
   ```
   cd firmware
   pio test -e native
   pio run -e flight
   pio run -e ground
   ```
4. **Every hardware feature gets a bench test** in `docs/bench-tests.md`: what to wire,
   what to upload, what the expected result is, what to do if it fails.
5. **Keep the docs current in the same commit:**
   - `docs/progress.md` – status log and handover notes (what works, what's next,
     open problems). Update at the end of every session. This is how the next session
     (or another Claude) gets the context.
   - `docs/decisions.md` – every architecture or hardware decision with reason.
   - `docs/wiring.md` – every pin or wiring change.
   - `docs/ai-usage.md` – what was done with AI help (needed for the VA declaration).
6. **Comments explain *why*,** and introduce embedded concepts in plain words where
   they first appear. The students must be able to explain the code.
7. **Commits:** English, imperative, prefixed with the area, e.g.
   `flight: add link watchdog`, `docs: update wiring for servos`.
8. **Never claim something works on hardware unless Miloh tested it.** Mark untested
   code as such in `docs/progress.md`.

## 7. What the software must deliver for the VA goals

Summary (details: `docs/goals.md`):

- **Radio & range:** log RSSI and packet loss per second → range tests (≥ 5 per version),
  describe ≥ 3 interference sources.
- **Stabilisation:** toggle on/off from the ground station; log attitude, rates and
  surface commands for flights *with* and *without* stabilisation.
- **Flight data:** altitude (barometer), ground speed and distance (GPS), flight time.
- **Telemetry:** all of the above streamed to the ground and saved as CSV on the laptop;
  no backup log in the flagship's flash (dropped, ADR-016).

## 8. Current status

See `docs/progress.md`. Do not rely on this section for status.
