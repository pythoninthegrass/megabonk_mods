"""Pool raw frame intervals only after checking each five-second repeat."""

import csv
import sys


def report(path):
    trials = {(n, layout, r): [] for n in (96, 240) for layout in ("gathered", "scattered") for r in (1, 2, 3)}
    with open(path, newline="") as source:
        for row in csv.DictReader(source):
            key = int(row["enemies"]), row["layout"], int(row["repeat"])
            interval = int(row["interval_us"])
            if key not in trials or int(row["frame"]) != len(trials[key]) or interval <= 0:
                raise SystemExit(f"Invalid sample: {row}")
            trials[key].append(interval)
    for key, values in trials.items():
        if sum(values) < 5_000_000 or sum(values[:-1]) >= 5_000_000:
            raise SystemExit(f"Invalid measurement window: {key}")

    print("enemies layout frames p95_us p99_us max_us over_33300 over_50000 fps")
    for n in (96, 240):
        for layout in ("gathered", "scattered"):
            data = sorted(t for r in (1, 2, 3) for t in trials[n, layout, r])
            count = len(data)
            p95 = data[(95 * count - 1) // 100]
            p99 = data[(99 * count - 1) // 100]
            late = sum(t > 33300 for t in data)
            hitches = sum(t > 50000 for t in data)
            print(n, layout, count, p95, p99, data[-1], late, hitches, f"{count * 1e6 / sum(data):.2f}")


if __name__ == "__main__":
    report(sys.argv[1])
