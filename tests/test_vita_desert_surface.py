import json
import sys
from pathlib import Path
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))


def test_stage_surface_atlas_preserves_existing_entries(tmp_path):
    from stage_vita_desert_surface import stage_surface

    manifest = tmp_path / "asset_manifest.json"
    fox = {"slot": "character.fox", "file": "Fox.png"}
    manifest.write_text(json.dumps({"format": "megabonk-vita-asset-manifest/v1", "slots": [fox]}))
    sand = Image.new("RGB", (128, 128), (200, 120, 40))
    sand.putpixel((1, 1), (215, 133, 60))
    water = (40, 118, 93)
    stage_surface(tmp_path, sand, water)
    stage_surface(tmp_path, sand, water)

    assert json.loads(manifest.read_text())["slots"] == [
        fox,
        {"slot": "surface.desert", "file": "DesertSurface.png"},
    ]
    with Image.open(tmp_path / "DesertSurface.png") as atlas:
        assert atlas.size == (384, 400)
        assert atlas.getpixel((1, 1)) == atlas.getpixel((129, 257)) == (215, 133, 60)
        assert atlas.getpixel((192, 392)) == water
