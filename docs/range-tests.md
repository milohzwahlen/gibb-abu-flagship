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
| How distance was measured | (tape / phone map app / field markings) |
| People | Miloh (laptop, marks), Ben (carries the flagship) |

## Columns

- **Plane RSSI**: signal strength of the ground station's packets, measured in the
  flagship (dBm; −30 = very strong, −90 = at the limit).
- **Control loss**: lost control packets (ground → flagship) in %. Above ~10 % the
  control gets jerky; at 500 ms without any packet the flagship goes to failsafe.
- **Ground RSSI** / **Telemetry loss**: the same for the way back (flagship → ground).
- **LOST s**: seconds without any telemetry on the ground (= link completely gone).

## Test 1 – Reference: line of sight, both at ~1 m, flagship facing the ground station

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

## Test 4 – Antenna orientation (flagship board turned 90°, standing on its edge)

| Mark | Seconds | Plane RSSI (dBm) | Control loss | Ground RSSI (dBm) | Telemetry loss | LOST s |
|---|---|---|---|---|---|---|
| | | | | | | |

## Test 5 – Wi-Fi nearby (ground station next to a building / busy Wi-Fi area)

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
4. **Other Wi-Fi networks** (test 5): …

## Conclusion

Is the range enough for flying within sight (park flyer, ~100 m)? Safety margin?
