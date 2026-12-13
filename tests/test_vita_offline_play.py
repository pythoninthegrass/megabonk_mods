import os
import pytest
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
TABLES = ROOT / ".tools" / "vita-offline"


def test_offline_starter_sword_hits_nearby_enemies_on_its_attack_cycle(tmp_path):
    if not (TABLES / "content_tables.h").exists():
        pytest.skip("run task vita:offline:content first")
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
            f"-I{TABLES}",
            *(str(SOURCE / name) for name in ("test_offline_sword.c", "combat.c", "character.c", "upgrades.c", "forest.c")),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True, cwd=tmp_path)


def test_offline_fox_fires_the_firestaff_from_catalog_stats(tmp_path):
    if not (TABLES / "content_tables.h").exists():
        pytest.skip("run task vita:offline:content first")
    binary = tmp_path / "test_offline_fox"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-DCOMBAT_OFFLINE",
            "-DCOMBAT_FOREST_RUN",
            f"-I{TABLES}",
            *(str(SOURCE / name) for name in ("test_offline_fox.c", "combat.c", "character.c", "upgrades.c", "forest.c")),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True, cwd=tmp_path)
