# VA goals and what the software must deliver

The VA (Vertiefungsarbeit) has seven agreed goals (signed 22 Oct 2026). Every goal
ends in a measurable result that goes into the written documentation and the video.
This file maps each goal to concrete requirements for this repository.

Deadlines: first flight of the flagship **29 Nov 2026**, documentation ready for
printing **3 Dec 2026**, submission 10 Dec 2026.

## 1. Remote control and radio (Fernsteuerung und Funk)

> Build an own remote control with microcontroller and radio module; range tests on
> the ground and in flight. Result: measurement protocol with **≥ 5 tests per version**,
> a **schematic** explaining how it works, **≥ 3 interference sources** described and
> evaluated.

Software requirements:
- Control link ground → flagship via ESP-NOW, ~50 packets/s.
- Flagship measures per second: **packets received, packets lost** (sequence numbers),
  **RSSI** (signal strength in dBm) and sends them back as telemetry.
- Ground station logs them with timestamp → CSV for the range test protocol.
- A "range test mode" on the ground station that prints a clear summary line per
  second (distance is measured with GPS or a tape measure).
- Failsafe behaviour is documented and demonstrable (link loss → motor off).

## 2. Sensors and automatic stabilisation (Sensorik und automatische Stabilisierung)

> Read sensor data, compute rudder/elevator corrections in own software, test flights
> **with and without** stabilisation, send sensor data to the ground. Result: data shown
> as **graphs**, comparison with **≥ 3 findings**.

Software requirements:
- IMU (LSM6DSV16X) → roll, pitch, rotation rates at ≥ 100 Hz.
- Stabilisation (PID) on roll (via rudder, thanks to the wing's dihedral) and pitch
  (via elevator). Pilot input stays active; the controller only adds corrections.
- **Toggle on/off from the ground station** (button D2) and log the state.
- Telemetry includes attitude, rates, pilot commands and actual surface outputs.
- Comparison plots: attitude variance with vs. without stabilisation.

## 3. Assembly and development (Zusammenbau und Weiterentwicklung)

> Flight tests with the same measures for every version (flight time, distance, flight
> behaviour), build diary. Result: timeline with **≥ 4 steps**, each backed by
> measurements, **≥ 3 problems with solution**.

Software requirements:
- Flight time and distance of the flagship from telemetry (GPS + uptime).
- `docs/progress.md` and Git history document problems and solutions on the software
  side (input for the "problems with solution" list).

## 4. Video documentation

No software requirement. Nice to have: plots and telemetry screenshots for the video.

## 5. Interview

No software requirement. The interview (KW 47, teacher with model flying experience)
gives ≥ 6 requirements for the build – record those that affect the software in
`decisions.md`.

## 6. Aerodynamics and physics (Aerodynamik und Physik)

> Estimate/compute mass and lift per variant, standardised test flights measuring
> flight time, distance and stability. Result: graphical comparison of the variants,
> **≥ 3 findings** about what the final model must fulfil.

Software requirements:
- Flagship telemetry provides flight time, distance (GPS), altitude (barometer),
  speed (GPS) and stability (attitude variance) – same measures as for the other
  variants where possible.
- PC tool to turn the CSV logs into plots (`tools/`, planned).

## 7. Modelling and 3D printing

> ≥ 2 own sketches → CAD → print → load test → ≥ 1 optimisation iteration.

**Dropped as of 21 Nov 2026** – the flagship is built from balsa only (ADR-009).
This goal is part of the signed goal agreement: the change must be justified and
approved by the ABU teacher (see ADR-009). No software requirements.

## Telemetry fields (summary)

| Field | Source | Goal |
|---|---|---|
| uptime | flagship clock | 3, 6 |
| roll, pitch, rates | IMU | 2, 6 |
| altitude | barometer | 6 |
| ground speed, distance from home | GPS | 3, 6 |
| GPS satellites | GPS | data quality |
| RSSI, packets lost | radio | 1 |
| pilot commands, surface outputs, throttle | firmware | 2 |
| stabilisation on/off, armed | firmware | 2, safety |
