import importlib.util
import os
import pytest
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
HEADER = "scene,vsync,size,count,lost,interval_us,draw_us,submit_us,present_us\n"


def report_module():
    spec = importlib.util.spec_from_file_location("sprite_probe_report", SOURCE / "sprite_probe_report.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def run_file(path, steps, vsync=1, scene="title"):
    """Write a probe CSV from (size, count, lost, intervals) steps."""
    rows = [f"{scene},{vsync},{size},{count},{lost},{us},10,20,30\n" for size, count, lost, ivs in steps for us in ivs]
    path.write_text(HEADER + "".join(rows), encoding="utf-8")
    return path


def test_probe_logic(tmp_path):
    binary = tmp_path / "test_sprite_probe"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=gnu11",
            "-g",
            "-fsanitize=address,undefined",
            "-fno-sanitize-recover=undefined",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(SOURCE / "test_sprite_probe.c"),
            str(SOURCE / "sprite_probe.c"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


def test_report_takes_the_median_and_range_across_runs(tmp_path):
    report = report_module()
    runs = [run_file(tmp_path / f"{i}.csv", [(32, 64, 0, [us, us, us + 100])]) for i, us in enumerate((16000, 17000, 18000))]
    (step,) = report.summarize(runs)
    assert (step.scene, step.vsync, step.size, step.count, step.runs) == ("title", 1, 32, 64, 3)
    assert step.interval_median == 17000
    assert step.interval_range == (16000, 18000)
    assert step.interval_p95 == 18100
    assert step.draw_mean == 10
    assert step.pixels == 64 * 32 * 32


def test_budget_is_the_largest_count_that_held_in_every_run(tmp_path):
    report = report_module()
    held = [(32, 64, 0, [1]), (32, 128, 0, [1]), (32, 256, 0, [1])]
    runs = [
        run_file(tmp_path / "a.csv", held),
        run_file(tmp_path / "b.csv", held[:2] + [(32, 256, 1, [1])]),
    ]
    assert report.budgets(report.summarize(runs)) == {("title", 1, 32): 128}


def test_budget_does_not_reach_past_a_lost_count(tmp_path):
    report = report_module()
    steps = [(32, 64, 0, [1]), (32, 128, 1, [1]), (32, 256, 0, [1])]
    assert report.budgets(report.summarize([run_file(tmp_path / "a.csv", steps)])) == {("title", 1, 32): 64}


def test_budget_ignores_counts_missing_from_a_run(tmp_path):
    report = report_module()
    runs = [
        run_file(tmp_path / "a.csv", [(32, 64, 0, [1]), (32, 128, 0, [1])]),
        run_file(tmp_path / "b.csv", [(32, 64, 0, [1])]),
    ]
    assert report.budgets(report.summarize(runs)) == {("title", 1, 32): 64}


@pytest.mark.parametrize(("interval", "disabled"), [(4000, True), (16700, False)])
def test_v_sync_counts_as_disabled_only_well_above_60_fps(tmp_path, interval, disabled):
    report = report_module()
    run = run_file(tmp_path / "a.csv", [(32, 0, 0, [interval])], vsync=0)
    assert report.v_sync_disabled(report.summarize([run])) is disabled


def test_v_sync_counts_as_on_when_frames_still_arrive_in_bursts_at_60_hz(tmp_path):
    report = report_module()
    run = run_file(tmp_path / "a.csv", [(32, 0, 0, [1000, 15600] * 20 + [1000])], vsync=0)
    assert report.v_sync_disabled(report.summarize([run])) is False


def test_report_rejects_a_file_without_rows(tmp_path):
    report = report_module()
    empty = tmp_path / "empty.csv"
    empty.write_text(HEADER, encoding="utf-8")
    with pytest.raises(ValueError, match="no frames"):
        report.summarize([empty])


@pytest.mark.parametrize(("platform", "variant"), [("desktop", "offline"), ("vita", "forest"), ("vita", "profile")])
def test_build_refuses_the_probe_outside_the_vita_offline_variant(tmp_path, platform, variant):
    result = subprocess.run(
        ["bash", "vita/build.sh", platform, variant, str(tmp_path)],
        cwd=ROOT,
        env={**os.environ, "COMBAT_SPRITE_PROBE": "ON"},
        capture_output=True,
        text=True,
    )
    assert result.returncode == 2
    assert "COMBAT_SPRITE_PROBE" in result.stderr
