"""Summarize sprite probe frame CSVs, one file per launch."""

import argparse
import csv
import statistics
from dataclasses import dataclass
from pathlib import Path

# Nearly every zero-sprite interval must be under this; a median would pass bursts released at 60 Hz.
UNSYNCED_LIMIT_US = 15000


@dataclass
class Step:
    scene: str
    vsync: int
    size: int
    count: int
    runs: int
    lost_runs: int
    frames: int
    interval_median: float
    interval_range: tuple
    interval_p95: float
    draw_mean: float
    submit_mean: float
    present_mean: float

    @property
    def pixels(self):
        return self.count * self.size * self.size


def percentile(values, rank):
    ordered = sorted(values)
    return ordered[max(0, -(-len(ordered) * rank // 100) - 1)]


def summarize(paths):
    """Return one Step per scene, mode, size and count; interval_median is the median of the per-run medians."""
    steps = {}
    for path in paths:
        with open(path, newline="", encoding="utf-8") as handle:
            rows = list(csv.DictReader(handle))
        if not rows:
            raise ValueError(f"{path}: no frames")
        for row in rows:
            key = (row["scene"], int(row["vsync"]), int(row["size"]), int(row["count"]))
            steps.setdefault(key, {}).setdefault(str(path), []).append(row)
    summary = []
    for (scene, vsync, size, count), runs in sorted(steps.items()):
        frames = [row for rows in runs.values() for row in rows]
        medians = [statistics.median(int(row["interval_us"]) for row in rows) for rows in runs.values()]
        summary.append(
            Step(
                scene=scene,
                vsync=vsync,
                size=size,
                count=count,
                runs=len(runs),
                lost_runs=sum(any(int(row["lost"]) for row in rows) for rows in runs.values()),
                frames=len(frames),
                interval_median=statistics.median(medians),
                interval_range=(min(medians), max(medians)),
                interval_p95=percentile([int(row["interval_us"]) for row in frames], 95),
                draw_mean=statistics.fmean(int(row["draw_us"]) for row in frames),
                submit_mean=statistics.fmean(int(row["submit_us"]) for row in frames),
                present_mean=statistics.fmean(int(row["present_us"]) for row in frames),
            )
        )
    return summary


def budgets(summary):
    """Largest count per scene, mode and size that held 60 fps in every run, with no lost count below it."""
    ladders = {}
    for step in summary:
        ladders.setdefault((step.scene, step.vsync, step.size), []).append(step)
    result = {}
    for key, steps in ladders.items():
        runs = max(step.runs for step in steps)
        for step in sorted(steps, key=lambda s: s.count):
            if step.lost_runs or step.runs < runs:
                break
            result[key] = step.count
    return result


def v_sync_disabled(summary):
    idle = [step for step in summary if not step.vsync and step.count == 0]
    return bool(idle) and all(step.interval_p95 < UNSYNCED_LIMIT_US for step in idle)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", nargs="+", type=Path)
    summary = summarize(parser.parse_args(argv).csv)
    print("| Scene | V-sync | Size | Sprites | Runs (lost) | Median ms (range) | p95 ms | Draw ms | Submit ms | Present ms |")
    print("| --- | --- | ---: | ---: | --- | --- | ---: | ---: | ---: | ---: |")
    for step in summary:
        low, high = step.interval_range
        print(
            f"| {step.scene} | {'on' if step.vsync else 'off'} | {step.size} | {step.count} | "
            f"{step.runs} ({step.lost_runs}) | {step.interval_median / 1000:.2f} "
            f"({low / 1000:.2f}-{high / 1000:.2f}) | {step.interval_p95 / 1000:.2f} | {step.draw_mean / 1000:.2f} | "
            f"{step.submit_mean / 1000:.2f} | {step.present_mean / 1000:.2f} |"
        )
    for (scene, vsync, size), count in sorted(budgets(summary).items()):
        print(f"Held 60 fps: {count} sprites ({scene}, v-sync {'on' if vsync else 'off'}, {size} px)")
    if any(not step.vsync for step in summary):
        print(f"V-sync disabled in the unsynced runs: {'yes' if v_sync_disabled(summary) else 'no'}")


if __name__ == "__main__":
    main()
