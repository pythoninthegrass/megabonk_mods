import os
import pytest
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
TABLES = ROOT / ".tools" / "vita-offline"


def run_fixture(tmp_path, name):
    if not (TABLES / "content_tables.h").exists():
        pytest.skip("run task vita:offline:content first")
    binary = tmp_path / name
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
            *(str(SOURCE / f"{source}.c") for source in (name, "combat", "character", "upgrades", "forest")),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True, cwd=tmp_path)


def test_offline_starter_sword_hits_nearby_enemies_on_its_attack_cycle(tmp_path):
    run_fixture(tmp_path, "test_offline_sword")


def test_offline_fox_fires_the_firestaff_from_catalog_stats(tmp_path):
    run_fixture(tmp_path, "test_offline_fox")


def test_offline_tier_stages_transition_through_portals_and_scale_bosses(tmp_path):
    run_fixture(tmp_path, "test_offline_stages")


def test_offline_tier_three_final_boss_portal_and_fight(tmp_path):
    run_fixture(tmp_path, "test_offline_final_boss")
