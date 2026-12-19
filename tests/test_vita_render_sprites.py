import numpy as np
import pytest
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

import render_vita_sprites as sprites  # noqa: E402

RED, GREEN = (255, 0, 0), (0, 255, 0)


def quad(x0, x1, z0, z1, y):
    verts = [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)]
    uvs = [(0, 0), (1, 0), (1, 1), (0, 1)]
    return verts, uvs


def mesh_of(*quads):
    verts, uvs, faces = [], [], []
    for qv, qt in quads:
        base = len(verts)
        verts += qv
        uvs += qt
        faces += [[(base + i, base + i) for i in tri] for tri in ((0, 1, 2), (0, 2, 3))]
    return np.array(verts, float), np.array(uvs, float), faces


def solid(color):
    return np.full((2, 2, 3), color, np.uint8)


def pixel(image, x, y):
    return tuple(int(c) for c in image[y, x][:3])


def test_parse_obj_reads_vertices_uvs_and_fans_quads():
    text = "v 0 0 0\nv 1 0 0\nv 1 0 1\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\nvn 0 1 0\nf 1/1/1 2/2/1 3/3/1 4/4/1\n"
    verts, uvs, faces = sprites.parse_obj(text)
    assert verts.shape == (4, 3) and uvs.shape == (4, 2)
    assert faces == [[(0, 0), (1, 1), (2, 2)], [(0, 0), (2, 2), (3, 3)]]


def test_front_view_puts_plus_x_on_the_right():
    texture = np.array([[RED, GREEN], [RED, GREEN]], np.uint8)
    verts, uvs, faces = mesh_of(quad(0, 2, 0, 4, 0))
    image = sprites.render_billboard(verts, uvs, faces, texture, 8, front_sign=-1)
    assert pixel(image, 0, 4) == RED and pixel(image, image.shape[1] - 2, 4) == GREEN


def test_back_view_mirrors_the_front_view():
    texture = np.array([[RED, GREEN], [RED, GREEN]], np.uint8)
    verts, uvs, faces = mesh_of(quad(0, 2, 0, 4, 0))
    image = sprites.render_billboard(verts, uvs, faces, texture, 8, front_sign=1)
    assert pixel(image, 0, 4) == GREEN and pixel(image, image.shape[1] - 2, 4) == RED


def test_the_surface_nearer_the_viewer_wins():
    verts, uvs, faces = mesh_of(quad(0, 2, 0, 4, 0), quad(0, 2, 0, 4, -1))
    uvs[:4] = [(0, 0)] * 4
    uvs[4:] = [(1, 0)] * 4
    texture = np.array([[RED, GREEN], [RED, GREEN]], np.uint8)
    front = sprites.render_billboard(verts, uvs, faces, texture, 8, front_sign=-1)
    back = sprites.render_billboard(verts, uvs, faces, texture, 8, front_sign=1)
    assert pixel(front, 2, 4) == GREEN
    assert pixel(back, 2, 4) == RED


def test_size_follows_the_mesh_aspect_and_outside_is_transparent():
    verts = [(0, 0, 0), (2, 0, 0), (0, 0, 4)]
    uvs = [(0, 0), (1, 0), (0, 1)]
    image = sprites.render_billboard(
        np.array(verts, float), np.array(uvs, float), [[(0, 0), (1, 1), (2, 2)]], solid(RED), 8, front_sign=-1
    )
    assert image.shape == (8, 5, 4)
    assert image[0, 0, 3] == 255 and image[7, 0, 3] == 255 and image[7, 3, 3] == 255
    assert image[0, 3, 3] == 0


def test_registry_pins_the_pinned_build_asset_ids():
    assert sprites.SPRITES["lilbark"].mesh_id == 1900 and sprites.SPRITES["lilbark"].output == "LilBark.png"
    assert sprites.SPRITES["fox"].mesh_id == 1831 and sprites.SPRITES["fox"].texture_file == "sharedassets0.assets"
    assert all(spec.front_sign == -1 for spec in sprites.SPRITES.values())


GAME_DATA = None
try:
    from megabonk_harness.game_paths import game_dir

    GAME_DATA = game_dir() / "Megabonk_Data"
except Exception:  # pragma: no cover - no game on this host
    pass


@pytest.mark.skipif(GAME_DATA is None or not (GAME_DATA / "sharedassets1.assets").exists(), reason="game data not installed")
@pytest.mark.parametrize("name,shape", [("lilbark", (256, 204)), ("fox", (256, 148))])
def test_real_sprites_are_grounded_and_fill_the_frame_height(name, shape):
    image = sprites.render_sprite(GAME_DATA, sprites.SPRITES[name], 256)
    assert image.shape[:2] == shape
    # The extreme vertices sit on the edge rows, which a pixel-center fill can leave empty.
    assert image[:2, :, 3].any() and image[-2:, :, 3].any()


@pytest.mark.skipif(GAME_DATA is None or not (GAME_DATA / "sharedassets1.assets").exists(), reason="game data not installed")
@pytest.mark.parametrize("name,low,high", [("calciumdad", 0.35, 0.5), ("ghostham", 1.2, 1.5)])
def test_miniboss_sprites_are_grounded_and_in_their_aspect_range(name, low, high):
    image = sprites.render_sprite(GAME_DATA, sprites.SPRITES[name], 256)
    assert image.shape[0] == 256
    assert low <= image.shape[1] / image.shape[0] <= high
    # Thin bone and crown tips can leave the extreme rows empty, so the sprite must reach within 6 rows of both edges.
    assert image[:6, :, 3].any() and image[-6:, :, 3].any()


@pytest.mark.skipif(GAME_DATA is None or not (GAME_DATA / "sharedassets1.assets").exists(), reason="game data not installed")
@pytest.mark.parametrize("name,low,high", [("mummy", 0.4, 0.5), ("scorpion", 0.7, 0.85), ("ghostgreater", 0.3, 0.42)])
def test_enemy_sprites_exist_and_fill_the_frame_height(name, low, high):
    image = sprites.render_sprite(GAME_DATA, sprites.SPRITES[name], 256)
    assert image.shape[0] == 256
    assert low <= image.shape[1] / image.shape[0] <= high
    assert image[:6, :, 3].any() and image[-6:, :, 3].any()
