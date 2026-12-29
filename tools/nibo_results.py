#!/usr/bin/env python3
"""Copy results and recordings from NIBO Burger robots to a PC.

Needs Python 3 and nothing else. The robot stores data in EEPROM (see
NiboRace.h and NiboRecorder.h). This tool reads it over the USB cable with the
AVRDUDE of the Arduino IDE. It never writes to the robot.

  python nibo_results.py read               copy new results into the history
  python nibo_results.py rank               best result of every robot
  python nibo_results.py rank --course line
  python nibo_results.py history --robot 7  all results of one robot
  python nibo_results.py recording          last recording as a CSV table
  python nibo_results.py report             report of the RobotTest example
  python nibo_results.py chart --out a.svg --names position,distance
                                            last recording as a picture
  python nibo_results.py chart --out a.svg --path
                                            the same, first two values are x and y

--keep FILE saves the EEPROM image that was read, --dump FILE uses such an image
instead of a robot, --out FILE writes a recording, report or chart to a file. The
simulator saves such images, too. Browsers and word processors open SVG pictures.
"""
import argparse
import csv
import datetime
import html
import math
import os
import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile

COURSES = {1: "sprint", 2: "line", 3: "grid", 4: "maze"}
FIELDS = ["robot", "team", "run", "course", "seconds", "detail", "copied"]
RECORD = 0x4E040174  # owner, type, version, size: 4 bytes and 14 results
RECORDING = 0x4E0501F6  # 6 bytes and 120 values
ROBOT_TEST = 1  # label of a recording
RESULT = struct.Struct("<HHhBB")


def find(image, wanted):
    """Return the address of a record in an EEPROM image of 512 bytes, or None."""
    if len(image) != 512:
        raise ValueError(f"The image has {len(image)} bytes instead of 512.")
    position = 508
    while position >= 4:
        entry, = struct.unpack_from("<I", image, position)
        size = entry & 0xFF
        if size in (0x00, 0xFF):
            return None
        start = position - (size + 3) // 4 * 4
        if start < 0:
            return None
        if entry == wanted:
            return start
        position = start - 4
    return None


def parse(image):
    """Return the results in an EEPROM image, oldest first."""
    start = find(image, RECORD)
    if start is None:
        return []
    runs, _, count = struct.unpack_from("<HBB", image, start)
    if count > 14:
        raise ValueError("The stored results are damaged.")
    results = []
    for run in range(runs - count + 1, runs + 1):
        run &= 0xFFFF
        stored, time, detail, course, robot = RESULT.unpack_from(image, start + 4 + run % 14 * 8)
        if stored == run and 0 < course < 255:
            results.append({"robot": robot, "run": run, "course": COURSES.get(course, str(course)),
                            "seconds": f"{time / 100:.2f}", "detail": detail})
    return results


def parse_recording(image):
    """Return interval in ms, label, late rows and a list of rows, or None."""
    start = find(image, RECORDING)
    if start is None:
        return None
    interval, label, channels, count, late = struct.unpack_from("<HBBBB", image, start)
    if not channels or count > 120:
        raise ValueError("The recording is damaged.")
    values = struct.unpack_from(f"<{count}h", image, start + 6)
    rows = [list(values[i:i + channels]) for i in range(0, count - channels + 1, channels)]
    return interval, label, late, rows


def line_through(points):
    """Least squares line, returned as slope and offset."""
    n = len(points)
    mean_x = sum(x for x, _ in points) / n
    mean_y = sum(y for _, y in points) / n
    spread = sum((x - mean_x) ** 2 for x, _ in points)
    slope = sum((x - mean_x) * (y - mean_y) for x, y in points) / spread
    return slope, mean_y - slope * mean_x


def motor_line(points):
    """Friction (power where the line meets zero), speed at full power, worst deviation."""
    turning = [(power, speed) for power, speed in points if speed >= 5]
    if len(turning) < 3:
        return None
    slope, offset = line_through(turning)
    if slope <= 0:
        return None
    worst = max(abs(speed - slope * power - offset) for power, speed in turning)
    return -offset / slope, slope * 1022 + offset, worst


def start_response(times):
    """Final speed and time constant in ms of a motor, from the times of its first ticks.

    A motor with time constant T has turned v * (t - T * (1 - exp(-t / T))) after
    the time t. The position of the wheel within the first tick is unknown.
    """
    points = [(time / 1000, tick + 1) for tick, time in enumerate(times) if time > 0]
    if len(points) < 10:
        return None
    best = None
    for constant in range(5, 401):
        c = constant / 1000
        moved = [(t - c * (1 - math.exp(-t / c)), tick) for t, tick in points]
        speed, offset = line_through(moved)
        error = sum((tick - speed * x - offset) ** 2 for x, tick in moved)
        if best is None or error < best[0]:
            best = error, speed, constant
    return best[1], best[2]


def robot_report(values):
    """Markdown report of the RobotTest example. Its field list explains the numbers."""
    if len(values) != 106 or values[0] != 1:
        raise ValueError("The robot test has an unknown format.")
    done = values[1]
    text = ["# Robot test", "",
            f"Copied {datetime.date.today().isoformat()}. Speeds in encoder ticks per second, 100 ticks are one turn of a wheel. "
            "Power from 0 to 1022.", "",
            f"- Part A, wheels lifted: {'complete' if done & 1 else '**not complete**'}",
            f"- Part B, on the floor: {'complete' if done & 2 else '**not complete**'}",
            f"- Battery in the last part: {values[2]} mV before, lowest reading {values[3]} mV", ""]
    curve = values[4:36]
    if any(curve):
        text += ["## Motors, wheels lifted", "",
                 "| Power | Left forward | Right forward | Left backward | Right backward |", "| ---: | ---: | ---: | ---: | ---: |"]
        for i in range(8):
            text.append(f"| {125 * (i + 1)} | " + " | ".join(str(v) for v in curve[2 * i:2 * i + 2] + curve[16 + 2 * i:18 + 2 * i]) + " |")
        text += ["", "Straight line through all points with at least 5 ticks/s:", "",
                 "| Motor | Friction, power | Speed at full power | Largest deviation |", "| --- | ---: | ---: | ---: |"]
        for side, name in enumerate(("Left", "Right")):
            for way, word in enumerate(("forward", "backward")):
                points = [(125 * (i + 1), abs(curve[16 * way + 2 * i + side])) for i in range(8)]
                fit = motor_line(points)
                text.append(f"| {name} {word} | " + (f"{fit[0]:.0f} | {fit[1]:.0f} | {fit[2]:.1f} |" if fit else "- | - | - |"))
        text.append("")
    if done & 2:
        names = "outer left", "front left", "front right", "outer right", "floor left", "floor centre", "floor right"
        text += ["## Sensors, free way and bright floor", "", "| Sensor | Light off | Light on | Difference |", "| --- | ---: | ---: | ---: |"]
        for i, name in enumerate(names):
            off, on = values[36 + 2 * i:38 + 2 * i]
            text.append(f"| {name} | {off} | {on} | {on - off} |")
        text += ["", "## Start with constant power 600, on the floor", "",
                 "| Wheel | Final speed | Time constant | Ticks after switching off |", "| --- | ---: | ---: | ---: |"]
        for side, name in enumerate(("Left", "Right")):
            fit = start_response(values[50 + side:90 + side:2])
            text.append(f"| {name} | " + (f"{fit[0]:.0f} | {fit[1]} ms" if fit else "- | -") + f" | {values[90 + side]} |")
        text += ["", "After the time constant, the motor has reached 63 % of its final speed.", "",
                 "## Motor calibration, on the floor", "", "| | Left | Right |", "| --- | ---: | ---: |",
                 f"| Friction, power | {values[92]} | {values[93]} |", f"| Calculated top speed, mm/s | {values[94]} | {values[95]} |", "",
                 "## Movements", "", "| Movement | Ticks left | Ticks right | Duration | Largest lag |", "| --- | ---: | ---: | ---: | ---: |"]
        for start, name in ((96, "500 mm, before motor calibration"), (100, "500 mm, after motor calibration")):
            left, right, time, lag = values[start:start + 4]
            text.append(f"| {name} | {left} | {right} | {time / 1000:.1f} s | {lag} mm |")
        text += [f"| Quarter turn to the left | {values[104]} | {values[105]} | | |", "",
                 "The ticks show how exactly the wheels turned. Only a tape measure shows how far the robot really went.", ""]
    return "\n".join(text)


def round_steps(low, high, count=5):
    """Round numbers for an axis that covers low to high."""
    span = (high - low) or 1
    size = 10 ** math.floor(math.log10(span / count))
    size *= next(m for m in (1, 2, 5, 10) if span / (size * m) <= count)
    first = math.floor(low / size)
    steps = [first * size]
    while steps[-1] < high:
        steps.append(steps[-1] + size)
    return steps if len(steps) > 1 else steps + [steps[0] + size]


def svg(width, height, title, parts):
    return "\n".join([
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" width="{width}" height="{height}" '
        f'font-family="Segoe UI, Helvetica, Arial, sans-serif" font-size="12" fill="#4a4a46">',
        f"<title>{html.escape(title)}</title>", f'<rect width="{width}" height="{height}" fill="#ffffff"/>', *parts, "</svg>"])


def grid_line(x1, y1, x2, y2):
    return f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="#e2e2de"/>'


def label(x, y, text, anchor="middle", extra=""):
    return f'<text x="{x:.1f}" y="{y:.1f}" text-anchor="{anchor}"{extra}>{html.escape(str(text))}</text>'


def curve(points):
    way = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
    return f'<polyline points="{way}" fill="none" stroke="#1f6fb2" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>'


def time_chart(rows, interval, names):
    """One panel per value, because the values may have different units. All share the time axis."""
    left, right, top, panel, gap = 64, 700, 34, 130, 44
    count = len(rows[0])
    names = names + [f"value {i + 1}" for i in range(len(names), count)]
    times = round_steps(0, max(interval * (len(rows) - 1), 1) / 1000, 8)
    x = lambda seconds: left + (right - left) * seconds / times[-1]
    parts = []
    for channel in range(count):
        y0 = top + channel * (panel + gap)
        values = [row[channel] for row in rows]
        steps = round_steps(min(values), max(values), 4)
        y = lambda value: y0 + panel * (steps[-1] - value) / (steps[-1] - steps[0])
        parts.append(label(left, y0 - 12, names[channel], "start", ' font-weight="600" fill="#1c1c1a"'))
        for step in steps:
            parts += [grid_line(left, y(step), right, y(step)), label(left - 8, y(step) + 4, f"{step:g}", "end")]
        parts.append(curve([(x(i * interval / 1000), y(value)) for i, value in enumerate(values)]))
        parts += [f'<circle cx="{x(i * interval / 1000):.1f}" cy="{y(value):.1f}" r="7" fill="transparent">'
                  f"<title>{i * interval / 1000:g} s: {value}</title></circle>" for i, value in enumerate(values)]
    bottom = top + count * (panel + gap) - gap
    parts += [label(x(time), bottom + 18, f"{time:g}") for time in times]
    parts.append(label((left + right) / 2, bottom + 36, "time in s"))
    return svg(right + 20, bottom + 46, "Recording of the robot", parts)


def path_chart(rows):
    """Seen from above: x to the right, y up, same scale for both."""
    if len(rows[0]) < 2:
        raise ValueError("A path needs two values per row, x and y.")
    points = [(row[0], row[1]) for row in rows]
    size = max(max(c) - min(c) for c in zip(*points)) or 100
    xs = round_steps(min(p[0] for p in points) - size * 0.05, max(p[0] for p in points) + size * 0.05, 6)
    step = xs[1] - xs[0]
    low, high = min(p[1] for p in points) - size * 0.05, max(p[1] for p in points) + size * 0.05
    ys = [n * step for n in range(math.floor(low / step), math.ceil(high / step) + 1)]
    scale = min(600 / (xs[-1] - xs[0]), 600 / (ys[-1] - ys[0]))
    left, top = 64, 20
    x = lambda value: left + (value - xs[0]) * scale
    y = lambda value: top + (ys[-1] - value) * scale
    parts = []
    for value in xs:
        parts += [grid_line(x(value), y(ys[0]), x(value), y(ys[-1])), label(x(value), y(ys[0]) + 18, f"{value:g}")]
    for value in ys:
        parts += [grid_line(x(xs[0]), y(value), x(xs[-1]), y(value)), label(left - 8, y(value) + 4, f"{value:g}", "end")]
    parts.append(curve([(x(a), y(b)) for a, b in points]))
    (ax, ay), (bx, by) = points[0], points[-1]
    ring = 'stroke="#ffffff" stroke-width="2"'
    parts += [f'<circle cx="{x(ax):.1f}" cy="{y(ay):.1f}" r="6" fill="#1f6fb2" {ring}><title>start {ax}, {ay}</title></circle>',
              f'<rect x="{x(bx) - 5:.1f}" y="{y(by) - 5:.1f}" width="10" height="10" fill="#1c1c1a" {ring}><title>end {bx}, {by}</title></rect>']
    # The legend below cannot collide with the path.
    bottom = y(ys[0]) + 38
    parts += [label((x(xs[0]) + x(xs[-1])) / 2, bottom, "x and y in mm"),
              f'<circle cx="{left + 6}" cy="{bottom + 20:.1f}" r="5" fill="#1f6fb2"/>', label(left + 16, bottom + 24, "start", "start"),
              f'<rect x="{left + 70}" y="{bottom + 15:.1f}" width="10" height="10" fill="#1c1c1a"/>', label(left + 86, bottom + 24, "end", "start")]
    return svg(round(max(x(xs[-1]) + 24, left + 140)), round(bottom + 36), "Path of the robot", parts)


def find_avrdude():
    """Look for the AVRDUDE that the board package installed."""
    home = pathlib.Path.home()
    folders = [os.environ.get("LOCALAPPDATA", ""), home / "Library", home]
    for folder in folders:
        for name in ("Arduino15", ".arduino15"):
            tools = pathlib.Path(folder) / name / "packages" / "arduino" / "tools" / "avrdude"
            for version in sorted(tools.glob("*"), reverse=True):
                for program in version.glob("bin/avrdude*"):
                    if program.suffix in ("", ".exe"):
                        return [str(program), f"-C{version / 'etc' / 'avrdude.conf'}"]
    program = shutil.which("avrdude")
    if program:
        return [program]
    sys.exit("AVRDUDE not found. Install the NIBO Burger board in the Arduino IDE.")


def needs_safemode_off(program):
    """AVRDUDE 6 may rewrite fuses that it believes to be changed. Version 7 dropped this."""
    usage = subprocess.run(program + ["-?"], capture_output=True, text=True, errors="replace")
    return "safemode" in usage.stdout + usage.stderr


def read_command(program, target, programmer=("-cusbasp", "-Pusb")):
    # -n: write nothing. Only the EEPROM is read.
    options = ["-n", "-u"] if needs_safemode_off(program) else ["-n"]
    return program + ["-patmega16", *programmer, *options, f"-Ueeprom:r:{target}:r"]


def read_robot(program=None, **options):
    with tempfile.TemporaryDirectory() as folder:
        # A relative name, because AVRDUDE splits the option at colons.
        command = read_command(program or find_avrdude(), "eeprom.bin", **options)
        image = pathlib.Path(folder) / "eeprom.bin"
        if subprocess.run(command, cwd=folder).returncode or not image.exists():
            sys.exit("The robot did not answer. Check cable, power switch and driver.")
        return image.read_bytes()


def load(path):
    if not path.exists():
        return []
    with path.open(newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def key(row):
    # The run number alone is not enough: it restarts if the EEPROM is erased.
    return tuple(str(row[name]) for name in ("robot", "run", "course", "seconds", "detail"))


def add(path, results, team):
    known = {key(row) for row in load(path)}
    new = [row for row in results if key(row) not in known]
    exists = path.exists()
    today = datetime.date.today().isoformat()
    with path.open("a", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, FIELDS)
        if not exists:
            writer.writeheader()
        for row in new:
            writer.writerow({**row, "team": team, "copied": today})
    return new


def ranking(rows):
    """Best result of every robot and team per course."""
    best = {}
    for row in rows:
        place = (row["course"], row["robot"], row["team"])
        if place not in best or float(row["seconds"]) < float(best[place]["seconds"]):
            best[place] = row
    return sorted(best.values(), key=lambda row: (row["course"], float(row["seconds"])))


def show(rows, places=False):
    if not rows:
        print("No results.")
    course = None
    place = 0
    for row in rows:
        if places and row["course"] != course:
            course, place = row["course"], 0
            print(f"\n{course}")
        place += 1
        number = f"{place:3}. " if places else ""
        print(f"{number}{float(row['seconds']):8.2f} s  robot {row['robot']:>3}  {row['team'] or '-':16} "
              f"{row['course']:8} run {row['run']:>5}  detail {row['detail']:>5}  {row['copied']}")


def main(arguments=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=["read", "rank", "history", "recording", "report", "chart"])
    parser.add_argument("--file", type=pathlib.Path, default=pathlib.Path("nibo_history.csv"), help="history, a CSV file")
    parser.add_argument("--dump", type=pathlib.Path, help="EEPROM image instead of a connected robot")
    parser.add_argument("--keep", type=pathlib.Path, help="also save the EEPROM image to this file")
    parser.add_argument("--out", type=pathlib.Path, help="write a recording, report or chart to this file")
    parser.add_argument("--names", default="", help="names of the values in a chart, separated by commas")
    parser.add_argument("--path", action="store_true", help="chart: the first two values are x and y")
    parser.add_argument("--team", default="", help="name to store with new results")
    parser.add_argument("--course", help="sprint, line, grid, maze or a number")
    parser.add_argument("--robot", help="number of the robot")
    options = parser.parse_args(arguments)
    try:
        run(options)
    except (ValueError, OSError) as error:
        sys.exit(str(error))


def write(text, path):
    if not path:
        print(text)
        return
    path.write_text(text + "\n", encoding="utf-8")
    print(f"Written to {path}.")


def run(options):
    if options.command in ("read", "recording", "report", "chart"):
        image = options.dump.read_bytes() if options.dump else read_robot()
        if options.keep:
            options.keep.write_bytes(image)
    if options.command in ("recording", "report", "chart"):
        recording = parse_recording(image)
        if not recording:
            raise ValueError("There is no recording on the robot.")
        interval, label, late, rows = recording
        if options.command == "report":
            if label != ROBOT_TEST:
                raise ValueError("The last recording is not a robot test.")
            write(robot_report([row[0] for row in rows]), options.out)
            return
        if options.command == "chart":
            if not rows:
                raise ValueError("The recording is empty.")
            names = [name.strip() for name in options.names.split(",") if name.strip()]
            write(path_chart(rows) if options.path else time_chart(rows, interval, names[:len(rows[0])]), options.out)
            return
        lines = ["time_ms," + ",".join(f"value{i + 1}" for i in range(len(rows[0]) if rows else 0))]
        lines += [",".join(map(str, [i * interval] + row)) for i, row in enumerate(rows)]
        write("\n".join(lines), options.out)
        if late:
            print(f"Note: {late} rows were recorded late.", file=sys.stderr)
        return
    if options.command == "read":
        results = parse(image)
        new = add(options.file, results, options.team)
        print(f"{len(results)} results on the robot, {len(new)} new.")
        return
    rows = [row for row in load(options.file)
            if (not options.course or row["course"] == options.course)
            and (not options.robot or row["robot"] == options.robot)]
    if options.command == "rank":
        show(ranking(rows), places=True)
    else:
        show(sorted(rows, key=lambda row: (row["copied"], int(row["run"]))))


if __name__ == "__main__":
    main()
