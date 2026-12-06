#!/usr/bin/env python3
"""Analyse the test flights from a ground station log and draw the graphs for the VA.

Input: the log file(s) recorded with `pio device monitor -f log2file` on the ground
station during a flight day (see docs/bench-tests.md, P1). The file contains
    - one CSV line per second (link state, armed as sent by the ground station, ...)
    - one `T,` line per telemetry packet (10 per second): attitude, rates, altitude,
      GPS, radio, stick commands, surface outputs, status flags
    - `# mark,<time_s>,<text>` lines typed by the co-pilot (e.g. "flight 1 stab off")

How the flights are found:
    - A flight is one period in which the ground station was ARMED (per-second lines).
      Periods shorter than MIN_ARMED_S (e.g. a short arming on the table) are skipped.
    - Its name is the last mark typed before (or up to 10 s after) arming.
    - The graphs start at the launch: the first moment the throttle stays above 0 for
      at least LAUNCH_HOLD_S (so a short motor check on the ground does not count),
      and end with the disarm.
    - The numbers only use the time IN THE AIR: from the throw (first rotation faster
      than THROW_RATE_DPS) until the plane lies still (all rotations below
      REST_RATE_DPS for REST_HOLD_S) - so the time on the ground after a landing or a
      crash does not count. Without a clear throw, launch to disarm is used.

What is computed per flight (airborne part):
    flight time, max altitude, max speed, max distance from home, GPS path length,
    telemetry received / expected, longest gap, RSSI, control packet loss,
    share of time with stabilisation active, and the stability measures:
    standard deviation of roll and pitch and RMS of the roll / pitch rates - once for
    all samples and once only for samples with the sticks centred ("hands off").
    The hands-off values are the fair comparison with vs. without stabilisation: the
    pilot's own inputs are not mixed in.

Output (in data/flights/<log name>/ by default):
    report.md      tables to copy into the documentation, links to the graphs
    index.html     the same, open in a browser
    summary.csv    one line per flight (for a spreadsheet)
    flight-<n>.csv the T lines of the airborne part of flight n
    *.svg          graphs (open in a browser, insert into Word / LibreOffice)

Usage:
    python3 tools/flight_analysis.py data/flights/2026-12-05-flights.log
    python3 tools/flight_analysis.py <log> [<log> ...] --out <folder>
    python3 tools/flight_analysis_all.py      (all logs in data/flights/ together)

Several logs (e.g. one per flight day) are analysed together: flights are numbered
through all files in the given order, the column "Log" says which file a flight is in.

Only the Python standard library is used (no installation needed).
The code is English like the rest of the repository; the generated report and graphs
are German because they go into the German VA documentation.
"""

import argparse
import csv
import html
import math
import os
import sys
from dataclasses import dataclass, field

# Column names of the T lines (stage 4). Used until a header line appears in the log.
T_HEADER = ("T,ground_ms,plane_ms,seq,roll_deg,pitch_deg,p_dps,q_dps,r_dps,alt_m,speed_ms,"
            "home_m,sats,fix,lat,lon,rssi_dbm,ctrl_rx,ctrl_lost,cmd_elev,cmd_rud,cmd_thr,"
            "out_elev,out_rud,out_thr,armed,stab,motor_enabled,failsafe,imu_ok,baro_ok,gps_fix,"
            "stab_active").split(",")
# Column names of the per-second lines.
SECOND_HEADER = ("time_s,link,ctrl_rssi_dbm,ctrl_rx,ctrl_lost,tlm_rssi_dbm,tlm_rx,tlm_lost,"
                 "armed,stab,cmd_elev,cmd_rud,cmd_thr,out_elev,out_rud,out_thr,"
                 "motor_enabled,failsafe").split(",")

MIN_ARMED_S = 10          # shorter armed periods are not flights
LAUNCH_HOLD_S = 5.0       # throttle above 0 for this long = launch
STICK_CENTRED = 50        # |command| below this = stick released (of 1000)
TELEMETRY_RATE_HZ = 10    # T lines per second when nothing is lost
SESSION_JUMP_S = 5        # ground clock going back by more = ground station restarted
THROW_RATE_DPS = 45.0     # a rotation faster than this after the launch = the throw
REST_RATE_DPS = 8.0       # all rotations slower than this ...
REST_HOLD_S = 1.5         # ... for this long = the plane lies still (landed / crashed)


@dataclass
class Sample:
    """One T line (one telemetry packet)."""
    t: float            # ground station time in seconds
    v: dict             # column name -> number


@dataclass
class Flight:
    number: int
    label: str
    session: int
    armed_start: float
    armed_end: float
    samples: list = field(default_factory=list)   # airborne part only
    seconds: list = field(default_factory=list)   # per-second lines while armed
    launch: float = 0.0
    launch_found: bool = True
    stats: dict = field(default_factory=dict)
    air_start: float = 0.0                        # throw
    air_end: float = 0.0                          # landing / crash (plane lies still)
    air_found: bool = True
    air: list = field(default_factory=list)       # samples between throw and landing
    source: str = ""                              # log file name (flight day)


# --------------------------------------------------------------------------- parsing

def to_number(text):
    try:
        return float(text) if "." in text else int(text)
    except ValueError:
        return text


def parse_logs(paths):
    """Read all files in the given order (e.g. one per flight day). Returns
    (samples, seconds, marks, session_files). Every entry carries a session number. A
    new session starts with every file and whenever the ground station was restarted
    within a file (its clock starts again at 0). session_files[n] = file of session n."""
    samples, seconds, marks, session_files = [], [], [], []
    t_header, s_header = T_HEADER, SECOND_HEADER
    session, last_t = -1, None

    def clock(t):
        nonlocal session, last_t
        if last_t is not None and t < last_t - SESSION_JUMP_S:
            session += 1
            session_files.append(session_files[-1])
        last_t = t
        return session

    for path in paths:
        session += 1  # every file is a new session: its clock has nothing to do
        last_t = None  # with the one of the file before
        session_files.append(os.path.splitext(os.path.basename(path))[0])
        with open(path, encoding="utf-8", errors="replace") as f:
            for raw in f:
                line = raw.strip()
                if line.startswith("T,ground_ms"):
                    t_header = line.split(",")
                elif line.startswith("time_s,"):
                    s_header = line.split(",")
                elif line.startswith("# mark,"):
                    parts = line.split(",", 2)
                    if len(parts) == 3 and parts[1].isdigit():
                        t = float(parts[1])
                        marks.append((clock(t), t, parts[2].strip()))
                elif line.startswith("T,"):
                    values = line.split(",")
                    if len(values) > len(t_header) or len(values) < 30:
                        continue  # broken line (e.g. cut off when the monitor started)
                    v = {name: to_number(x) for name, x in zip(t_header[1:], values[1:])}
                    if not isinstance(v.get("ground_ms"), int):
                        continue
                    t = v["ground_ms"] / 1000.0
                    v.setdefault("stab_active", 0)  # logs from before stage 4
                    samples.append((clock(t), Sample(t, v)))
                elif line[:1].isdigit():
                    values = next(csv.reader([line]))
                    if len(values) != len(s_header):
                        continue
                    v = {name: to_number(x) for name, x in zip(s_header, values)}
                    if not isinstance(v.get("time_s"), int):
                        continue
                    seconds.append((clock(v["time_s"]), v))
                # everything else (banner, "> ARMED", status text) is ignored
    return samples, seconds, marks, session_files


def find_flights(samples, seconds, marks, session_files=None):
    """Split the log into flights (armed periods) and cut out the airborne part."""
    flights = []
    sessions = sorted({s for s, _ in seconds} | {s for s, _ in samples})
    for session in sessions:
        secs = [v for s, v in seconds if s == session]
        periods, start, prev = [], None, None
        for v in secs:
            if v["armed"] == 1 and start is None:
                start = v["time_s"]
            elif v["armed"] != 1 and start is not None:
                periods.append((start, v["time_s"]))
                start = None
            prev = v
        if start is not None and prev is not None:
            periods.append((start, prev["time_s"] + 1))

        session_samples = [smp for s, smp in samples if s == session]
        session_marks = [(t, text) for s, t, text in marks if s == session]
        previous_end = -1.0
        for armed_start, armed_end in periods:
            if armed_end - armed_start < MIN_ARMED_S:
                continue  # e.g. armed and disarmed again on the ground: keep the mark
            label = None
            for t, text in session_marks:
                if previous_end < t <= armed_start + 10:
                    label = text  # the last fitting mark wins
            number = len(flights) + 1
            flight = Flight(number, label or f"Flug {number}", session,
                            armed_start, armed_end)
            if session_files and session < len(session_files):
                flight.source = session_files[session]
            flight.seconds = [v for v in secs if armed_start <= v["time_s"] < armed_end]
            armed_samples = [smp for smp in session_samples
                             if armed_start <= smp.t < armed_end + 1]
            flight.launch, flight.launch_found = find_launch(armed_samples, armed_start)
            flight.samples = [smp for smp in armed_samples if smp.t >= flight.launch]
            flight.air_start, flight.air_end, flight.air_found = find_airborne(
                flight.samples, flight.launch, armed_end)
            flight.air = [smp for smp in flight.samples
                          if flight.air_start <= smp.t <= flight.air_end]
            flight.stats = compute_stats(flight)
            flights.append(flight)
            previous_end = armed_end
    return flights


def find_launch(samples, fallback):
    """First time the throttle command stays above 0 for LAUNCH_HOLD_S."""
    run_start = None
    for smp in samples:
        if smp.v["cmd_thr"] > 0:
            if run_start is None:
                run_start = smp.t
            if smp.t - run_start >= LAUNCH_HOLD_S:
                return run_start, True
        else:
            run_start = None
    return fallback, False


def find_airborne(samples, launch, disarm):
    """Time in the air: from the throw (first rotation faster than THROW_RATE_DPS)
    until the plane lies still (all rotations below REST_RATE_DPS for REST_HOLD_S).
    The ground time after a landing or crash (until the disarm) is not counted.
    Returns (start, end, found); without a clear throw: (launch, disarm, False)."""
    def fastest(smp):
        return max(abs(smp.v["p_dps"]), abs(smp.v["q_dps"]), abs(smp.v["r_dps"]))

    start = next((smp.t for smp in samples if fastest(smp) > THROW_RATE_DPS), None)
    if start is None:
        return launch, disarm, False
    rest_since = None
    for smp in samples:
        if smp.t <= start:
            continue
        if fastest(smp) < REST_RATE_DPS:
            if rest_since is None:
                rest_since = smp.t
            if smp.t - rest_since >= REST_HOLD_S:
                return start, rest_since, True
        else:
            rest_since = None
    return start, disarm, True


# --------------------------------------------------------------------------- statistics

def mean(xs):
    return sum(xs) / len(xs) if xs else None


def std(xs):
    if len(xs) < 2:
        return None
    m = mean(xs)
    return math.sqrt(sum((x - m) ** 2 for x in xs) / (len(xs) - 1))


def rms(xs):
    return math.sqrt(sum(x * x for x in xs) / len(xs)) if xs else None


def gps_xy(lat, lon, home_lat, home_lon):
    """Metres east / north of home (flat earth, fine for a few km)."""
    r = 6371000.0
    x = math.radians(lon - home_lon) * r * math.cos(math.radians((lat + home_lat) / 2))
    y = math.radians(lat - home_lat) * r
    return x, y


def stability(samples):
    """Standard deviation of roll / pitch and RMS of the rates p / q."""
    return {
        "n": len(samples),
        "roll_std": std([s.v["roll_deg"] for s in samples]),
        "pitch_std": std([s.v["pitch_deg"] for s in samples]),
        "p_rms": rms([s.v["p_dps"] for s in samples]),
        "q_rms": rms([s.v["q_dps"] for s in samples]),
    }


def hands_off(samples):
    return [s for s in samples
            if abs(s.v["cmd_elev"]) < STICK_CENTRED and abs(s.v["cmd_rud"]) < STICK_CENTRED]


def compute_stats(flight):
    smp = flight.air  # only the time in the air
    st = {}
    duration = (flight.air_end - flight.air_start) if smp else 0.0
    st["flight_time_s"] = duration
    st["armed_time_s"] = flight.armed_end - flight.armed_start
    if not smp:
        return st
    st["alt_max_m"] = max(s.v["alt_m"] for s in smp)
    fixed = [s for s in smp if s.v["gps_fix"] == 1]
    st["gps_fix_share"] = len(fixed) / len(smp)
    st["speed_max_ms"] = max((s.v["speed_ms"] for s in fixed), default=None)
    st["speed_mean_ms"] = mean([s.v["speed_ms"] for s in fixed])
    st["home_max_m"] = max((s.v["home_m"] for s in fixed), default=None)
    path = 0.0
    for a, b in zip(fixed, fixed[1:]):
        if b.v["speed_ms"] >= 1.0:  # standing still: only GPS noise
            ax, ay = gps_xy(a.v["lat"], a.v["lon"], fixed[0].v["lat"], fixed[0].v["lon"])
            bx, by = gps_xy(b.v["lat"], b.v["lon"], fixed[0].v["lat"], fixed[0].v["lon"])
            path += math.hypot(bx - ax, by - ay)
    st["gps_path_m"] = path if fixed else None

    # Radio
    expected = max(1, round(duration * TELEMETRY_RATE_HZ))
    st["tlm_received"] = len(smp)
    st["tlm_expected"] = expected
    st["tlm_loss_pct"] = max(0.0, 100.0 * (1 - len(smp) / expected))
    times = [flight.air_start] + [s.t for s in smp] + [flight.air_end]
    st["longest_gap_s"] = max(b - a for a, b in zip(times, times[1:]))
    rssi = [s.v["rssi_dbm"] for s in smp if s.v["rssi_dbm"] != 0]
    st["rssi_min_dbm"] = min(rssi) if rssi else None
    st["rssi_mean_dbm"] = mean(rssi)
    secs = [v for v in flight.seconds
            if v["time_s"] + 1 > flight.air_start and v["time_s"] < flight.air_end]
    rx = sum(v["ctrl_rx"] for v in secs if v["link"] == "OK")
    lost = sum(v["ctrl_lost"] for v in secs if v["link"] == "OK")
    st["ctrl_loss_pct"] = 100.0 * lost / (rx + lost) if rx + lost else None
    st["lost_seconds"] = sum(1 for v in secs if v["link"] != "OK")
    st["failsafe_samples"] = sum(1 for s in smp if s.v["failsafe"] == 1)

    # Stabilisation
    on = [s for s in smp if s.v["stab_active"] == 1]
    off = [s for s in smp if s.v["stab_active"] != 1]
    st["stab_share"] = len(on) / len(smp)
    st["all"] = stability(smp)
    st["stab_on"] = stability(on)
    st["stab_off"] = stability(off)
    st["hands_off_on"] = stability(hands_off(on))
    st["hands_off_off"] = stability(hands_off(off))
    return st


def pooled(flights, key):
    """Stability over all samples of all flights for one group (e.g. hands-off, stab on)."""
    selected = []
    for f in flights:
        on = [s for s in f.air if s.v["stab_active"] == 1]
        off = [s for s in f.air if s.v["stab_active"] != 1]
        selected += {"on": on, "off": off,
                     "hands_off_on": hands_off(on), "hands_off_off": hands_off(off)}[key]
    return stability(selected)


# --------------------------------------------------------------------------- SVG graphs
#
# Small hand-made SVG writer: a line chart (several series over time) and a bar chart.
# SVG is a text format for vector graphics; browsers, Word and LibreOffice can show it,
# and it stays sharp when printed.

COLOURS = ["#1f77b4", "#d62728", "#2ca02c", "#9467bd", "#ff7f0e", "#17becf"]
W, H = 900, 300
ML, MR, MT, MB = 60, 20, 44, 44   # margins: left, right, top, bottom


def nice_ticks(lo, hi, count=6):
    if hi <= lo:
        hi = lo + 1
    raw = (hi - lo) / count
    mag = 10 ** math.floor(math.log10(raw))
    step = min((m * mag for m in (1, 2, 5, 10) if m * mag >= raw), default=raw)
    start = math.floor(lo / step) * step
    ticks = [round(start, 10)]
    while ticks[-1] < hi - step * 0.001:  # the last tick must reach the highest value
        ticks.append(round(ticks[-1] + step, 10))
    return ticks


def esc(text):
    return html.escape(str(text))


def line_chart(path, title, series, y_label, shade=None, x_label="Zeit seit dem Start (s)",
               markers=None):
    """series: list of (name, [(x, y), ...]). Gaps > 0.5 s in x break the line.
    shade: list of (x_from, x_to) drawn as a light background (stabilisation active).
    markers: list of (x, text) drawn as dashed vertical lines (throw, landing)."""
    points = [p for _, pts in series for p in pts if p[1] is not None]
    if not points:
        return False
    xs = [p[0] for p in points]
    ys = [p[1] for p in points]
    x_ticks = nice_ticks(min(xs), max(xs))
    y_ticks = nice_ticks(min(ys), max(ys))
    x0, x1 = x_ticks[0], x_ticks[-1]
    y0, y1 = y_ticks[0], y_ticks[-1]

    def sx(x):
        return ML + (x - x0) / (x1 - x0 or 1) * (W - ML - MR)

    def sy(y):
        return H - MB - (y - y0) / (y1 - y0 or 1) * (H - MT - MB)

    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" '
           f'viewBox="0 0 {W} {H}" font-family="sans-serif" font-size="12">',
           f'<rect width="{W}" height="{H}" fill="white"/>',
           f'<text x="{ML}" y="20" font-size="14" font-weight="bold">{esc(title)}</text>']
    for a, b in shade or []:
        out.append(f'<rect x="{sx(max(a, x0)):.1f}" y="{MT}" '
                   f'width="{max(0.0, sx(min(b, x1)) - sx(max(a, x0))):.1f}" '
                   f'height="{H - MT - MB}" fill="#2ca02c" fill-opacity="0.12"/>')
    for t in y_ticks:
        out.append(f'<line x1="{ML}" x2="{W - MR}" y1="{sy(t):.1f}" y2="{sy(t):.1f}" '
                   f'stroke="#ddd"/><text x="{ML - 6}" y="{sy(t) + 4:.1f}" '
                   f'text-anchor="end">{t:g}</text>')
    for t in x_ticks:
        out.append(f'<line x1="{sx(t):.1f}" x2="{sx(t):.1f}" y1="{MT}" y2="{H - MB}" '
                   f'stroke="#eee"/><text x="{sx(t):.1f}" y="{H - MB + 16}" '
                   f'text-anchor="middle">{t:g}</text>')
    out.append(f'<rect x="{ML}" y="{MT}" width="{W - ML - MR}" height="{H - MT - MB}" '
               f'fill="none" stroke="#888"/>')
    for x, text in markers or []:
        if x0 <= x <= x1:
            out.append(f'<line x1="{sx(x):.1f}" x2="{sx(x):.1f}" y1="{MT}" y2="{H - MB}" '
                       f'stroke="#555" stroke-dasharray="5 4"/>'
                       f'<text x="{sx(x) + 4:.1f}" y="{H - MB - 6}" fill="#555">'
                       f'{esc(text)}</text>')
    out.append(f'<text x="{(ML + W - MR) / 2}" y="{H - 6}" text-anchor="middle">'
               f'{esc(x_label)}</text>')
    out.append(f'<text x="14" y="{(MT + H - MB) / 2}" text-anchor="middle" '
               f'transform="rotate(-90 14 {(MT + H - MB) / 2})">{esc(y_label)}</text>')
    legend_x = W - MR
    for i, (name, pts) in reversed(list(enumerate(series))):
        colour = COLOURS[i % len(COLOURS)]
        segments, current, last_x = [], [], None
        for x, y in pts:
            if y is None or (last_x is not None and x - last_x > 0.5):
                if len(current) > 1:
                    segments.append(current)
                current = []
            if y is not None:
                current.append(f"{sx(x):.1f},{sy(y):.1f}")
            last_x = x
        if len(current) > 1:
            segments.append(current)
        for seg in segments:
            out.append(f'<polyline fill="none" stroke="{colour}" stroke-width="1.4" '
                       f'points="{" ".join(seg)}"/>')
        out.append(f'<text x="{legend_x}" y="{MT - 8}" text-anchor="end" '
                   f'fill="{colour}" font-weight="bold">{esc(name)}</text>')
        legend_x -= 7 * len(name) + 18
    if shade:
        out.append(f'<text x="{ML}" y="{H - MB + 30}" fill="#2ca02c">'
                   f'grüner Hintergrund = Stabilisierung aktiv</text>')
    out.append("</svg>")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    return True


def track_chart(path, title, flight):
    """GPS track seen from above, home at (0, 0), same scale on both axes."""
    fixed = [s for s in flight.samples if s.v["gps_fix"] == 1]
    if len(fixed) < 2:
        return False
    hx, hy = fixed[0].v["lat"], fixed[0].v["lon"]
    pts = [gps_xy(s.v["lat"], s.v["lon"], hx, hy) for s in fixed]
    span = max(10.0, max(max(abs(x), abs(y)) for x, y in pts))
    ticks = nice_ticks(-span, span)
    lo, hi = ticks[0], ticks[-1]
    size = 420

    def sx(x):
        return ML + (x - lo) / (hi - lo) * (size - ML - MR)

    def sy(y):
        return size - MB - (y - lo) / (hi - lo) * (size - MT - MB)

    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" '
           f'viewBox="0 0 {size} {size}" font-family="sans-serif" font-size="12">',
           f'<rect width="{size}" height="{size}" fill="white"/>',
           f'<text x="{ML}" y="20" font-size="14" font-weight="bold">{esc(title)}</text>']
    for t in ticks:
        out.append(f'<line x1="{ML}" x2="{size - MR}" y1="{sy(t):.1f}" y2="{sy(t):.1f}" '
                   f'stroke="#eee"/><text x="{ML - 6}" y="{sy(t) + 4:.1f}" '
                   f'text-anchor="end">{t:g}</text>')
        out.append(f'<line x1="{sx(t):.1f}" x2="{sx(t):.1f}" y1="{MT}" y2="{size - MB}" '
                   f'stroke="#eee"/><text x="{sx(t):.1f}" y="{size - MB + 16}" '
                   f'text-anchor="middle">{t:g}</text>')
    # 50 m circle: the agreed flight area (ADR-013)
    r = (sx(50) - sx(0))
    out.append(f'<circle cx="{sx(0):.1f}" cy="{sy(0):.1f}" r="{r:.1f}" fill="none" '
               f'stroke="#d62728" stroke-dasharray="4 4"/>')
    out.append(f'<polyline fill="none" stroke="{COLOURS[0]}" stroke-width="1.5" points="'
               + " ".join(f"{sx(x):.1f},{sy(y):.1f}" for x, y in pts) + '"/>')
    out.append(f'<circle cx="{sx(0):.1f}" cy="{sy(0):.1f}" r="4" fill="black"/>')
    out.append(f'<text x="{size - MR}" y="{MT + 14}" text-anchor="end">schwarzer Punkt = Start, '
               f'roter Kreis = 50 m</text>')
    out.append(f'<text x="{(ML + size - MR) / 2}" y="{size - 6}" text-anchor="middle">'
               f'Osten (m)</text>')
    out.append(f'<text x="14" y="{size / 2}" text-anchor="middle" '
               f'transform="rotate(-90 14 {size / 2})">Norden (m)</text>')
    out.append("</svg>")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    return True


def bar_chart(path, title, groups, labels, y_label):
    """groups: list of (group name, [value per label]). Draws grouped bars."""
    values = [v for _, vals in groups for v in vals if v is not None]
    if not values:
        return False
    ticks = nice_ticks(0, max(values))
    top = ticks[-1]
    width = 720
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{H}" '
           f'viewBox="0 0 {width} {H}" font-family="sans-serif" font-size="12">',
           f'<rect width="{width}" height="{H}" fill="white"/>',
           f'<text x="{ML}" y="20" font-size="14" font-weight="bold">{esc(title)}</text>']

    def sy(y):
        return H - MB - y / (top or 1) * (H - MT - MB)

    for t in ticks:
        out.append(f'<line x1="{ML}" x2="{width - MR}" y1="{sy(t):.1f}" y2="{sy(t):.1f}" '
                   f'stroke="#ddd"/><text x="{ML - 6}" y="{sy(t) + 4:.1f}" '
                   f'text-anchor="end">{t:g}</text>')
    slot = (width - ML - MR) / len(groups)
    bar = slot / (len(labels) + 1)
    for g, (name, vals) in enumerate(groups):
        for i, v in enumerate(vals):
            if v is None:
                continue
            x = ML + g * slot + bar * (i + 0.5)
            out.append(f'<rect x="{x:.1f}" y="{sy(v):.1f}" width="{bar * 0.9:.1f}" '
                       f'height="{H - MB - sy(v):.1f}" fill="{COLOURS[i]}"/>')
            out.append(f'<text x="{x + bar * 0.45:.1f}" y="{sy(v) - 4:.1f}" '
                       f'text-anchor="middle">{v:.1f}</text>')
        out.append(f'<text x="{ML + g * slot + slot / 2:.1f}" y="{H - MB + 16}" '
                   f'text-anchor="middle">{esc(name)}</text>')
    for i, label in enumerate(labels):
        out.append(f'<text x="{width - MR}" y="{MT + 16 + 16 * i}" text-anchor="end" '
                   f'fill="{COLOURS[i]}">{esc(label)}</text>')
    out.append(f'<text x="14" y="{H / 2}" text-anchor="middle" '
               f'transform="rotate(-90 14 {H / 2})">{esc(y_label)}</text>')
    out.append("</svg>")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    return True


def stab_regions(flight):
    """Time ranges (relative to launch) in which the stabilisation was active."""
    regions, start, last = [], None, None
    for s in flight.samples:
        x = s.t - flight.launch
        if s.v["stab_active"] == 1 and start is None:
            start = x
        elif s.v["stab_active"] != 1 and start is not None:
            regions.append((start, x))
            start = None
        last = x
    if start is not None:
        regions.append((start, last))
    return regions


def flight_graphs(flight, out_dir):
    n = flight.number
    rel = [(s.t - flight.launch, s) for s in flight.samples]
    shade = stab_regions(flight)
    name = f"Flug {n} ({flight.label})"
    files = []

    def series(col, label=None):
        return (label or col, [(x, s.v[col]) for x, s in rel])

    def gps_series(col, label):
        return (label, [(x, s.v[col] if s.v["gps_fix"] == 1 else None) for x, s in rel])

    charts = [
        (f"flight-{n}-attitude.svg", f"{name}: Fluglage",
         [series("roll_deg", "Rollwinkel (°)"), series("pitch_deg", "Nickwinkel (°)")], "Grad"),
        (f"flight-{n}-rates.svg", f"{name}: Drehraten",
         [series("p_dps", "p Rollrate"), series("q_dps", "q Nickrate"),
          series("r_dps", "r Gierrate")], "°/s"),
        (f"flight-{n}-elevator.svg", f"{name}: Höhenruder – Knüppel und Servo",
         [series("cmd_elev", "Knüppel (cmd)"), series("out_elev", "Servo (out)")],
         "Befehl (-1000..1000)"),
        (f"flight-{n}-rudder.svg", f"{name}: Seitenruder – Knüppel und Servo",
         [series("cmd_rud", "Knüppel (cmd)"), series("out_rud", "Servo (out)")],
         "Befehl (-1000..1000)"),
        (f"flight-{n}-altitude.svg", f"{name}: Höhe über dem Startpunkt (Barometer)",
         [series("alt_m", "Höhe (m)")], "m"),
        (f"flight-{n}-speed.svg", f"{name}: Geschwindigkeit über Grund (GPS)",
         [gps_series("speed_ms", "Geschwindigkeit (m/s)")], "m/s"),
        (f"flight-{n}-distance.svg", f"{name}: Distanz zum Startpunkt (GPS)",
         [gps_series("home_m", "Distanz (m)")], "m"),
        (f"flight-{n}-rssi.svg", f"{name}: Signalstärke beim Flugzeug",
         [series("rssi_dbm", "RSSI (dBm)")], "dBm"),
        (f"flight-{n}-packet-loss.svg", f"{name}: verlorene Steuerpakete pro Sekunde",
         [series("ctrl_lost", "verloren von 50 pro Sekunde")], "Pakete"),
        (f"flight-{n}-throttle.svg", f"{name}: Gas",
         [series("cmd_thr", "Gas (0..1000)")], "Befehl"),
    ]
    markers = []
    if flight.air_found:
        markers = [(flight.air_start - flight.launch, "Wurf"),
                   (flight.air_end - flight.launch, "Landung / Aufprall")]
    for filename, title, ser, ylab in charts:
        if line_chart(os.path.join(out_dir, filename), title, ser, ylab, shade,
                      markers=markers):
            files.append(filename)
    track = f"flight-{n}-track.svg"
    if track_chart(os.path.join(out_dir, track), f"{name}: GPS-Flugspur", flight):
        files.append(track)
    return files


# --------------------------------------------------------------------------- report

def fmt(value, digits=1, unit=""):
    if value is None:
        return "–"
    if isinstance(value, float):
        return f"{value:.{digits}f}{unit}"
    return f"{value}{unit}"


def summary_rows(flights):
    rows = []
    for f in flights:
        st = f.stats
        rows.append({
            "flight": f.number, "label": f.label, "log": f.source,
            "flight_time_s": fmt(st.get("flight_time_s"), 1),
            "alt_max_m": fmt(st.get("alt_max_m")),
            "speed_max_ms": fmt(st.get("speed_max_ms")),
            "home_max_m": fmt(st.get("home_max_m")),
            "gps_path_m": fmt(st.get("gps_path_m"), 0),
            "gps_fix_pct": fmt(100 * st["gps_fix_share"], 0) if "gps_fix_share" in st else "–",
            "stab_active_pct": fmt(100 * st["stab_share"], 0) if "stab_share" in st else "–",
            "tlm_loss_pct": fmt(st.get("tlm_loss_pct")),
            "longest_gap_s": fmt(st.get("longest_gap_s")),
            "ctrl_loss_pct": fmt(st.get("ctrl_loss_pct")),
            "rssi_min_dbm": fmt(st.get("rssi_min_dbm")),
            "rssi_mean_dbm": fmt(st.get("rssi_mean_dbm"), 0),
            "roll_std_deg": fmt(st.get("all", {}).get("roll_std")),
            "pitch_std_deg": fmt(st.get("all", {}).get("pitch_std")),
        })
    return rows


def markdown_table(rows, columns):
    lines = ["| " + " | ".join(title for _, title in columns) + " |",
             "|" + "---|" * len(columns)]
    for r in rows:
        lines.append("| " + " | ".join(str(r[key]) for key, _ in columns) + " |")
    return "\n".join(lines)


# Table titles in German: the analysis goes into the German VA documentation.
SUMMARY_COLUMNS = [
    ("flight", "#"), ("label", "Flug"), ("log", "Log"), ("flight_time_s", "Flugzeit (s)"),
    ("alt_max_m", "Max. Höhe (m)"), ("speed_max_ms", "Max. Geschw. (m/s)"),
    ("home_max_m", "Max. Distanz (m)"), ("gps_path_m", "GPS-Strecke (m)"),
    ("gps_fix_pct", "GPS-Fix %"), ("stab_active_pct", "Stabilisierung %"),
]
RADIO_COLUMNS = [
    ("flight", "#"), ("label", "Flug"), ("tlm_loss_pct", "Telemetrie-Verlust %"),
    ("longest_gap_s", "Längste Lücke (s)"), ("ctrl_loss_pct", "Steuerpaket-Verlust %"),
    ("rssi_min_dbm", "RSSI min. (dBm)"), ("rssi_mean_dbm", "RSSI Mittel (dBm)"),
]


def comparison(flights):
    """Rows for the with / without stabilisation table (all flights pooled)."""
    rows = []
    for key, name in [("off", "Stabilisierung AUS – alle"),
                      ("on", "Stabilisierung EIN – alle"),
                      ("hands_off_off", "Stabilisierung AUS – Knüppel in der Mitte"),
                      ("hands_off_on", "Stabilisierung EIN – Knüppel in der Mitte")]:
        s = pooled(flights, key)
        rows.append({"group": name, "seconds": fmt(s["n"] / TELEMETRY_RATE_HZ, 0),
                     "roll_std": fmt(s["roll_std"]), "pitch_std": fmt(s["pitch_std"]),
                     "p_rms": fmt(s["p_rms"]), "q_rms": fmt(s["q_rms"]),
                     "_raw": s})
    return rows


COMPARISON_COLUMNS = [
    ("group", "Daten"), ("seconds", "Sekunden"), ("roll_std", "Rollwinkel Std.-Abw. (°)"),
    ("pitch_std", "Nickwinkel Std.-Abw. (°)"), ("p_rms", "Rollrate RMS (°/s)"),
    ("q_rms", "Nickrate RMS (°/s)"),
]


def write_outputs(flights, sources, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    rows = summary_rows(flights)
    with open(os.path.join(out_dir, "summary.csv"), "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()) if rows else ["flight"])
        writer.writeheader()
        writer.writerows(rows)

    for fl in flights:
        with open(os.path.join(out_dir, f"flight-{fl.number}.csv"), "w", newline="",
                  encoding="utf-8") as f:
            if fl.samples:
                writer = csv.writer(f)
                writer.writerow(["t_since_launch_s"] + list(fl.samples[0].v.keys()))
                for s in fl.samples:
                    writer.writerow([f"{s.t - fl.launch:.2f}"] + list(s.v.values()))

    comp = comparison(flights)
    graphs = {fl.number: flight_graphs(fl, out_dir) for fl in flights}
    bar_files = []
    if bar_chart(os.path.join(out_dir, "stability-comparison.svg"),
                 "Ruhe der Fluglage mit Knüppeln in der Mitte (tiefer = ruhiger)",
                 [("Roll Std.-Abw. (°)", [comp[2]["_raw"]["roll_std"], comp[3]["_raw"]["roll_std"]]),
                  ("Nick Std.-Abw. (°)", [comp[2]["_raw"]["pitch_std"],
                                       comp[3]["_raw"]["pitch_std"]]),
                  ("Rollrate RMS (°/s)", [comp[2]["_raw"]["p_rms"], comp[3]["_raw"]["p_rms"]]),
                  ("Nickrate RMS (°/s)", [comp[2]["_raw"]["q_rms"],
                                              comp[3]["_raw"]["q_rms"]])],
                 ["Stabilisierung AUS", "Stabilisierung EIN"], "°  |  °/s"):
        bar_files.append("stability-comparison.svg")

    # The report text is German: it goes into the German VA documentation.
    md = ["# Flugauswertung", "",
          "Quelle: " + ", ".join(f"`{os.path.basename(p)}`" for p in sources), "",
          "Erstellt mit `tools/flight_analysis.py`. Flug = scharfgeschaltete Phase von "
          f"mindestens {MIN_ARMED_S} s. Die Zahlen zählen nur die Zeit **in der Luft**: "
          f"vom Wurf (erste Drehung schneller als {THROW_RATE_DPS:g} °/s) bis das "
          f"Flugzeug ruhig liegt (alle Drehraten unter {REST_RATE_DPS:g} °/s während "
          f"{REST_HOLD_S:g} s). Die Grafiken zeigen den ganzen Flug vom Gasgeben "
          "bis zum Entschärfen, Wurf und Landung / Aufprall sind gestrichelt markiert.",
          ""]
    if not flights:
        md.append("**Keine Flüge gefunden** (keine scharfgeschaltete Phase von mindestens "
                  f"{MIN_ARMED_S} s im Log).")
    else:
        md += ["## Flüge", "", markdown_table(rows, SUMMARY_COLUMNS), "",
               "## Funk im Flug", "", markdown_table(rows, RADIO_COLUMNS), "",
               "## Stabilität mit und ohne Stabilisierung (alle Flüge)", "",
               markdown_table(comp, COMPARISON_COLUMNS), "",
               "Std.-Abw. = Standardabweichung: wie stark der Winkel um seinen Mittelwert "
               "schwankt. RMS = typische Grösse der Drehrate. Tiefer = ruhigerer Flug. "
               "«Knüppel in der Mitte» verwendet nur Momente ohne Steuereingabe des "
               f"Piloten (|Knüppel| < {STICK_CENTRED} von 1000) – das ist der faire "
               "Vergleich.", ""]
        md += [f"![]({b})" for b in bar_files] + [""]
        notes = [f"- Flug {f.number}: kein Start erkannt (Gas nie während "
                 f"{LAUNCH_HOLD_S:g} s über 0) – die ganze scharfgeschaltete Phase zählt."
                 for f in flights if not f.launch_found]
        notes += [f"- Flug {f.number}: kein Wurf erkannt – die Zahlen zählen vom Gasgeben "
                  "bis zum Entschärfen." for f in flights if not f.air_found]
        notes += [f"- Flug {f.number}: {f.stats['failsafe_samples']} Messpunkte im FAILSAFE."
                  for f in flights if f.stats.get("failsafe_samples")]
        if notes:
            md += ["## Hinweise", ""] + notes + [""]
        for fl in flights:
            md += [f"## Flug {fl.number}: {fl.label}", ""]
            md += [f"![]({g})" for g in graphs[fl.number]] + [""]
    with open(os.path.join(out_dir, "report.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(md))

    # HTML: the same content for the browser (images embedded by file name).
    body = []
    for line in "\n".join(md).split("\n"):
        if line.startswith("# "):
            body.append(f"<h1>{esc(line[2:])}</h1>")
        elif line.startswith("## "):
            body.append(f"<h2>{esc(line[3:])}</h2>")
        elif line.startswith("!["):
            body.append(f'<p><img src="{esc(line[4:-1])}" style="max-width:100%"></p>')
        elif line.startswith("|---"):
            continue
        elif line.startswith("| "):
            cells = [c.strip() for c in line.strip("|").split("|")]
            body.append("<tr>" + "".join(f"<td>{esc(c)}</td>" for c in cells) + "</tr>")
        elif line:
            body.append(f"<p>{esc(line)}</p>")
    page, in_table = [], False
    for part in body:
        if part.startswith("<tr>") and not in_table:
            page.append("<table>")
            in_table = True
        elif not part.startswith("<tr>") and in_table:
            page.append("</table>")
            in_table = False
        page.append(part)
    if in_table:
        page.append("</table>")
    with open(os.path.join(out_dir, "index.html"), "w", encoding="utf-8") as f:
        f.write("<!doctype html><html lang='de'><meta charset='utf-8'>"
                "<title>Flugauswertung</title>"
                "<style>body{font-family:sans-serif;max-width:960px;margin:2em auto;"
                "padding:0 1em;background:#fff;color:#111}table{border-collapse:collapse}td{border:1px solid #ccc;"
                "padding:3px 8px}tr:first-child td{font-weight:bold;background:#f4f4f4}"
                "</style>\n" + "\n".join(page))
    return rows, comp


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("logs", nargs="+",
                        help="ground station log file(s), in time order (oldest first)")
    parser.add_argument("--out", help="output folder (default: next to the first log, "
                        "named like the log; with several logs: 'gesamtauswertung')")
    args = parser.parse_args(argv)

    first_dir = os.path.dirname(os.path.abspath(args.logs[0]))
    if args.out:
        out_dir = args.out
    elif len(args.logs) > 1:
        out_dir = os.path.join(first_dir, "gesamtauswertung")
    else:
        out_dir = os.path.join(first_dir, os.path.splitext(os.path.basename(args.logs[0]))[0])
    samples, seconds, marks, session_files = parse_logs(args.logs)
    flights = find_flights(samples, seconds, marks, session_files)
    rows, comp = write_outputs(flights, args.logs, out_dir)

    print(f"{len(samples)} Telemetrie-Zeilen, {len(marks)} Markierungen, "
          f"{len(flights)} Flug/Flüge")
    if rows:
        print(markdown_table(rows, SUMMARY_COLUMNS))
        print()
        print(markdown_table(comp, COMPARISON_COLUMNS))
    print(f"\nBericht: {os.path.join(out_dir, 'index.html')}")
    return 0 if flights else 1


if __name__ == "__main__":
    sys.exit(main())
