# Range test protocol (VA goal 1: remote control and radio)

Measurement protocol for the radio link of the flagship (ESP-NOW, stage-2 firmware).
VA requirement: **≥ 5 tests per version**, **≥ 3 interference sources** described and
evaluated (`goals.md` §1). How to run the tests: `bench-tests.md`, test **L2**.

Raw logs are stored in `data/range-tests/` (one file per test day). The tables below are
generated with `python3 tools/range_summary.py <logfile>` and pasted in.

## Set-up (fill in once per test day)

| Item | Value |
|---|---|
| Date, time | |
| Place (open field, describe) | |
| Weather | |
| Firmware (git commit) | |
| Radio channel | 1 (`protocol::kRadioChannel`) |
| Ground station | Nano ESP32 on the laptop's USB, height above ground: … m |
| Flagship | Nano ESP32 on battery, height above ground: … m, propeller off, **disarmed** |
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
| | | | | | | |

## Test 2 – Flagship on the ground (0 m)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| | | | | | | |

## Test 3 – Body in the way (carrier turns his back to the ground station)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| | | | | | | |

## Test 4 – Antenna orientation (board turned 90°, standing on its edge)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| | | | | | | |

## Test 5 – Wi-Fi nearby (2.4 GHz phone hotspot streaming video next to the ground station)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| | | | | | | |

## Results

| Test | Max. distance with < 10 % control loss | Distance of first `LOST` |
|---|---|---|
| 1 Reference | | |
| 2 On the ground | | |
| 3 Body | | |
| 4 Orientation | | |
| 5 Wi-Fi | | |

## Interference sources (≥ 3, described and evaluated)

For each: what it is, why it disturbs 2.4 GHz radio, what we measured (compare with
test 1), how much it matters for flying, what we do about it.

1. **Human body** (test 3): …
2. **Ground proximity** (test 2): …
3. **Antenna orientation** (test 4): …
4. **Other 2.4 GHz Wi-Fi** (test 5, phone hotspot): …

## Conclusion

Is the range enough for flying within sight (park flyer, ~100 m)? Safety margin?
