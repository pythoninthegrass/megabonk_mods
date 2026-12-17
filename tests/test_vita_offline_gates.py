import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"


def test_map_and_tier_unlock_gates_and_new_progress_flags(tmp_path):
    binary = tmp_path / "test_progress_gates"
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
            "-DCOMBAT_OFFLINE",
            str(SOURCE / "test_progress_gates.c"),
            str(SOURCE / "forest_progress.c"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary, str(tmp_path)], check=True)
