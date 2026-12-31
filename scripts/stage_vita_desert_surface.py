"""Add the pinned game's sand texture and water color to staged Vita preview art."""

import argparse
import json
import tempfile
from pathlib import Path
from PIL import Image

SLOT = "surface.desert"
ATLAS = "DesertSurface.png"
TILE = 128
SAND = 3 * TILE
WATER_ROWS = 16


def stage_surface(directory, sand, water):
    manifest = directory / "asset_manifest.json"
    data = json.loads(manifest.read_text(encoding="utf-8"))
    slots = [entry for entry in data["slots"] if entry["slot"] != SLOT]
    slots.append({"slot": SLOT, "file": ATLAS})
    data["slots"] = slots

    atlas = Image.new("RGB", (SAND, SAND + WATER_ROWS), water)
    tile = sand.convert("RGB").resize((TILE, TILE))
    for y in range(0, SAND, TILE):
        for x in range(0, SAND, TILE):
            atlas.paste(tile, (x, y))

    with tempfile.TemporaryDirectory(dir=directory) as scratch:
        image = Path(scratch) / ATLAS
        staged_manifest = Path(scratch) / manifest.name
        atlas.save(image)
        staged_manifest.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
        image.replace(directory / ATLAS)
        staged_manifest.replace(manifest)


def installed_surface(data_dir):
    import UnityPy

    env = UnityPy.load(str(data_dir / "sharedassets1.assets"))
    materials = {9: "m_1_TerrainDesert", 35: "WaterDesert"}
    found = {}
    for obj in env.objects:
        if obj.type.name == "Material" and obj.path_id in materials:
            material = obj.read()
            if material.m_Name == materials[obj.path_id]:
                found[material.m_Name] = material.m_SavedProperties
    if len(found) != len(materials):
        raise ValueError("Desert materials do not match the supported PC build")
    sand = dict(found["m_1_TerrainDesert"].m_TexEnvs)["_MainTex"].m_Texture.read()
    if sand.m_Name != "SandNew":
        raise ValueError("Desert sand does not match the supported PC build")
    water = dict(found["WaterDesert"].m_Colors)["_TopColor"]
    return sand.image, tuple(round(channel * 255) for channel in (water.r, water.g, water.b))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", type=Path, help="existing local art stage containing asset_manifest.json")
    parser.add_argument("--data-dir", type=Path, help="Megabonk_Data (default: the resolved game install)")
    args = parser.parse_args()
    data_dir = args.data_dir
    if data_dir is None:
        from megabonk_harness.game_paths import game_dir

        data_dir = game_dir() / "Megabonk_Data"
    stage_surface(args.stage, *installed_surface(data_dir))
    print(f"staged {args.stage / ATLAS}")


if __name__ == "__main__":
    main()
