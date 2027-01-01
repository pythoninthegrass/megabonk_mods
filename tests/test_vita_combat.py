import os
import pytest
import subprocess
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "vita" / "combat"


@pytest.mark.parametrize("stress", [False, True])
def test_vita_combat_simulation(tmp_path, stress):
    binary = tmp_path / "test_combat"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            *(["-DCOMBAT_PROFILE_STRESS"] if stress else []),
            str(SOURCE / "test_combat.c"),
            str(SOURCE / "combat.c"),
            str(SOURCE / "character.c"),
            str(SOURCE / "upgrades.c"),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


@pytest.mark.parametrize("forest", [False, True])
def test_builds_without_a_catalog_keep_one_contact_hit_a_second(tmp_path, forest):
    binary = tmp_path / "test_contact_other_builds"
    names = ["test_contact_other_builds", "combat", "character", "upgrades"]
    if forest:
        names += ["forest", "consistent_random"]
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            *(["-DCOMBAT_FOREST_RUN"] if forest else []),
            *(str(SOURCE / f"{name}.c") for name in names),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


def test_vita_upgrade_offers(tmp_path):
    binary = tmp_path / "test_upgrades"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(SOURCE / "test_upgrades.c"),
            str(SOURCE / "upgrades.c"),
            str(SOURCE / "character.c"),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)
