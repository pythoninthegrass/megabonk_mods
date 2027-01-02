import os
import subprocess
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "vita" / "combat"


def test_forest_layout_and_traversal(tmp_path):
    binary = tmp_path / "test_forest"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(SOURCE / "test_forest.c"),
            str(SOURCE / "forest.c"),
            str(SOURCE / "consistent_random.c"),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


def test_forest_progress_survives_relaunch_and_partial_write(tmp_path):
    binary = tmp_path / "test_forest_progress"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(SOURCE / "test_forest_progress.c"),
            str(SOURCE / "forest_progress.c"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    save = tmp_path / "progress"
    subprocess.run([binary, "write", save], check=True)
    subprocess.run([binary, "read", save], check=True)
    save.with_suffix(".0").write_bytes(b"truncated record")
    subprocess.run([binary, "fallback", save], check=True)


def test_forest_run_pacing_summary(tmp_path):
    binary = tmp_path / "test_forest_pacing"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(SOURCE / "test_forest_pacing.c"),
            str(SOURCE / "forest_pacing.c"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


def test_forest_only_harness_refuses_the_offline_setup_commands(tmp_path):
    binary = tmp_path / "test_harness_forest"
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
            "-DCOMBAT_FOREST_RUN",
            "-DCOMBAT_HARNESS",
            *(
                str(SOURCE / f"{name}.c")
                for name in (
                    "test_harness_forest",
                    "harness",
                    "harness_json",
                    "combat",
                    "character",
                    "upgrades",
                    "forest",
                    "consistent_random",
                )
            ),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


def test_forest_wireless_dagger(tmp_path):
    binary = tmp_path / "test_forest_dagger"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-DCOMBAT_FOREST_RUN",
            *(
                str(SOURCE / name)
                for name in ("test_forest_dagger.c", "combat.c", "character.c", "upgrades.c", "forest.c", "consistent_random.c")
            ),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)
