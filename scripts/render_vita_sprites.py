"""Render the Vita preview's Lil Bark, Fox, Calcium's Dad, Ghostham, Mummy, Scorpion and Greater Ghost sprites from the shipped game's meshes and textures."""

import argparse
import numpy as np
import sys
from dataclasses import dataclass
from pathlib import Path
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))


@dataclass(frozen=True)
class SpriteSpec:
    mesh_id: int
    mesh_file: str
    texture_id: int
    texture_file: str
    output: str
    # +1 views the model from +Y, -1 from -Y; both meshes face -Y in their exported frame.
    front_sign: int = -1


# Path ids are from the pinned game build.
SPRITES = {
    "lilbark": SpriteSpec(1900, "sharedassets1.assets", 546, "sharedassets1.assets", "LilBark.png"),
    "fox": SpriteSpec(1831, "sharedassets1.assets", 77, "sharedassets0.assets", "FoxWizard.png"),
    # Calcium's Dad is the Skeleton King's first baked animation frame; Ghostham is the Monke mesh with the ghost texture.
    "calciumdad": SpriteSpec(1793, "sharedassets1.assets", 1308, "sharedassets1.assets", "CalciumDad.png"),
    "ghostham": SpriteSpec(1488, "sharedassets1.assets", 521, "sharedassets1.assets", "Ghostham.png"),
    # The Mummy and Scorpion are baked-animation frame meshes; the Greater Ghost is the ghost mesh with the black ghost texture.
    "mummy": SpriteSpec(1534, "sharedassets1.assets", 751, "sharedassets1.assets", "Mummy.png"),
    "scorpion": SpriteSpec(1713, "sharedassets1.assets", 1373, "sharedassets1.assets", "Scorpion.png"),
    "ghostgreater": SpriteSpec(1843, "sharedassets1.assets", 687, "sharedassets1.assets", "GhostGreater.png"),
}


def parse_obj(text):
    """Read UnityPy's OBJ export into (vertices, uvs, faces); a face is a list of (vertex, uv) index pairs."""
    verts, uvs, faces = [], [], []
    for line in text.splitlines():
        parts = line.split()
        if not parts:
            continue
        if parts[0] == "v":
            verts.append([float(x) for x in parts[1:4]])
        elif parts[0] == "vt":
            uvs.append([float(x) for x in parts[1:3]])
        elif parts[0] == "f":
            corners = [tuple(int(i) - 1 for i in c.split("/")[:2]) for c in parts[1:]]
            faces += [[corners[0], corners[i], corners[i + 1]] for i in range(1, len(corners) - 1)]
    return np.array(verts), np.array(uvs), faces


def render_billboard(verts, uvs, faces, texture, height, front_sign):
    """Orthographic render of a Z-up mesh seen along Y, nearest-neighbor textured, on a transparent background.

    UnityPy negates x on export, so with front_sign -1 (viewer at -Y) +X is to the right.
    """
    x0, x1 = verts[:, 0].min(), verts[:, 0].max()
    z0, z1 = verts[:, 2].min(), verts[:, 2].max()
    scale = (height - 1) / (z1 - z0)
    width = int(np.ceil((x1 - x0) * scale)) + 1
    image = np.zeros((height, width, 4), np.uint8)
    depth = np.full((height, width), -np.inf)
    tex_h, tex_w = texture.shape[:2]
    screen_x = (verts[:, 0] - x0) * scale if front_sign < 0 else (x1 - verts[:, 0]) * scale
    screen_y = (z1 - verts[:, 2]) * scale
    for face in faces:
        vi = [c[0] for c in face]
        uv = uvs[[c[1] for c in face]]
        px, py, nearness = screen_x[vi], screen_y[vi], front_sign * verts[vi, 1]
        den = (py[1] - py[2]) * (px[0] - px[2]) + (px[2] - px[1]) * (py[0] - py[2])
        if abs(den) < 1e-9:
            continue
        lo_x, hi_x = int(max(px.min(), 0)), int(min(np.ceil(px.max()), width - 1))
        lo_y, hi_y = int(max(py.min(), 0)), int(min(np.ceil(py.max()), height - 1))
        gx, gy = np.meshgrid(np.arange(lo_x, hi_x + 1), np.arange(lo_y, hi_y + 1))
        a = ((py[1] - py[2]) * (gx - px[2]) + (px[2] - px[1]) * (gy - py[2])) / den
        b = ((py[2] - py[0]) * (gx - px[2]) + (px[0] - px[2]) * (gy - py[2])) / den
        c = 1 - a - b
        inside = (a >= -1e-6) & (b >= -1e-6) & (c >= -1e-6)
        if not inside.any():
            continue
        z = a * nearness[0] + b * nearness[1] + c * nearness[2]
        u = a * uv[0, 0] + b * uv[1, 0] + c * uv[2, 0]
        v = a * uv[0, 1] + b * uv[1, 1] + c * uv[2, 1]
        rows = np.clip(((1 - v) * (tex_h - 1)).round().astype(int), 0, tex_h - 1)
        cols = np.clip((u * (tex_w - 1)).round().astype(int) % tex_w, 0, tex_w - 1)
        colors = texture[rows, cols]
        window = depth[lo_y : hi_y + 1, lo_x : hi_x + 1]
        rgba = colors if colors.shape[2] == 4 else np.dstack([colors, np.full(colors.shape[:2], 255, np.uint8)])
        win = inside & (z > window) & (rgba[:, :, 3] > 0)
        window[win] = z[win]
        image[lo_y : hi_y + 1, lo_x : hi_x + 1][win] = rgba[win]
    return image


def render_sprite(data_dir, spec, height, *, texture_alpha=False):
    """Read the sprite's mesh and texture from the game's asset files and render it."""
    import UnityPy

    def read(file_name, path_id, type_name):
        env = UnityPy.load(str(Path(data_dir) / file_name))
        for obj in env.objects:
            if obj.path_id == path_id and obj.type.name == type_name:
                return obj.read()
        raise SystemExit(f"{type_name} {path_id} not found in {file_name}")

    mesh = read(spec.mesh_file, spec.mesh_id, "Mesh")
    mode = "RGBA" if texture_alpha else "RGB"
    texture = np.array(read(spec.texture_file, spec.texture_id, "Texture2D").image.convert(mode))
    verts, uvs, faces = parse_obj(mesh.export())
    return render_billboard(verts, uvs, faces, texture, height, spec.front_sign)


def main():
    from megabonk_harness.game_paths import game_dir

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out_dir", type=Path, help="directory for the PNGs, such as the staged art directory under .tools/")
    parser.add_argument("sprites", nargs="*", choices=list(SPRITES), help="sprites to render (default: all)")
    parser.add_argument("--height", type=int, default=256, help="sprite height in pixels")
    parser.add_argument(
        "--data-dir", type=Path, default=None, help="Megabonk_Data directory (default: the resolved game install)"
    )
    args = parser.parse_args()
    data_dir = args.data_dir or game_dir() / "Megabonk_Data"
    args.out_dir.mkdir(parents=True, exist_ok=True)
    for name in args.sprites or list(SPRITES):
        spec = SPRITES[name]
        image = render_sprite(data_dir, spec, args.height)
        Image.fromarray(image).save(args.out_dir / spec.output)
        print(f"{args.out_dir / spec.output} {image.shape[1]}x{image.shape[0]}")


if __name__ == "__main__":
    main()
