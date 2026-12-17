import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"


def test_actor_scale_fixture(tmp_path):
    binary = tmp_path / "test_actor_scale"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{SOURCE}",
            str(SOURCE / "test_actor_scale.c"),
            str(SOURCE / "actor_scale.c"),
            str(SOURCE / "camera.c"),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True, cwd=tmp_path)
