import os
import pytest
import subprocess
import sys
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "vita" / "combat"


def test_benchmark_summary(tmp_path):
    executable = tmp_path / "test_benchmark"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(SOURCE / "test_benchmark.c"),
            str(SOURCE / "benchmark.c"),
            "-o",
            str(executable),
        ],
        check=True,
    )
    subprocess.run([executable], check=True)


def test_profile_report_requires_complete_trials(tmp_path):
    path = tmp_path / "frames.csv"
    rows = ["enemies,layout,repeat,frame,interval_us"]
    for enemies in (96, 240):
        for layout in ("gathered", "scattered"):
            for repeat in (1, 2, 3):
                for frame in range(298):
                    interval = 51000 if frame == 0 else 16667
                    rows.append(f"{enemies},{layout},{repeat},{frame},{interval}")
    command = [sys.executable, str(SOURCE / "report.py"), str(path)]
    path.write_text("\n".join(rows))
    output = subprocess.check_output(command, text=True)
    assert "240 scattered 894 16667 16667 51000 3 3" in output
    for bad in (rows[:-298], rows[:-1] + [rows[-2]], rows[:-1] + ["240,scattered,3,297,0"]):
        path.write_text("\n".join(bad))
        with pytest.raises(subprocess.CalledProcessError):
            subprocess.run(command, check=True)
