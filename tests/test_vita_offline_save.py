import os
import pytest
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
TABLES = ROOT / ".tools" / "vita-offline"


def test_offline_save_record_holds_progress_and_migrates_old_records(tmp_path):
    if not (TABLES / "content_data.h").exists():
        pytest.skip("run task vita:offline:content first")
    binary = tmp_path / "test_progress_record"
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
            str(SOURCE / "test_progress_record.c"),
            str(SOURCE / "forest_progress.c"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    # The second process reads what the first one saved, as a relaunch does.
    subprocess.run([binary, tmp_path, "write"], check=True)
    subprocess.run([binary, tmp_path, "read"], check=True)
