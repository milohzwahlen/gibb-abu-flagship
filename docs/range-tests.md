# Range test protocol (VA goal 1: remote control and radio)

Measurement protocol for the radio link of the flagship (ESP-NOW, stage-2 firmware).
VA requirement: **≥ 5 tests per version**, **≥ 3 interference sources** described and
evaluated (`goals.md` §1). How to run the tests: `bench-tests.md`, test **L2**.

Raw logs are stored in `data/range-tests/`. The tables below are generated with
`python3 tools/range_summary.py data/range-tests/2026-11-29-feld-2.log` and pasted in.
`2026-11-29-feld-1.log` is an aborted first attempt (wrong marks) and is not evaluated.

## Set-up (fill in once per test day)

| Item | Value |
|---|---|
| Date, time | 29 Nov 2026, about 15:30–16:00 (log: 15:36–15:55) |
| Place (open field, describe) | Field in Gerlafingen, Azaleenstrasse at the bend into the Dahlienstrasse |
| Weather | Cloudy, 2 °C |
| Firmware (git commit) | `1cb044d` (stage 2, packet format v2) |
| Radio channel | 1 (`protocol::kRadioChannel`) |
| Ground station | Nano ESP32 on the laptop's USB, **inside a cardboard box** (like the final controller housing), height above ground: ~1 m |
| Flagship | Nano ESP32 on battery, **already built into the fuselage, behind 3D-printed parts** (realistic installation), height ~1 m (T2: on the ground), propeller off, **disarmed** |
| How distance was measured | Google Earth ruler tool: stations = landmarks at known distance from the ground station spot (list below) |
| People | Miloh (laptop, marks), Ben (carries the flagship) |

**Stations** (from Google Earth):

| Station | Landmark | Distance (m) |
|---|---|---|
| 1 | | |

**Method:** at every station all 5 tests are done one after the other (20 s each), so
the conditions (place, weather, battery) are the same for all tests at that distance.

## Columns

- **Plane RSSI**: signal strength of the ground station's packets, measured in the
  flagship (dBm; −30 = very strong, −90 = at the limit).
- **Control loss**: lost control packets (ground → flagship) in %. Above ~10 % the
  control gets jerky; at 500 ms without any packet the flagship goes to failsafe.
- **Ground RSSI** / **Telemetry loss**: the same for the way back (flagship → ground).
- **LOST s**: seconds without any telemetry on the ground (= link completely gone).

## Test 1 – Reference: line of sight, flagship at ~1 m, board flat, carrier facing the ground station

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| 10m T1 | 30 | -63 | 0.6 % | -62 | 1.0 % | 0 |
| 25m T1 | 27 | -69 | 0.4 % | -68 | 1.9 % | 0 |
| 50m T1 | 30 | -81 | 6.7 % | -80 | 18.9 % | 0 |
| 75m T1 | 33 | -83 | 4.7 % | -82 | 5.2 % | 0 |
| 100m T1 | 28 | -87 | 19.4 % | -85 | 74.0 % | 5 |
| 125m T1 | 43 | -89 | 11.7 % | -87 | 94.7 % | 35 |

## Test 2 – Flagship on the ground (0 m)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| 10m T2 | 33 | -66 | 0.6 % | -65 | 0.6 % | 0 |
| 25m T2 | 34 | -72 | 1.8 % | -72 | 2.4 % | 0 |
| 50m T2 | 32 | -81 | 3.8 % | -80 | 6.2 % | 0 |
| 75m T2 | 39 | -88 | 10.9 % | -87 | 11.3 % | 0 |
| 100m T2 | 33 | -89 | 24.9 % | -87 | 95.6 % | 26 |

## Test 3 – Body in the way (carrier turns his back to the ground station)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| 10m T3 | 37 | -72 | 0.5 % | -71 | 2.2 % | 0 |
| 25m T3 | 47 | -73 | 1.8 % | -72 | 1.5 % | 0 |
| 50m T3 | 34 | -78 | 3.9 % | -76 | 4.1 % | 0 |
| 75m T3 | 33 | -85 | 11.6 % | -84 | 11.8 % | 0 |
| 100m T3 | 41 | -83 | 3.4 % | -78 | 90.0 % | 31 |

## Test 4 – Antenna orientation (board turned 90°, standing on its edge)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| 10m T4 | 35 | -60 | 0.3 % | -59 | 4.6 % | 0 |
| 25m T4 | 31 | -71 | 0.3 % | -70 | 2.6 % | 0 |
| 50m T4 | 32 | -74 | 2.9 % | -73 | 4.1 % | 0 |
| 75m T4 | 36 | -73 | 2.9 % | -72 | 4.2 % | 0 |
| 100m T4 | 43 | -80 | 4.1 % | -78 | 16.6 % | 2 |

## Test 5 – Wi-Fi nearby (2.4 GHz phone hotspot streaming video next to the ground station)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| 10m T5 | 48 | -69 | 1.0 % | -68 | 14.0 % | 0 |
| 25m T5 | 57 | -79 | 3.0 % | -78 | 20.7 % | 0 |
| 50m T5 | 55 | -77 | 5.2 % | -76 | 8.0 % | 0 |
| 75m T5 | 114 | -81 | 13.6 % | -79 | 43.6 % | 16 |
| 100m T5 | 61 | -87 | 18.2 % | -86 | 61.0 % | 20 |

## Results

| Test | Max. distance with < 10 % control loss | Distance of first `LOST` |
|---|---|---|
| 1 Reference | 75 m (100 m: 19 %) | 100 m (5 s) |
| 2 On the ground | 50 m (75 m: 11 %) | 100 m (26 s) |
| 3 Body | 50 m (75 m: 12 %) | 100 m (31 s) |
| 4 Orientation | 100 m (all stations < 10 %) | 100 m (2 s) |
| 5 Wi-Fi | 50 m (75 m: 14 %) | 75 m (16 s) |
| Limit (T1 position) | – | `limit` mark: **119 m** (Google Earth); there 25 % control loss, 97 % telemetry loss |

## Observations (draft by Claude Code, 29 Nov 2026 – check, then rewrite in your own words)

1. **`LOST` means "no telemetry on the ground", not "no control in the plane".** At
   125 m the flagship still received 39–45 of 50 control packets per second (seen in
   the few telemetry packets that got through), while the ground received only 1
   telemetry packet per second. The control link (uplink) reaches further than the
   telemetry link (downlink).
2. **Uplink and downlink have the same RSSI but very different loss** (e.g. 100 m T1:
   −87 / −85 dBm, but 19 % vs 74 % loss). Two likely reasons:
   (a) the telemetry packet is longer (≈ 45 bytes vs 13 bytes) – the longer a packet
   is in the air, the higher the chance that a bit is disturbed;
   (b) the ground station sits directly at the laptop, whose own Wi-Fi radio and
   electronics add noise at the receiver.
3. **Interference acts at the receiver near its source:** with the hotspot next to the
   ground station (T5), telemetry loss at 10 m jumps from 1 % to 14 %, control loss only
   from 0.6 % to 1 %.
4. **Board on its edge (T4) is better than flat (T1) from 75 m on.** The PCB antenna of
   the Nano ESP32 does not send equally in all directions. Consequence: mount the board
   on its edge in the fuselage? (Verify with a repeat test.)
7. The test was done in the **real installation** (flagship board inside the fuselage
   behind 3D-printed parts, ground station in its cardboard box). The numbers are
   therefore realistic for flying, but part of the loss compared with "open boards"
   may come from the housings – a free-board reference was not measured.
5. Near the limit the values jump a lot between neighbouring positions (reflections,
   "multipath"), so single measurements at 100–125 m are uncertain.
6. At 10 m the RSSI is already about −63 dBm (−30 dBm at 1 m on the table): body,
   ground and orientation cost a lot even at short range.

## Interference sources (≥ 3, described and evaluated)

For each: what it is, why it disturbs 2.4 GHz radio, what we measured (compare with
test 1), how much it matters for flying, what we do about it.

1. **Human body** (test 3): …
2. **Ground proximity** (test 2): …
3. **Antenna orientation** (test 4): …
4. **Other 2.4 GHz Wi-Fi** (test 5, phone hotspot): …

## Conclusion

Decision (ADR-013): no second range test version, no long-range mode. Flights stay
within **50 m** of the ground station – the distance at which the control link had
< 10 % loss in every tested situation, a safety margin of more than 2× to the limit
(119 m). Range data in flight comes from the telemetry logs of the test flights.

(To complete in your own words: is that enough for the planned flights, and why?)
