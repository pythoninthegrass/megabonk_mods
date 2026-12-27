import os
import pytest
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
TABLES = ROOT / ".tools" / "vita-offline"


def test_map_and_tier_unlock_gates_and_new_progress_flags(tmp_path):
    if not (TABLES / "content_tables.h").exists():
        pytest.skip("run task vita:offline:content first")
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
            f"-I{TABLES}",
            str(SOURCE / "test_progress_gates.c"),
            str(SOURCE / "forest_progress.c"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary, str(tmp_path)], check=True)
