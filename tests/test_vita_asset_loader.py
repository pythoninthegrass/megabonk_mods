import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"


def test_asset_loader_fixture(tmp_path):
    binary = tmp_path / "test_asset_loader"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-DCOMBAT_DESKTOP",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{SOURCE}",
            str(SOURCE / "test_asset_loader.c"),
            str(SOURCE / "asset_loader.c"),
            str(SOURCE / "sprite_assets.c"),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True, cwd=tmp_path)