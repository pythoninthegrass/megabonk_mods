import os
import pytest
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
sys.path.insert(0, str(SOURCE))

import sprite_fixture  # noqa: E402

FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-DCOMBAT_DESKTOP", "-DCOMBAT_OFFLINE", f"-I{SOURCE}"]
TRACKED = ["-Dmalloc=test_malloc", "-Drealloc=test_realloc", "-Dfree=test_free", "-include", str(SOURCE / "test_alloc.h")]


def build(directory, name):
    compiler = os.environ.get("CC", "cc")
    objects = []
    for source in (name, "test_alloc", "asset_loader", "sprite_assets"):
        extra = TRACKED if source in ("asset_loader", "sprite_assets") else []
        objects.append(str(directory / f"{source}.o"))
        subprocess.run([compiler, *FLAGS, *extra, "-c", str(SOURCE / f"{source}.c"), "-o", objects[-1]], check=True)
    binary = directory / name
    subprocess.run([compiler, *objects, "-lm", "-o", str(binary)], check=True)
    return binary


@pytest.fixture(scope="module")
def budget(tmp_path_factory):
    return build(tmp_path_factory.mktemp("budget"), "test_sprite_budget")


def check(budget, directory):
    return subprocess.run([budget, directory], capture_output=True, text=True)


def test_each_sprite_is_released_before_the_next(tmp_path):
    sprite_fixture.write_set(tmp_path / "planned", sprite_fixture.planned_slots(), 8, 8)
    subprocess.run([build(tmp_path, "test_sprite_stream"), tmp_path / "planned"], check=True)


def test_the_planned_set_at_full_size_fits_both_budgets(budget, tmp_path):
    slots = sprite_fixture.planned_slots()
    assert len(slots) == len(set(slots)) == 230
    sprite_fixture.write_set(tmp_path, slots, 256, 256)
    result = check(budget, tmp_path)
    assert result.returncode == 0, result.stdout
    assert "entries=230 loaded=230" in result.stdout


def test_an_image_too_large_to_decode_fails_the_heap_budget(budget, tmp_path):
    sprite_fixture.write_set(tmp_path, ["character.fox"], 1024, 1024)
    result = check(budget, tmp_path)
    assert result.returncode == 1 and "FAIL: heap budget" in result.stdout


def test_too_many_large_textures_fail_the_texture_budget(budget, tmp_path):
    (tmp_path / "large.png").write_bytes(sprite_fixture.solid_png(512, 512))
    sprite_fixture.write_manifest(tmp_path, [{"slot": f"item.{index}", "file": "large.png"} for index in range(110)])
    result = check(budget, tmp_path)
    assert result.returncode == 1 and "FAIL: texture budget" in result.stdout
    assert "FAIL: heap" not in result.stdout


def test_more_entries_than_the_table_holds_fails(budget, tmp_path):
    (tmp_path / "small.png").write_bytes(sprite_fixture.solid_png(2, 2))
    sprite_fixture.write_manifest(tmp_path, [{"slot": f"item.{index}", "file": "small.png"} for index in range(257)])
    result = check(budget, tmp_path)
    assert result.returncode == 1 and "FAIL: capacity" in result.stdout


def test_a_file_that_would_draw_graybox_fails(budget, tmp_path):
    sprite_fixture.write_manifest(tmp_path, [{"slot": "item.gone", "file": "gone.png"}])
    result = check(budget, tmp_path)
    assert result.returncode == 1 and "FAIL: fallback" in result.stdout
