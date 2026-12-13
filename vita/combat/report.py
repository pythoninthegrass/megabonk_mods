"""Validate each five-second trial before pooling frame and phase samples."""

import argparse
import csv
import re
from statistics import mean, median

BASE_COLUMNS = ("enemies", "layout", "repeat", "frame", "interval_us")
PHASE_COLUMNS = ("simulation_us", "submission_us", "present_us", "sleep_requested_us", "sleep_actual_us", "overhead_us")
COUNTS = (96, 240)
STRESS_COUNTS = (*COUNTS, 500, 1000)
LAYOUTS = ("gathered", "scattered")
REPEATS = (1, 2, 3)
WINDOW_US = 5_000_000


def read_trials(path, counts=COUNTS):
    trials = {(n, layout, r): [] for n in counts for layout in LAYOUTS for r in REPEATS}
    with open(path, newline="") as source:
        reader = csv.DictReader(source)
        columns = tuple(reader.fieldnames or ())
        if columns not in (BASE_COLUMNS, BASE_COLUMNS + PHASE_COLUMNS):
            raise SystemExit(f"Invalid profile columns: {columns}")
        phases = columns[len(BASE_COLUMNS) :]
        for row in reader:
            try:
                key = int(row["enemies"]), row["layout"], int(row["repeat"])
                interval = int(row["interval_us"])
                frame = int(row["frame"])
                values = tuple(int(row[column]) for column in phases)
            except (TypeError, ValueError) as exc:
                raise SystemExit(f"Invalid sample: {row}") from exc
            if None in row or key not in trials or frame != len(trials[key]) or not 0 < interval <= 0xFFFFFFFF:
                raise SystemExit(f"Invalid sample: {row}")
            if values:
                simulation, submission, present, requested, actual, overhead = values
                if (
                    not all(0 <= value <= 0xFFFFFFFF for value in values)
                    or (not requested and actual)
                    or simulation + submission + present + actual + overhead != interval
                ):
                    raise SystemExit(f"Invalid sample: {row}")
                values += (actual - requested,)
            trials[key].append((interval, *values))
    for key, samples in trials.items():
        duration = sum(sample[0] for sample in samples)
        if not samples or not duration - samples[-1][0] < WINDOW_US <= duration:
            raise SystemExit(f"Invalid measurement window: {key}")
    return trials, phases


def percentiles(data):
    count = len(data)
    return data[(95 * count - 1) // 100], data[(99 * count - 1) // 100]


def report(path, counts=COUNTS):
    trials, phases = read_trials(path, counts)
    print("enemies layout frames p95_us p99_us max_us over_33300 over_50000 fps mean_us median_us over_60hz_budget")
    for n in counts:
        for layout in LAYOUTS:
            data = sorted(sample[0] for r in REPEATS for sample in trials[n, layout, r])
            count = len(data)
            late = sum(t > 33300 for t in data)
            hitches = sum(t > 50000 for t in data)
            over_budget = sum(t * 60 > 1_000_000 for t in data)
            print(
                n, layout, count, *percentiles(data), data[-1], late, hitches, f"{count * 1e6 / sum(data):.2f}",
                f"{mean(data):.3f}", f"{median(data):.3f}", over_budget,
            )
    if phases:
        print("enemies layout phase frames mean_us median_us p95_us p99_us max_us")
        for n in counts:
            for layout in LAYOUTS:
                samples = [sample for r in REPEATS for sample in trials[n, layout, r]]
                for index, phase in enumerate((*phases, "sleep_delta_us"), start=1):
                    data = sorted(sample[index] for sample in samples)
                    print(n, layout, phase.removesuffix("_us"), len(data), f"{mean(data):.3f}",
                          f"{median(data):.3f}", *percentiles(data), data[-1])


def report_process(path):
    with open(path) as log:
        text = log.read()
    clock = re.search(r"(?m)^\s*([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys\s*$", text)
    memory = re.search(r"(?m)^\s*(\d+)\s+maximum resident set size\s*$", text)
    if not clock or not memory:
        raise SystemExit(f"Missing process resource totals: {path}")
    real, user, system = map(float, clock.groups())
    print("process_wall_s process_user_s process_system_s process_cpu_pct peak_rss_bytes")
    print(f"{real:.2f} {user:.2f} {system:.2f} {(user + system) / real:.2%} {memory[1]}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("frames")
    parser.add_argument("--run-log")
    parser.add_argument("--stress", action="store_true")
    args = parser.parse_args()
    report(args.frames, STRESS_COUNTS if args.stress else COUNTS)
    if args.run_log:
        report_process(args.run_log)
