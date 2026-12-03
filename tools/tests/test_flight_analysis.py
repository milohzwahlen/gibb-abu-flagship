"""Tests for tools/flight_analysis.py with a synthetic flight-day log.

Run from the repository root:
    python3 -m unittest discover -s tools/tests -v

The fake log imitates the ground station output: per-second CSV lines, 10 T lines per
second, header lines, marks, a broken line, a telemetry gap and a short arming on the
table. Flight 1 wobbles (stabilisation off), flight 2 is calm (stabilisation on).
"""

import math
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

import flight_analysis as fa  # noqa: E402

SECOND_HEADER = ",".join(fa.SECOND_HEADER)
T_HEADER = ",".join(fa.T_HEADER)
HOME_LAT, HOME_LON = 47.1700000, 7.5800000


def t_line(ms, seq, roll, pitch, armed, stab, thr, cmd_elev=0, cmd_rud=0, fix=1,
           north_m=0.0, speed=0.0):
    lat = HOME_LAT + north_m / 111195.0
    values = [ms, ms + 5000, seq, f"{roll:.2f}", f"{pitch:.2f}", "1.0", "-1.0", "0.0",
              "3.20", f"{speed:.2f}", f"{abs(north_m):.1f}", 9, 3 if fix else 0,
              f"{lat:.7f}", f"{HOME_LON:.7f}", -55, 50, 0, cmd_elev, cmd_rud, thr,
              cmd_elev, cmd_rud, thr, armed, stab, armed, 0, 1, 1, fix, stab]
    return "T," + ",".join(str(v) for v in values)


def second_line(s, armed, stab, thr, link="OK"):
    return (f"{s},{link},-55,50,0,-60,10,0,{armed},{stab},0,0,{thr},0,0,{thr},"
            f"{armed},{0 if link == 'OK' else 1}")


def build_log():
    lines = ["--- Terminal on /dev/ttyACM0 | 115200 8-N-1",
             "=== Flagship ground station ===", SECOND_HEADER, T_HEADER,
             "T,123,45,broken"]  # cut-off line at the start of the monitor
    seq = 0

    def flight(start_s, end_s, stab, amplitude, mark, gap=None, short=False):
        nonlocal seq
        lines.append(f"# mark,{start_s - 2},{mark}")
        lines.append("> ARMED")
        for tenth in range(start_s * 10, end_s * 10):
            t = tenth / 10
            since = t - start_s
            # throttle: 1 s motor check after 2 s, launch after 10 s
            thr = 400 if (2 <= since < 3 or (since >= 10 and not short)) else 0
            if gap and gap[0] <= t < gap[1]:
                pass  # telemetry lost: no T line
            else:
                wobble = amplitude * math.sin(2 * math.pi * 0.5 * t)
                centred = int(since) % 4 != 0  # every 4th second a stick input
                lines.append(t_line(int(t * 1000), seq, wobble, wobble / 2, 1, stab, thr,
                                    0 if centred else 300, 0 if centred else -200,
                                    north_m=max(0.0, since - 10) * 5,
                                    speed=5.0 if since >= 10 else 0.0))
            seq += 1
            if tenth % 10 == 9:
                link = "LOST" if gap and gap[0] <= t < gap[1] else "OK"
                lines.append(second_line(int(t), 1, stab, thr, link))
        lines.append("> DISARMED")
        lines.append(second_line(end_s, 0, stab, 0))

    for s in range(0, 8):
        lines.append(second_line(s, 0, 0, 0))
    flight(10, 16, 0, 1.0, "table test", short=True)       # 6 s: not a flight
    flight(30, 100, 0, 12.0, "flight 1 stab off")           # 60 s airborne
    for s in range(101, 120):
        lines.append(second_line(s, 0, 1, 0))
    flight(120, 200, 1, 3.0, "flight 2 stab on", gap=(150, 153))
    return "\n".join(lines) + "\n"


class FlightAnalysisTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.log = os.path.join(cls.tmp.name, "2026-12-05-flights.log")
        with open(cls.log, "w", encoding="utf-8") as f:
            f.write(build_log())
        samples, seconds, marks = fa.parse_logs([cls.log])
        cls.flights = fa.find_flights(samples, seconds, marks)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_two_flights_found_short_arming_ignored(self):
        self.assertEqual(2, len(self.flights))
        self.assertEqual(["flight 1 stab off", "flight 2 stab on"],
                         [f.label for f in self.flights])

    def test_launch_skips_motor_check_on_the_ground(self):
        f1 = self.flights[0]
        self.assertTrue(f1.launch_found)
        self.assertAlmostEqual(40.0, f1.launch, delta=0.15)   # armed 30 s + 10 s
        self.assertAlmostEqual(60.0, f1.stats["flight_time_s"], delta=0.5)

    def test_stabilised_flight_is_calmer(self):
        off = self.flights[0].stats["hands_off_off"]
        on = self.flights[1].stats["hands_off_on"]
        self.assertGreater(off["roll_std"], 3 * on["roll_std"])
        self.assertGreater(off["pitch_std"], 3 * on["pitch_std"])
        self.assertEqual(0, self.flights[0].stats["stab_on"]["n"])
        self.assertAlmostEqual(1.0, self.flights[1].stats["stab_share"])

    def test_telemetry_gap_and_loss(self):
        st = self.flights[1].stats
        self.assertAlmostEqual(3.1, st["longest_gap_s"], delta=0.15)
        self.assertAlmostEqual(100 * 30 / 700, st["tlm_loss_pct"], delta=0.5)
        self.assertEqual(3, st["lost_seconds"])
        self.assertEqual(0.0, self.flights[0].stats["tlm_loss_pct"])

    def test_gps_values(self):
        st = self.flights[0].stats
        self.assertAlmostEqual(5.0, st["speed_max_ms"])
        self.assertAlmostEqual(300.0, st["gps_path_m"], delta=3.0)  # 60 s at 5 m/s
        self.assertAlmostEqual(1.0, st["gps_fix_share"])

    def test_outputs_are_written(self):
        out = os.path.join(self.tmp.name, "out")
        self.assertEqual(0, fa.main([self.log, "--out", out]))
        for name in ["report.md", "index.html", "summary.csv", "flight-1.csv",
                     "flight-2.csv", "flight-1-attitude.svg", "flight-2-track.svg",
                     "stability-comparison.svg"]:
            self.assertTrue(os.path.exists(os.path.join(out, name)), name)
        with open(os.path.join(out, "report.md"), encoding="utf-8") as f:
            report = f.read()
        self.assertIn("flight 1 stab off", report)
        self.assertIn("Stabilisierung EIN – Knüppel in der Mitte", report)

    def test_ground_station_restart_starts_new_session(self):
        text = build_log()
        log = os.path.join(self.tmp.name, "restart.log")
        with open(log, "w", encoding="utf-8") as f:
            f.write(text + text)  # the same day twice: clock jumps back to 0
        flights = fa.find_flights(*fa.parse_logs([log]))
        self.assertEqual(4, len(flights))
        self.assertEqual([0, 0, 1, 1], [f.session for f in flights])

    def test_empty_log_gives_no_flights(self):
        log = os.path.join(self.tmp.name, "empty.log")
        with open(log, "w", encoding="utf-8") as f:
            f.write(SECOND_HEADER + "\n" + second_line(1, 0, 0, 0) + "\n")
        self.assertEqual(1, fa.main([log, "--out", os.path.join(self.tmp.name, "e")]))


if __name__ == "__main__":
    unittest.main()
