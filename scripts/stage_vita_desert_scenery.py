"""Stage Desert scenery billboards rendered from the local pinned PC install."""

import argparse
import json
import tempfile
from pathlib import Path
from PIL import Image
from render_vita_sprites import SpriteSpec, render_sprite

ASSETS = "sharedassets1.assets"
SCENERY = {
    "deco.desert_bush": SpriteSpec(1864, ASSETS, 1133, ASSETS, "DesertBush.png"),
    "deco.desert_cactus_1": SpriteSpec(1892, ASSETS, 1032, ASSETS, "DesertCactus1.png"),
    "deco.desert_cactus_2": SpriteSpec(1825, ASSETS, 1032, ASSETS, "DesertCactus2.png"),
    "deco.desert_tree_1": SpriteSpec(1817, ASSETS, 1415, ASSETS, "DesertTree1.png"),
    "deco.desert_tree_2": SpriteSpec(1469, ASSETS, 1415, ASSETS, "DesertTree2.png"),
}


def stage_scenery(directory, images):
    manifest = directory / "asset_manifest.json"
    data = json.loads(manifest.read_text(encoding="utf-8"))
    slots = [entry for entry in data["slots"] if entry["slot"] not in SCENERY]
    with tempfile.TemporaryDirectory(dir=directory) as scratch:
        scratch = Path(scratch)
        for slot, spec in SCENERY.items():
            images[slot].save(scratch / spec.output)
            slots.append({"slot": slot, "file": spec.output})
        data["slots"] = slots
        (scratch / manifest.name).write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
        for spec in SCENERY.values():
            (scratch / spec.output).replace(directory / spec.output)
        (scratch / manifest.name).replace(manifest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", type=Path, help="existing local art stage containing asset_manifest.json")
    parser.add_argument("--data-dir", type=Path, help="Megabonk_Data (default: the resolved game install)")
    args = parser.parse_args()
    data_dir = args.data_dir
    if data_dir is None:
        from megabonk_harness.game_paths import game_dir

        data_dir = game_dir() / "Megabonk_Data"
    images = {slot: Image.fromarray(render_sprite(data_dir, spec, 128, texture_alpha=True)) for slot, spec in SCENERY.items()}
    stage_scenery(args.stage, images)


if __name__ == "__main__":
    main()
