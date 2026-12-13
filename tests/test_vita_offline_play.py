import os
import subprocess
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "vita" / "combat"


def test_offline_starter_sword_hits_nearby_enemies_on_its_attack_cycle(tmp_path):
    binary = tmp_path / "test_offline_sword"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-DCOMBAT_OFFLINE",
            "-DCOMBAT_FOREST_RUN",
            *(str(SOURCE / name) for name in ("test_offline_sword.c", "combat.c", "character.c", "upgrades.c", "forest.c")),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True, cwd=tmp_path)
