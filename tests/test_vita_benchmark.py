import os
import pytest
import subprocess
import sys
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "vita" / "combat"


@pytest.mark.parametrize("stress", [False, True])
def test_benchmark_summary(tmp_path, stress):
    executable = tmp_path / "test_benchmark"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            *(["-DCOMBAT_PROFILE_STRESS"] if stress else []),
            str(SOURCE / "test_benchmark.c"),
            str(SOURCE / "benchmark.c"),
            "-o",
            str(executable),
        ],
        check=True,
    )
    subprocess.run([executable], check=True)


@pytest.mark.parametrize("stress", [False, True])
def test_profile_report_requires_complete_trials(tmp_path, stress):
    path = tmp_path / "frames.csv"
    rows = ["enemies,layout,repeat,frame,interval_us"]
    counts = (96, 240, 500, 1000) if stress else (96, 240)
    for enemies in counts:
        for layout in ("gathered", "scattered"):
            for repeat in (1, 2, 3):
                for frame in range(298):
                    interval = 51000 if frame == 0 else 16667
                    rows.append(f"{enemies},{layout},{repeat},{frame},{interval}")
    command = [sys.executable, str(SOURCE / "report.py"), str(path)]
    if stress:
        command.append("--stress")
    path.write_text("\n".join(rows))
    output = subprocess.check_output(command, text=True)
    assert f"{counts[-1]} scattered 894 16667 16667 51000 3 3" in output
    for bad in (rows[:-298], rows[:-1] + [rows[-2]], rows[:-1] + [f"{counts[-1]},scattered,3,297,0"]):
        path.write_text("\n".join(bad))
        with pytest.raises(subprocess.CalledProcessError):
            subprocess.run(command, check=True)


def test_profile_report_reconciles_phase_samples(tmp_path):
    path = tmp_path / "frames.csv"
    header = (
        "enemies,layout,repeat,frame,interval_us,simulation_us,submission_us,"
        "present_us,sleep_requested_us,sleep_actual_us,overhead_us"
    )
    rows = [header]
    for enemies in (96, 240):
        for layout in ("gathered", "scattered"):
            for repeat in (1, 2, 3):
                for frame in range(295):
                    rows.append(f"{enemies},{layout},{repeat},{frame},17000,1,2,3,15000,16000,994")
    command = [sys.executable, str(SOURCE / "report.py"), str(path)]
    path.write_text("\n".join(rows))
    output = subprocess.check_output(command, text=True)
    assert "240 scattered sleep_actual 885 16000.000 16000.000 16000 16000 16000" in output
    assert "240 scattered sleep_delta 885 1000.000 1000.000 1000 1000 1000" in output
    for replacement in (
        "240,scattered,3,294,17000,1,2,3,15000,16000,993",
        "240,scattered,3,294,17000,-1,2,3,15000,16000,996",
        "240,scattered,3,294,17000,1,2,3,15000,,994",
        "240,scattered,3,294,17000,1,2,3,0,16000,994",
    ):
        path.write_text("\n".join(rows[:-1] + [replacement]))
        result = subprocess.run(command, capture_output=True, text=True)
        assert result.returncode != 0
        assert "Invalid sample" in result.stderr
