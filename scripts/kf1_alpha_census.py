"""Report texture alpha for the Mountain Pass static meshes and decoration in mesh.json."""

import argparse
import json
from pathlib import Path
from PIL import Image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mesh", type=Path)
    args = parser.parse_args()
    mesh = json.loads(args.mesh.read_text())
    slots = {
        primitive["material"]
        for node in mesh["meshes"]
        if node["name"].startswith("StaticMeshActor") or node["name"] == "Decoration"
        for primitive in node["primitives"]
    }
    rows = []
    for slot in sorted(slots):
        material = mesh["materials"][slot]
        texture = material.get("texture")
        row = {"slot": slot, "material": material.get("name"), "mode": material["alphaMode"], "texture": texture}
        if texture:
            with Image.open(args.mesh.parent / texture) as image:
                alpha = image.convert("RGBA").getchannel("A")
            width, height = alpha.size
            histogram = alpha.histogram()
            border = [
                *alpha.crop((0, 0, width, 1)).tobytes(),
                *alpha.crop((0, height - 1, width, height)).tobytes(),
                *alpha.crop((0, 0, 1, height)).tobytes(),
                *alpha.crop((width - 1, 0, width, height)).tobytes(),
            ]
            row.update(
                below_cutoff=sum(histogram[:128]) / (width * height),
                mean_alpha=sum(value * count for value, count in enumerate(histogram)) / (width * height),
                border_below_cutoff=sum(value < 128 for value in border) / len(border),
            )
        rows.append(row)
    print(json.dumps(rows, indent=2))


if __name__ == "__main__":
    main()
