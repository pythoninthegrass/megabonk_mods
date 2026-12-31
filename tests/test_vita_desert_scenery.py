import json
import os
import subprocess
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
sys.path.insert(0, str(ROOT / "scripts"))


def test_stage_scenery_replaces_only_desert_prop_slots(tmp_path):
    from stage_vita_desert_scenery import SCENERY, stage_scenery

    manifest = tmp_path / "asset_manifest.json"
    surface = {"slot": "surface.desert", "file": "Sand.png"}
    manifest.write_text(json.dumps({"slots": [surface, {"slot": "deco.desert_bush", "file": "Old.png"}]}))
    images = {slot: Image.new("RGBA", (2, 3), (1, 2, 3, 128)) for slot in SCENERY}
    stage_scenery(tmp_path, images)
    stage_scenery(tmp_path, images)

    slots = json.loads(manifest.read_text())["slots"]
    assert slots[0] == surface
    assert {row["slot"] for row in slots[1:]} == set(SCENERY)
    assert len(slots) == 6
    for row in slots[1:]:
        with Image.open(tmp_path / row["file"]) as image:
            assert image.getpixel((0, 0)) == (1, 2, 3, 128)


def test_desert_scenery_placement_and_culling(tmp_path):
    binary = tmp_path / "test_scenery"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-ffp-contract=off",
            *(
                str(SOURCE / name)
                for name in ("test_desert_scenery.c", "desert_scenery.c", "desert.c", "consistent_random.c", "camera.c")
            ),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)
