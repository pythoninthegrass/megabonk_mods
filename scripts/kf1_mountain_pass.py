#!/usr/bin/env python3
import argparse
import hashlib
import json
import kf1_bsp
import level_geometry as geometry
import math
import random
import re
import struct
from build_thps_level import (
    BOSS_HIDDEN_CHILDREN,
    BOSS_SPAWN_SCALE,
    CHEST_LUCK_RANGE,
    GUARANTEED_SHRINE_KINDS,
    SHRINE_KINDS,
)
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
from PIL import Image, ImageChops
from warehouse_surface import UPRIGHT_PITCH

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / ".tools/kf1"
T3D_NAME = "KF-MountainPass.t3d"
MESH_NAME = "mesh.json"
LEVEL_NAME = "kf1-mountain-pass.mblevel.json"
PACK_ID = "kf1"
PACK_ASSET = "MountainPass"
KEYED_DIRECTORY = "keyed"
PACK_VERSION = "1.0.0"
UE2_MATERIAL_CLASS_FOLDERS = frozenset(
    ("texture", "shader", "combiner", "finalblend", "texenvmap", "texoscillator", "texpanner", "texrotator", "texscaler")
)
T3D_SHA256 = "87acc038e2e67c6176ea2396b7ffa20ce4bc91f6f27bd99a6546013380c5b02c"
TERRAIN_ACTOR = "TerrainInfo1"
ORIGIN = (0, 0, 0)
SCALE = 3.85 / 100  # Match Megabonk's standing capsule to the KFHumanPawn cylinder.
SAMPLE_UNITS = 64
DECO_ANCHOR_CLEARANCE = 150 * SCALE  # Megabonk units kept free around each shrine, chest, power-up and spawn
DECO_SLOT_SKINS = {
    "WyreStatics.Forest.WyreMiddleFoliage": {
        0: "WyreTex.Static.WyreMiddleFoliage_shdr",
        1: "WyreTex.Statics.FoliageB_shdr",
    },
}
FIR_SHADER_FALLBACKS = {
    "wyretex.static.wyremiddlefoliage_shdr": "WyreTex.Static.WyreFoliageTex",
    "wyretex.statics.foliageb_shdr": "WyreTex.Statics.FoliageBTex",
}
VEHICLE_SCALE = 1.2  # KF1's vehicles read too small against Megabonk's player.
VEHICLE_MESHES = frozenset(
    {
        "KillingFloorStatics.London_police_car",
        "KillingFloorStatics.LanciaStatic1",
        "KillingFloorStatics.LondonCabASE",
        "KillingFloorStatics.ArmyTruck",
        "KillingFloorStatics.TWBus",
        "KillingFloorStatics.Ambulance",
        "KF-MountainPass.GUP-Lorry1",
        "KF-MountainPass.GUP-CamperTrailer",
    }
)
LORRY_PART_MESHES = frozenset(
    {"KF-MountainPass.GUP-LorryDoorLeft", "KF-MountainPass.GUP-LorryDoorRight", "KF-MountainPass.GUP-LorryCargoDoor"}
)
FLAT_HEIGHT = 32768
PERIMETER_CELL = geometry.CELL_SIZE  # the fence is built on the collision grid, so a box seals every stretch of its edge
KILL_FLOOR_Y = -200.0
PIT_RECOVERY_DAMAGE = 15  # Health a pit recovery costs, matching scripts/conker_colors.py.
SPAWN_CLEARANCE = 2.0
CHEST_CLEARANCE = 0.5
REACH = 100
BURY_TOLERANCE = 1.0  # Megabonk units a spot may sit under the generated terrain before it counts as underground
SHRINE_TOTAL = 14  # Shrines per run, the base game's SpawnInteractables count; a starting value to tune
CHEST_COUNT = 46  # Chests per level, the base game's SpawnInteractables count; a starting value to tune
CHEST_SPACING = 8.0  # Megabonk units a chest keeps from every other chest, shrine, power-up, spawn and boss spawner
BORDER_MARGIN = 10.0  # Megabonk units past the last drawn terrain quad before ground counts as the dark border
WALL_CLEARANCE = 1.0  # Megabonk units an undrawn terrain quad may stand above the drawn ground before it is an invisible wall
VENDOR_COORDINATES = ((137, 3, -168), (-157, 18, -9), (-133, 13, 191))  # Trader buildings, in Megabonk units


def srgb_to_linear(value):
    return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4


MESH_UNITS = 100
ACTOR_CLASSES = frozenset(
    {
        "StaticMeshActor",
        "PlayerStart",
        "ZombieVolume",
        "ShopVolume",
        "KFRandomItemSpawn",
        "KFAmmoPickup",
        "BlockingVolume",
        "SkyZoneInfo",
    }
)
LEVEL_FIELDS = frozenset(
    {
        "schemaVersion",
        "baseline",
        "map",
        "stageIndex",
        "tier",
        "title",
        "description",
        "mapDescription",
        "grid",
        "spawn",
        "bossSpawner",
        "killFloorY",
        "pitRecoveryDamage",
        "pitRecoveryInland",
        "noGrass",
        "extraShrines",
        "randomizePlacementsEachRun",
        "extraShrinesMax",
        "extraShrineKinds",
        "guaranteedShrineKinds",
        "chestLuckRange",
        "shrineSpots",
        "powerupSpots",
        "packs",
        "edits",
    }
)
ACTOR_START = re.compile(r"^Begin Actor Class=(\w+) Name=(\S+)")
ACTOR_PROPERTY = re.compile(r"^    (Location|Rotation|DrawScale3D|DrawScale|StaticMesh|Region|AmbientGlow|Skins\(\d+\))=(.*)$")
ACTOR_MESH = re.compile(r"StaticMesh'([^']+)'")
ACTOR_ZONE = re.compile(r"Zone=(\w+)'")
SKY_ZONE = "SkyZoneInfo"
SKY_FOG_RING_MESH = "HemispheresSM.FogRing.Hedgehog_fogring2"  # Placed twice in the sky zone, once pitched over, and it is the whole valley veil.


def verify_export(t3d):
    actual = hashlib.sha256(t3d.read_bytes()).hexdigest()
    if actual != T3D_SHA256:
        raise ValueError(f"{t3d}: expected the KF-MountainPass level export with SHA-256 {T3D_SHA256}, got {actual}")


def _vector(text, keys, default):
    found = {key: float(value) for key, value in re.findall(r"(\w+)=(-?[\d.]+)", text)}
    return tuple(found.get(key, fallback) for key, fallback in zip(keys, default, strict=True))


def parse_actors(text, classes=ACTOR_CLASSES):
    """The top-level properties of each wanted T3D actor; brush polygons are indented deeper and never match."""
    actors, current = [], None
    for line in text.splitlines():
        if (start := ACTOR_START.match(line)) is not None:
            current = {
                "class": start[1],
                "name": start[2],
                "location": (0, 0, 0),
                "rotation": (0, 0, 0),
                "scale": (1, 1, 1),
                "mesh": None,
                "skins": {},
                "zone": None,
            }
            scalar = 1.0
        elif line.startswith("End Actor"):
            if current is not None and current["class"] in classes:
                current["scale"] = tuple(scalar * component for component in current["scale"])
                actors.append(current)
            current = None
        elif current is not None and (match := ACTOR_PROPERTY.match(line)) is not None:
            key, value = match.groups()
            if key == "Location":
                current["location"] = _vector(value, "XYZ", (0, 0, 0))
            elif key == "Rotation":
                current["rotation"] = tuple(int(n) for n in _vector(value, ("Pitch", "Yaw", "Roll"), (0, 0, 0)))
            elif key == "DrawScale3D":
                current["scale"] = _vector(value, "XYZ", (1, 1, 1))
            elif key == "DrawScale":
                scalar = float(value)
            elif key == "AmbientGlow":
                current["ambientGlow"] = int(value)
            elif key == "Region":
                zone = ACTOR_ZONE.search(value)
                current["zone"] = zone[1] if zone else None
            elif key.startswith("Skins"):
                if skin := re.fullmatch(r"\w+'([^']+)'", value):
                    current["skins"][int(key[6:-1])] = skin[1]
            elif (mesh := ACTOR_MESH.search(value)) is not None:
                current["mesh"] = mesh[1]
    return actors


def world_point(point, origin, scale):
    """Unreal X (forward), Y (right), Z (up) onto Megabonk Z, X, Y: a cyclic permutation, so handedness is kept."""
    x, y, z = (a - b for a, b in zip(point, origin, strict=True))
    return [scale * y, scale * z, scale * x]


def unreal_point(point, origin, scale):
    """The Unreal point a Megabonk position came from: the inverse of world_point."""
    x, y, z = point
    return [z / scale + origin[0], x / scale + origin[1], y / scale + origin[2]]


def rotation_matrix(pitch, yaw, roll):
    """Unreal's rotator in 65536ths of a turn, as rows: roll about X, then pitch about Y, then yaw about Z."""
    (sp, cp), (sy, cy), (sr, cr) = ((math.sin(a), math.cos(a)) for a in (n * math.tau / 65536 for n in (pitch, yaw, roll)))
    return (
        (cy * cp, cy * sp * sr - sy * cr, -cy * sp * cr - sy * sr),
        (sy * cp, sy * sp * sr + cy * cr, -sy * sp * cr + cy * sr),
        (sp, -cp * sr, cp * cr),
    )


def mesh_point(vertex, rotation, scale, location):
    """A umodel glTF vertex (Y up, meters, Y and Z swapped) back in Unreal units, then scaled, rotated and moved."""
    x, y, z = vertex
    local = (x * MESH_UNITS * scale[0], z * MESH_UNITS * scale[1], y * MESH_UNITS * scale[2])
    matrix = rotation if isinstance(rotation[0], tuple) else rotation_matrix(*rotation)
    return tuple(sum(row[i] * local[i] for i in range(3)) + offset for row, offset in zip(matrix, location, strict=True))


def read_heightmap(data):
    """The raw words of a 16-bit uncompressed BMP, top row first."""
    offset, width, height, planes, bits, compression = struct.unpack_from("<I4xii", data, 10)[:3] + struct.unpack_from(
        "<HHI", data, 26
    )
    if bits != 16 or compression != 0:
        raise ValueError(f"Expected an uncompressed 16-bit heightmap, got {bits} bits per pixel, compression {compression}")
    rows = [list(struct.unpack_from(f"<{width}H", data, offset + 2 * width * row)) for row in range(height)]
    return rows[::-1]


def terrain_height(value):
    return (value - FLAT_HEIGHT) / 256 * SAMPLE_UNITS


def terrain_points(heights):
    """Unreal-space samples, 64 units apart, with the grid centered on the origin."""
    half = len(heights) // 2
    return [
        [
            ((column - half) * SAMPLE_UNITS, (row - half) * SAMPLE_UNITS, terrain_height(value))
            for column, value in enumerate(line)
        ]
        for row, line in enumerate(heights)
    ]


def terrain_mesh(heights, origin, scale):
    """Shared world vertices and up-facing indices for the heightmap."""
    grid = terrain_points(heights)
    size = len(heights)
    positions = [n for line in grid for point in line for n in world_point(point, origin, scale)]
    indices = []
    for row in range(size - 1):
        for column in range(size - 1):
            a, b, c, d = row * size + column, row * size + column + 1, (row + 1) * size + column, (row + 1) * size + column + 1
            indices.extend((a, b, c, c, b, d))
    return positions, indices


def terrain_triangles(heights, origin, scale):
    positions, indices = terrain_mesh(heights, origin, scale)
    return collision_triangles({"positions": positions, "indices": indices})


def quad_visibility(words, quads):
    """Decode the heightmap-strided bitmap into a packed grid of drawable quads."""
    if not words:
        return None
    stride = quads + 1
    visible = bytearray(quads * quads)
    for index, word in words.items():
        for bit in range(32):
            if not (word >> bit) & 1:
                continue
            row, column = divmod(index * 32 + bit, stride)
            if row < quads and column < quads:
                visible[row * quads + column] = 1
    return visible


def beyond_dark_border(heights, visible, spot, margin=BORDER_MARGIN):
    """Whether a Megabonk position is more than margin units from every drawn terrain quad."""
    if visible is None:
        return False
    quads, half, step = len(heights) - 1, len(heights) // 2, SAMPLE_UNITS * SCALE
    column, row = spot[2] / step + half, spot[0] / step + half
    reach = math.ceil(margin / step) + 1
    for r in range(max(0, int(row) - reach), min(quads, int(row) + reach + 1)):
        for c in range(max(0, int(column) - reach), min(quads, int(column) + reach + 1)):
            if visible[r * quads + c]:
                gap = math.hypot(max(c - column, 0, column - c - 1), max(r - row, 0, row - r - 1))
                if gap * step <= margin:
                    return False
    return True


def walkable_terrain_indices(heights, indices, visible, margin=BORDER_MARGIN):
    """terrain_mesh's triangles minus the quads more than margin units from every drawn quad, so ground beyond the border is a chasm."""
    if visible is None:
        return indices
    quads, step = len(heights) - 1, SAMPLE_UNITS * SCALE
    reach = math.ceil(margin / step) + 1
    offsets = [
        (dr, dc)
        for dr in range(-reach, reach + 1)
        for dc in range(-reach, reach + 1)
        if math.hypot(max(abs(dc) - 1, 0), max(abs(dr) - 1, 0)) * step <= margin
    ]
    near = bytearray(quads * quads)
    for drawn in (quad for quad in range(quads * quads) if visible[quad]):
        row, column = divmod(drawn, quads)
        for dr, dc in offsets:
            if 0 <= row + dr < quads and 0 <= column + dc < quads:
                near[(row + dr) * quads + column + dc] = 1
    kept = []
    for quad in range(quads * quads):
        if near[quad]:
            kept.extend(indices[quad * 6 : quad * 6 + 6])
    return kept


def reachable_terrain_indices(heights, positions, indices, visible, reach):
    """Terrain indices minus the undrawn quads whose standing spot the player cannot walk to; drawn and steep quads stay."""
    if visible is None:
        return indices
    size, quads = len(heights), len(heights) - 1
    kept = []
    for start in range(0, len(indices), 6):
        quad = indices[start : start + 6]
        row, column = divmod(quad[0], size)
        if not visible[row * quads + column]:
            corners = [positions[3 * i : 3 * i + 3] for i in (quad[0], quad[1], quad[2], quad[5])]
            center = [sum(corner[axis] for corner in corners) / 4 for axis in range(3)]
            if reach.status(center, floor=center[1]) == "unreachable":
                continue
        kept.extend(quad)
    return kept


def quad_is_visible(visible, row, column, quads):
    """Whether a quad is drawn: the author's bitmap when the export carries one, every quad otherwise."""
    return visible is None or bool(visible[row * quads + column])


def terrain_visible_indices(size, indices, visible):
    """terrain_mesh's triangles with the hidden quads' six indices dropped, so the base keeps that mesh's winding and order."""
    quads = size - 1
    kept = []
    for quad in range(quads * quads):
        if not quad_is_visible(visible, quad // quads, quad % quads, quads):
            continue
        kept.extend(indices[quad * 6 : quad * 6 + 6])
    return kept


def rotation_to_up(up, yaw):
    """Rows of the rotation that spins a mesh by yaw about its own up axis, then tips that axis onto up."""
    ux, uy, uz = up
    cy, sy = math.cos(yaw), math.sin(yaw)
    tip = 1 / (1 + uz)
    align = (
        (1 - ux * ux * tip, -ux * uy * tip, ux),
        (-ux * uy * tip, 1 - uy * uy * tip, uy),
        (-ux, -uy, uz),
    )
    spin = ((cy, -sy, 0), (sy, cy, 0), (0, 0, 1))
    return tuple(tuple(sum(align[r][k] * spin[k][c] for k in range(3)) for c in range(3)) for r in range(3))


def terrain_surface(heights, x, y):
    """Height and unit normal of the terrain triangle under an Unreal x and y, on the split terrain_mesh uses."""
    half = len(heights) // 2
    fx, fy = x / SAMPLE_UNITS + half, y / SAMPLE_UNITS + half
    column, row = min(int(fx), len(heights) - 2), min(int(fy), len(heights) - 2)
    u, v = fx - column, fy - row
    a, b, c, d = (terrain_height(heights[row + dr][column + dc]) for dr in (0, 1) for dc in (0, 1))
    if u + v <= 1:
        return a + u * (b - a) + v * (c - a), _unit((a - b, a - c, SAMPLE_UNITS))
    return d + (1 - u) * (c - d) + (1 - v) * (b - d), _unit((c - d, b - d, SAMPLE_UNITS))


def _unit(vector):
    length = math.hypot(*vector)
    return tuple(n / length for n in vector)


def deco_instances(heights, deco, mask, offset, seed=0, visible=None):
    """One layer's scattered instances in Unreal units: a quad holds up to MaxPerQuad, each chosen with the weight times the drawn density."""
    rng = random.Random(f"{seed}:{deco['slot']}")
    low, high = deco["density"]
    instances = []
    for row in range(len(heights) - 1):
        for column in range(len(heights[row]) - 1):
            if not quad_is_visible(visible, row, column, len(heights) - 1):
                continue
            weight = min(max(mask[row][column], 0.0), 1.0)
            if weight <= 0:
                continue
            density = rng.uniform(low, high)
            expected = weight * density
            for _ in range(min(deco["max_per_quad"], int(expected) + (rng.random() < expected % 1))):
                x = (column - len(heights) // 2 + rng.random()) * SAMPLE_UNITS
                y = (row - len(heights) // 2 + rng.random()) * SAMPLE_UNITS
                height, normal = terrain_surface(heights, x, y)
                up = normal if deco["align_to_terrain"] else (0, 0, 1)
                instances.append(
                    {
                        "location": (x + up[0] * offset, y + up[1] * offset, height + up[2] * offset),
                        "up": up,
                        "yaw": rng.uniform(0, math.tau) if deco["random_yaw"] else 0.0,
                        "scale": tuple(rng.uniform(*deco["scale"][axis]) for axis in "xyz"),
                        "density": density,
                    }
                )
    return instances


def clear_of_anchors(instances, anchors, radius):
    """The instances at least radius, in Megabonk units, from every anchor position."""
    return [
        instance
        for instance in instances
        if all(math.dist(world_point(instance["location"], ORIGIN, SCALE), anchor) >= radius for anchor in anchors)
    ]


def terrain_layer_weights(heights, layers, masks):
    """Row-major coverage per layer. The ground paints its own coverage and fills whatever the later slots leave; the later slots divide one unit between themselves."""
    slots = sorted(layers)
    ground = slots[0]
    weights = {slot: [[0.0] * len(line) for line in heights] for slot in slots}
    remaining = [[1.0] * len(line) for line in heights]
    for slot in reversed(slots):
        if slot == ground:
            continue
        for row, line in enumerate(heights):
            for column in range(len(line)):
                share = min(max(masks[slot][row][column], 0.0), 1.0) * remaining[row][column]
                weights[slot][row][column] = share
                remaining[row][column] -= share
    for row, line in enumerate(heights):
        for column in range(len(line)):
            own = min(max(masks[ground][row][column], 0.0), 1.0)
            weights[ground][row][column] = max(own, remaining[row][column])
    return {slot: [value for line in weights[slot] for value in line] for slot in slots}


def terrain_layer_uv(heights, layer):
    """Row-major UVs from the layer's TerrainMatrix, which tiles every 64 * UScale and VScale units."""
    half = len(heights) // 2
    return [
        n
        for row, line in enumerate(heights)
        for column in range(len(line))
        for n in (
            (column - half) * SAMPLE_UNITS * layer["matrix"]["u"],
            (row - half) * SAMPLE_UNITS * layer["matrix"]["v"],
        )
    ]


def mask_weight_channel(path):
    """The exported channel that holds a mask's layer weight, alpha where nothing varies."""
    return {"alpha": "A", "red": "R", "green": "G", "blue": "B"}.get(mask_summary(path)["channel"], "A")


def terrain_masks(meshes, heights, layers):
    """Each layer's mask sampled onto the heightmap grid: row r is world y, column c is world x."""
    masks = {}
    for slot, layer in sorted(layers.items()):
        path = exported_file(meshes, layer["mask"])
        if path is None:
            raise ValueError(f"{layer['mask']} is not exported under {meshes}")
        with Image.open(path) as image:
            weight = image.convert("RGBA").getchannel(mask_weight_channel(path))
        height, width = weight.height, weight.width
        masks[slot] = [
            [weight.getpixel((column * width // len(line), row * height // len(heights))) / 255 for column in range(len(line))]
            for row, line in enumerate(heights)
        ]
    return masks


def paintable_layers(layers):
    """The slots that paint a surface, lowest first. A layer whose diffuse is another layer's mask is decoration."""
    masks = {layer["mask"].casefold() for layer in layers.values()}
    return [slot for slot, layer in sorted(layers.items()) if layer["diffuse"].casefold() not in masks]


def terrain_layer_material(index, meshes, layer, additive):
    """A terrain layer's material: its exported diffuse, tiled by the layer's own UVs, added over the layer below."""
    material = static_material(index, meshes, layer["diffuse"], {})
    if "texture" not in material:
        raise ValueError(f"{layer['diffuse']} is not exported under {meshes}")
    material = {key: material[key] for key in ("name", "texture", "wrapS", "wrapT")}
    material["doubleSided"] = True
    material["alphaMode"] = "ADD" if additive else "OPAQUE"
    material["tiled"] = True
    material["weightedFog"] = True
    return material


def weight_color(value):
    """The vertex color that scales a layer's texture by its weight. Alpha stays opaque for the tint shader."""
    weight = round(255 * value)
    return (weight, weight, weight, 255)


def terrain_layer_colors(shares):
    """Vertex colors for a whole grid, one weight per sample."""
    colors = []
    for value in shares:
        colors.extend(weight_color(value))
    return colors


def terrain_layer_primitive(heights, shares, positions, uv, material, visible=None):
    """The cells a layer paints, over only the grid vertices those cells need, weighted in the vertex color."""
    size = len(heights[0])
    kept, vertices, colors, uvs, indices = {}, [], [], [], []
    for row in range(len(heights) - 1):
        for column in range(size - 1):
            if not quad_is_visible(visible, row, column, size - 1):
                continue
            corners = (
                row * size + column,
                row * size + column + 1,
                (row + 1) * size + column,
                (row + 1) * size + column + 1,
            )
            if not any(shares[corner] for corner in corners):
                continue
            for corner in corners:
                if corner not in kept:
                    kept[corner] = len(kept)
                    vertices.extend(positions[3 * corner : 3 * corner + 3])
                    uvs.extend(uv[2 * corner : 2 * corner + 2])
                    colors.extend(weight_color(shares[corner]))
            a, b, c, d = (kept[corner] for corner in corners)
            indices.extend((a, b, c, c, b, d))
    return {"positions": vertices, "indices": indices, "uv": uvs, "rgba": colors, "material": material}


def terrain_layer_primitives(meshes, heights, layers, materials, visible=None):
    """One primitive per paintable layer, lowest slot first. The base is opaque, each later layer adds over it."""
    slots = paintable_layers(layers)
    if not slots:
        raise ValueError("the terrain has no paintable layers")
    paintable = {slot: layers[slot] for slot in slots}
    weights = terrain_layer_weights(heights, paintable, terrain_masks(meshes, heights, paintable))
    index = material_index(meshes)
    positions, indices = terrain_mesh(heights, ORIGIN, SCALE)
    positions = [round(n, 4) for n in positions]
    if visible is not None:
        indices = terrain_visible_indices(len(heights), indices, visible)
    primitives = []
    for order, slot in enumerate(slots):
        materials.append(terrain_layer_material(index, meshes, layers[slot], bool(order)))
        uv = terrain_layer_uv(heights, layers[slot])
        if order:
            primitives.append(terrain_layer_primitive(heights, weights[slot], positions, uv, len(materials) - 1, visible))
            continue
        primitives.append(
            {
                "positions": positions,
                "indices": indices,
                "uv": uv,
                "rgba": terrain_layer_colors(weights[slot]),
                "material": len(materials) - 1,
            }
        )
    return primitives


def collision_triangles(collision):
    positions, indices = collision["positions"], collision["indices"]
    vertex = [positions[i : i + 3] for i in range(0, len(positions), 3)]
    return [(tuple(vertex[i] for i in indices[start : start + 3]), None) for start in range(0, len(indices), 3)]


def drawn_triangles(rendered):
    """Every triangle the level draws, with its actor as the surface; the sky zone's backdrop is not ground to stand under."""
    triangles = []
    for entry in rendered:
        if entry.get("sky"):
            continue
        for primitive in entry["primitives"]:
            points = primitive["positions"]
            vertices = [(points[i], points[i + 1], points[i + 2]) for i in range(0, len(points), 3)]
            faces = primitive.get("indices") or range(len(vertices))
            surface = entry["name"]
            triangles.extend(
                ((vertices[faces[k]], vertices[faces[k + 1]], vertices[faces[k + 2]]), surface) for k in range(0, len(faces), 3)
            )
    return triangles


def plan_shelves(drawn, widest=16):
    """The drawn faces keyed by every cell their plan extent covers; faces wider than widest cells are checked always."""
    shelves, wide = {}, []
    for triangle in drawn:
        points, _surface = triangle
        low = (min(point[0] for point in points), min(point[2] for point in points))
        high = (max(point[0] for point in points), max(point[2] for point in points))
        span = [int((high[axis] - low[axis]) / geometry.CELL_SIZE) + 1 for axis in range(2)]
        if max(span) > widest:
            wide.append(triangle)
            continue
        for i in range(int(math.floor(low[0] / geometry.CELL_SIZE)), int(math.floor(high[0] / geometry.CELL_SIZE)) + 1):
            for j in range(int(math.floor(low[1] / geometry.CELL_SIZE)), int(math.floor(high[1] / geometry.CELL_SIZE)) + 1):
                shelves.setdefault((i, j), []).append(triangle)
    return shelves, wide


def stands_over_ground(quad, positions, shelves, wide, clearance):
    """Whether either face of a terrain quad tops out more than clearance above the drawn ground beneath it."""
    corners = [tuple(positions[3 * index + axis] for axis in range(3)) for index in (quad[0], quad[1], quad[2], quad[5])]
    for points in (tuple(corners[0:3]), (corners[2], corners[1], corners[3])):
        top = max(point[1] for point in points)
        centre = (sum(point[0] for point in points) / 3, sum(point[2] for point in points) / 3)
        key = (math.floor(centre[0] / geometry.CELL_SIZE), math.floor(centre[1] / geometry.CELL_SIZE))
        floor = geometry.floor_height(shelves.get(key, []) + wide, (centre[0], top, centre[1]))
        if floor is not None and top - floor > clearance:
            return True
    return False


def drop_hidden_walls(heights, positions, indices, visible, drawn, clearance=WALL_CLEARANCE):
    """The terrain collision indices minus every undrawn quad that stands clear of the ground the level draws."""
    if visible is None or not drawn:
        return indices
    size, quads = len(heights), len(heights) - 1
    shelves, wide = plan_shelves(drawn)
    kept = []
    for start in range(0, len(indices), 6):
        quad = indices[start : start + 6]
        row, column = divmod(quad[0], size)
        if visible[row * quads + column] or not stands_over_ground(quad, positions, shelves, wide, clearance):
            kept.extend(quad)
    return kept


def floor_placement(terrain, point, origin, scale, clearance=0, reach=REACH):
    """A Megabonk position on the terrain below or near an Unreal point."""
    x, y, z = world_point(point, origin, scale)
    floor = geometry.floor_height(terrain, (x, y + scale * reach, z))
    if floor is None or abs(floor - y) > scale * reach:
        raise ValueError(f"No floor within {reach} units of {point}: {floor}")
    return [round(n, 4) for n in (x, floor + clearance, z)]


def walls(collision):
    """The boxes that fence the player in: the shared perimeter of every collision cell with a floor.

    The ring stands at the outer edge of that collision, the steep collar the player slides down included.
    """
    return geometry.perimeter(
        [points for points, _surface in collision],
        cell=PERIMETER_CELL,
        kill_floor=KILL_FLOOR_Y,
        bottom=KILL_FLOOR_Y,
    )


def bundle_placement_edit():
    """The edit that places the pack's one bundle asset, the whole map, at the origin."""
    placement = {
        "catalogId": f"bundle:{PACK_ID}/{PACK_ASSET}",
        "position": {"x": 0, "y": 0, "z": 0},
        "rotation": {"x": 0, "y": 0, "z": 0},
        "scale": {"x": 1, "y": 1, "z": 1},
    }
    return {"opType": "object.place", "target": "", "payload": json.dumps(placement, separators=(",", ":"))}


def make_level(terrain, actors, skipped=None, heights=None, visible=None, *, drawn=None):
    """Build level JSON from anchors the player can walk to and stand on, reporting every anchor it drops."""
    skipped = [] if skipped is None else skipped

    def named(cls):
        return [actor for actor in actors if actor["class"] == cls]

    def place(actor, clearance=0):
        return floor_placement(terrain, actor["location"], ORIGIN, SCALE, clearance)

    def buried(spot):
        """Whether the generated terrain covers a spot, so the player standing there would be underground."""
        if heights is None:
            return False
        x, y, z = spot
        surface, _normal = terrain_surface(heights, z / SCALE, x / SCALE)
        return surface * SCALE > y + BURY_TOLERANCE

    starts, volumes = named("PlayerStart"), named("ZombieVolume")
    for cls, found in (("PlayerStart", starts), ("ZombieVolume", volumes)):
        if not found:
            raise ValueError(f"The level export has no {cls} actor")
    start = starts[0]
    spawn = place(start, SPAWN_CLEARANCE)
    if buried(spawn):
        skipped.append(f"PlayerStart {start['name']}: buried under the terrain")
    reaches = [geometry.walkable_reach([points for points, _surface in terrain], spawn, kill_floor=KILL_FLOOR_Y)]
    if drawn is not None:
        reaches.append(geometry.walkable_reach([points for points, _surface in drawn], spawn, kill_floor=KILL_FLOOR_Y))

    def reachable(spot, clearance=0):
        return all(reach.status(spot, floor=spot[1] - clearance) == "reachable" for reach in reaches)

    def too_steep(spot, clearance=0):
        """Whether the face a spot rests on is steeper than the player stays on, so they slide off it."""
        slope = geometry.floor_slope(terrain, (spot[0], spot[1] - clearance + 0.5, spot[2]))
        return slope is not None and slope > geometry.STAND_SLOPE_DEGREES

    def rejection(spot, clearance=0):
        """Why a spot cannot hold an anchor, or None when it can."""
        if buried(spot):
            return "buried under the terrain"
        if beyond_dark_border(heights, visible, spot):
            return "beyond the dark border"
        if not reachable(spot, clearance):
            return "unreachable from the player spawn"
        if too_steep(spot, clearance):
            return "the face it rests on is too steep to stand on"
        return None

    def place_each(cls, clearance=0):
        spots = []
        for actor in named(cls):
            try:
                spot = place(actor, clearance)
            except ValueError as error:
                skipped.append(f"{cls} {actor['name']}: {error}")
                continue
            reason = rejection(spot, clearance)
            if reason:
                skipped.append(f"{cls} {actor['name']}: {reason}")
                continue
            spots.append(spot)
        return spots

    def place_vendors():
        spots = []
        for coordinate in VENDOR_COORDINATES:
            try:
                spot = floor_placement(terrain, unreal_point(coordinate, ORIGIN, SCALE), ORIGIN, SCALE)
            except ValueError as error:
                skipped.append(f"Vendor {coordinate}: {error}")
                continue
            reason = rejection(spot)
            if reason:
                skipped.append(f"Vendor {coordinate}: {reason}")
                continue
            spots.append(spot)
        return spots

    grounded, sealed = [], []
    for volume in volumes:
        try:
            spot = place(volume)
        except ValueError as error:
            skipped.append(f"ZombieVolume {volume['name']}: {error}")
            continue
        pair = (math.dist(volume["location"][:2], start["location"][:2]), spot)
        if buried(spot):
            skipped.append(f"ZombieVolume {volume['name']}: buried under the terrain")
            sealed.append(pair)
        elif reachable(spot):
            grounded.append(pair)
        else:
            sealed.append(pair)
            skipped.append(f"ZombieVolume {volume['name']}: unreachable from the player spawn")
    if not grounded:
        if not sealed:
            raise ValueError("No ZombieVolume has a terrain floor for the boss spawner")
        skipped.append("ZombieVolume: no boss volume is reachable, keeping the farthest with a floor")
        grounded = sealed
    boss = max(grounded)[1]
    guaranteed_kinds = ["shadyGuy", *GUARANTEED_SHRINE_KINDS]
    shrine_spots = [*place_each("ShopVolume"), *place_vendors()]
    powerup_spots = place_each("KFAmmoPickup")
    nodes = named("PathNode")
    occupied = [spawn, boss, *shrine_spots]
    while nodes and len(shrine_spots) <= SHRINE_TOTAL:

        def spacing(node):
            x, _, z = world_point(node["location"], ORIGIN, SCALE)
            return min(math.hypot(x - px, z - pz) for px, _, pz in occupied)

        node = max(nodes, key=spacing)
        nodes.remove(node)
        try:
            spot = place(node)
        except ValueError:
            continue
        if rejection(spot) or spot in occupied:
            continue
        shrine_spots.append(spot)
        occupied.append(spot)

    def spaced(spot, taken):
        return all(math.hypot(spot[0] - x, spot[2] - z) >= CHEST_SPACING for x, _, z in taken)

    taken = [spawn, boss, *shrine_spots, *powerup_spots]
    chest_spots = []
    for actor in named("KFRandomItemSpawn"):
        try:
            spot = place(actor, CHEST_CLEARANCE)
        except ValueError as error:
            skipped.append(f"KFRandomItemSpawn {actor['name']}: {error}")
            continue
        reason = rejection(spot, CHEST_CLEARANCE) or (None if spaced(spot, taken) else "too close to another placement")
        if reason:
            skipped.append(f"KFRandomItemSpawn {actor['name']}: {reason}")
            continue
        chest_spots.append(spot)
        taken.append(spot)
    chest_nodes = named("PathNode")
    while chest_nodes and len(chest_spots) < CHEST_COUNT:

        def chest_spacing(node):
            x, _, z = world_point(node["location"], ORIGIN, SCALE)
            return min(math.hypot(x - px, z - pz) for px, _, pz in taken)

        node = max(chest_nodes, key=chest_spacing)
        chest_nodes.remove(node)
        try:
            spot = place(node, CHEST_CLEARANCE)
        except ValueError:
            continue
        if rejection(spot, CHEST_CLEARANCE) or not spaced(spot, taken):
            continue
        chest_spots.append(spot)
        taken.append(spot)
    chest_spots = chest_spots[:CHEST_COUNT]
    return {
        "schemaVersion": 4,
        "baseline": "none",
        "map": 1,
        "stageIndex": 0,
        "tier": 0,
        "title": "Killing Floor: Mountain Pass",
        "description": "Survive in the Mountain Pass valley from Killing Floor.",
        "mapDescription": "Hold the valley between the trader pods.",
        "grid": {"width": 15, "depth": 15, "cells": [{"x": 7, "z": 7, "height": -3}]},
        "spawn": {"position": spawn, "rotation": [0, (start["rotation"][1] * 360 / 65536) % 360, 0]},
        "bossSpawner": {
            "position": boss,
            "rotation": [0, 0, 0],
            "hiddenChildren": geometry.BOSS_PORTAL_HIDDEN_CHILDREN,
        },
        "killFloorY": KILL_FLOOR_Y,
        "pitRecoveryDamage": PIT_RECOVERY_DAMAGE,
        "pitRecoveryInland": True,
        "noGrass": True,
        "extraShrines": SHRINE_TOTAL - len(guaranteed_kinds),
        "extraShrinesMax": SHRINE_TOTAL - len(guaranteed_kinds),
        "extraShrineKinds": SHRINE_KINDS,
        "guaranteedShrineKinds": guaranteed_kinds,
        "chestLuckRange": list(CHEST_LUCK_RANGE),
        "shrineSpots": shrine_spots,
        "powerupSpots": powerup_spots,
        "randomizePlacementsEachRun": True,
        "packs": {PACK_ID: PACK_VERSION},
        "edits": [
            bundle_placement_edit(),
            *(geometry.object_edit("interactable/chest", spot, UPRIGHT_PITCH) for spot in chest_spots),
        ],
    }


def enlarge_vehicles(actors):
    """Copies of the actors with every car and truck scaled by VEHICLE_SCALE; lorry doors also move out from their lorry."""
    lorries = [actor["location"] for actor in actors if actor["mesh"] == "KF-MountainPass.GUP-Lorry1"]
    enlarged = []
    for actor in actors:
        if actor["mesh"] not in VEHICLE_MESHES | LORRY_PART_MESHES:
            enlarged.append(actor)
            continue
        location = actor["location"]
        if actor["mesh"] in LORRY_PART_MESHES and lorries:
            pivot = min(lorries, key=lambda lorry: math.dist(lorry, location))
            location = tuple(p + VEHICLE_SCALE * (c - p) for p, c in zip(pivot, location, strict=True))
        enlarged.append({**actor, "location": location, "scale": tuple(VEHICLE_SCALE * n for n in actor["scale"])})
    return enlarged


def mesh_path(meshes, reference):
    package, *groups, name = reference.split(".")
    grouped = meshes.joinpath(package, *groups, f"{name}.gltf")
    return grouped if grouped.is_file() else meshes / package / "StaticMesh" / f"{name}.gltf"


def render_primitive(gltf, data, primitive, rotation, scale3, location, origin, scale, material):
    def attr(name):
        index = primitive["attributes"].get(name)
        return [] if index is None else geometry.read_accessor(gltf, data, index)

    positions = [
        round(n, 4)
        for vertex in attr("POSITION")
        for n in world_point(mesh_point(vertex, rotation, scale3, location), origin, scale)
    ]
    return {
        "positions": positions,
        "indices": geometry.reverse_winding(i for (i,) in geometry.read_accessor(gltf, data, primitive["indices"])),
        "uv": [n for u, v in attr("TEXCOORD_0") for n in (u, 1 - v)],
        "rgba": [n for color in attr("COLOR_0") for n in color],
        "material": material,
    }


def primitive_reference(mesh, slot, source, skins):
    """The material reference for a mesh's glTF slot and whether it is package-qualified, preferring the actor's skin."""
    extras = source.get("extras", {})
    legacy = f"{mesh.split('.')[0]}.{source.get('name', '')}"
    return skins.get(slot, extras.get("ue2Material", legacy)), slot in skins or "ue2Material" in extras


def load_mesh(meshes, reference, loaded):
    """A umodel glTF and its buffer, read once per path into the loaded cache."""
    path = mesh_path(meshes, reference)
    if path not in loaded:
        gltf = json.loads(path.read_bytes().decode("utf-8", errors="replace"))
        loaded[path] = gltf, (path.parent / gltf["buffers"][0]["uri"]).read_bytes()
    return path, *loaded[path]


def deco_primitives(meshes, instances, mesh_reference, materials, skins=None):
    """One merged primitive per material slot holding every instance of a decoration mesh."""
    path, gltf, data = load_mesh(meshes, mesh_reference, {})
    index = material_index(meshes)
    merged = []
    for _slot, primitive in enumerate(gltf["meshes"][0]["primitives"]):
        source = gltf.get("materials", [{}])[primitive.get("material", 0)]
        reference, qualified = primitive_reference(mesh_reference, primitive.get("material", 0), source, skins or {})
        materials.append(static_material(index, meshes, reference, source, qualified=qualified))
        pieces = [
            render_primitive(
                gltf,
                data,
                primitive,
                rotation_to_up(i["up"], i["yaw"]),
                i["scale"],
                i["location"],
                ORIGIN,
                SCALE,
                len(materials) - 1,
            )
            for i in instances
        ]
        offsets = [0]
        for piece in pieces:
            offsets.append(offsets[-1] + len(piece["positions"]) // 3)
        merged.append(
            {
                "positions": [n for piece in pieces for n in piece["positions"]],
                "indices": [n + base for piece, base in zip(pieces, offsets, strict=False) for n in piece["indices"]],
                "uv": [n for piece in pieces for n in piece["uv"]],
                "rgba": [n for piece in pieces for n in piece["rgba"]],
                "material": len(materials) - 1,
            }
        )
    return merged


def parse_qualified(reference):
    """Split a Package.Group.Object reference; a two-part name has no group."""
    parts = reference.split(".")
    if len(parts) == 3:
        return parts[0], parts[1], parts[2]
    if len(parts) == 2:
        return parts[0], "", parts[1]
    raise ValueError(f"{reference} is not a qualified Unreal object name")


def exported_file(meshes, reference, kind="Texture"):
    """umodel's export for a qualified object, preferring the group folder so same-named objects stay distinct."""
    package, group, name = parse_qualified(reference)
    extension = ".gltf" if kind == "StaticMesh" else ".tga"
    candidates = [meshes / package / group / f"{name}{extension}"] if group else []
    candidates.append(meshes / package / kind / f"{name}{extension}")
    return next((path for path in candidates if path.is_file()), None)


def exported_asset(meshes, reference, kind="Texture"):
    """An exported object with its path and, for a texture, its pixel dimensions."""
    path = exported_file(meshes, reference, kind)
    if path is None:
        raise ValueError(f"{reference} is not exported under {meshes}")
    asset = {"reference": reference, "file": str(path.relative_to(meshes))}
    if kind == "Texture":
        with Image.open(path) as image:
            asset["width"], asset["height"] = image.size
    return asset


def mask_summary(path):
    """Which exported channel carries the layer weight, with that channel's statistics."""
    with Image.open(path) as image:
        red, green, blue, alpha = image.convert("RGBA").split()
    channels = {"alpha": alpha, "red": red, "green": green, "blue": blue}
    stats = {}
    for name, channel in channels.items():
        histogram = channel.histogram()
        total = sum(histogram)
        stats[name] = {
            "distinct": sum(1 for count in histogram if count),
            "mean": round(sum(value * count for value, count in enumerate(histogram)) / (255 * total), 3),
            "covered": round(sum(histogram[129:]) / total, 3),
        }
    weight = next((name for name in channels if stats[name]["distinct"] > 1), None)
    return {"channel": weight or "constant", **(stats[weight or "alpha"])}


def search_reference(fields, pattern):
    """The qualified object a T3D property names, empty when the property is absent."""
    match = re.search(pattern, fields)
    return match[1] if match else ""


def parse_terrain_layers(text):
    """TerrainInfo1's terrain and decoration layers, keyed by the numeric slots the export uses."""
    actor = re.search(rf"^Begin Actor Class=TerrainInfo Name={TERRAIN_ACTOR}\n(.*?)^End Actor\n", text, re.M | re.S)
    if not actor:
        raise ValueError(f"{TERRAIN_ACTOR} is missing from {T3D_NAME}")
    body = actor[1]

    def bounds(fields, pattern):
        match = re.search(pattern, fields)
        return [float(match[1]), float(match[2])] if match else [1.0, 1.0]

    layers = {}
    for slot, fields in re.findall(r"^    Layers\((\d+)\)=(.*)$", body, re.M):
        matrix = re.search(r"TerrainMatrix=\(XPlane=\(X=([-\d.]+)\),YPlane=\(Y=([-\d.]+)\)", fields)
        layers[int(slot)] = {
            "slot": int(slot),
            "diffuse": search_reference(fields, r"Texture=Texture'([^']+)'"),
            "mask": search_reference(fields, r"AlphaMap=Texture'([^']+)'"),
            "uscale": float(re.search(r"UScale=([-\d.]+)", fields)[1]),
            "vscale": float(re.search(r"VScale=([-\d.]+)", fields)[1]),
            "matrix": {"u": float(matrix[1]), "v": float(matrix[2])} if matrix else {"u": 0.0, "v": 0.0},
        }
    deco_layers = {}
    for slot, fields in re.findall(r"^    DecoLayers\((\d+)\)=(.*)$", body, re.M):
        deco_layers[int(slot)] = {
            "slot": int(slot),
            "mesh": search_reference(fields, r"StaticMesh=StaticMesh'([^']+)'"),
            "density_map": search_reference(fields, r"DensityMap=Texture'([^']+)'"),
            "align_to_terrain": "AlignToTerrain=1" in fields,
            "random_yaw": "RandomYaw=1" in fields,
            "max_per_quad": int(search_reference(fields, r"MaxPerQuad=(\d+)") or 0),
            "density": bounds(fields, r"DensityMultiplier=\(Min=([-\d.]+),Max=([-\d.]+)\)"),
            "scale": {axis.lower(): bounds(fields, rf"{axis}=\(Min=([-\d.]+),Max=([-\d.]+)\)") for axis in "XYZ"},
        }
    heightmap = re.search(r"^    TerrainMap=Texture'([^']+)'$", body, re.M)
    offset = re.search(r"^    DecoLayerOffset=([-\d.]+)$", body, re.M)
    words = re.findall(r"^    QuadVisibilityBitmap\((\d+)\)=(-?\d+)$", body, re.M)
    return {
        "heightmap": heightmap[1] if heightmap else "",
        "deco_offset": float(offset[1]) if offset else 0.0,
        "quad_words": {int(index): int(word) & 0xFFFFFFFF for index, word in words},
        "layers": layers,
        "deco_layers": deco_layers,
    }


def terrain_inventory(meshes, text):
    """One row per occupied terrain slot with its exported sources, mask channel, dimensions and UV settings."""
    terrain = parse_terrain_layers(text)
    masks = {layer["mask"] for layer in terrain["layers"].values()} | {
        layer["density_map"] for layer in terrain["deco_layers"].values()
    }
    rows = []
    for slot, layer in sorted(terrain["layers"].items()):
        mask = exported_asset(meshes, layer["mask"]) if layer["mask"] else None
        if mask:
            mask.update(mask_summary(meshes / mask["file"]))
        rows.append(
            {
                "slot": slot,
                "role": "mask-as-diffuse" if layer["diffuse"] in masks else "ground",
                "diffuse": exported_asset(meshes, layer["diffuse"]),
                "mask": mask,
                "uscale": layer["uscale"],
                "vscale": layer["vscale"],
                "units_per_tile": [SAMPLE_UNITS * layer["uscale"], SAMPLE_UNITS * layer["vscale"]],
                "deco_layers": [
                    slot for slot, deco in sorted(terrain["deco_layers"].items()) if deco["density_map"] == layer["mask"]
                ],
            }
        )
    deco = [
        {
            "slot": slot,
            "mesh": exported_asset(meshes, layer["mesh"], "StaticMesh"),
            "density_map": exported_asset(meshes, layer["density_map"]),
            "align_to_terrain": layer["align_to_terrain"],
            "density": layer["density"],
            "scale": layer["scale"],
        }
        for slot, layer in sorted(terrain["deco_layers"].items())
    ]
    return {
        "heightmap": terrain["heightmap"],
        "deco_offset": terrain["deco_offset"],
        "layers": rows,
        "deco_layers": deco,
    }


def terrain_table(inventory):
    """The markdown terrain layer table for docs/kf1-mountain-pass.md, one row per occupied slot."""
    columns = (
        "slot",
        "role",
        "diffuse",
        "mask",
        "weight channel",
        "diffuse size",
        "mask size",
        "UScale",
        "VScale",
        "units per tile",
    )
    lines = ["| " + " | ".join(columns) + " |", "|" + " --- |" * len(columns)]
    for row in inventory["layers"]:
        mask = row["mask"] or {}
        u, v = row["units_per_tile"]
        lines.append(
            "| "
            + " | ".join(
                (
                    str(row["slot"]),
                    row["role"],
                    row["diffuse"]["reference"],
                    mask.get("reference", ""),
                    mask.get("channel", ""),
                    f'{row["diffuse"]["width"]}x{row["diffuse"]["height"]}',
                    f'{mask.get("width", 0)}x{mask.get("height", 0)}',
                    f'{row["uscale"]:g}',
                    f'{row["vscale"]:g}',
                    f"{u:g}" if u == v else f"{u:g}x{v:g}",
                )
            )
            + " |"
        )
    return lines


def parse_brushes(text):
    """Every CSG brush in level order, with the polygon data the boolean pass needs."""
    brushes = []
    for actor in re.finditer(r"^Begin Actor Class=Brush Name=(\S+)(.*?)^End Actor", text, re.M | re.S):
        name, body = actor.groups()
        operation = re.search(r"^    CsgOper=(CSG_Add|CSG_Subtract)$", body, re.M)
        if not operation:
            continue
        vectors = {key: _vector(value, "XYZ", ORIGIN) for key, value in re.findall(r"^    (Location|PrePivot)=(.*)$", body, re.M)}
        offset = tuple(a - b for a, b in zip(vectors.get("Location", ORIGIN), vectors.get("PrePivot", ORIGIN), strict=True))
        faces = []
        for header, lines in re.findall(r"Begin Polygon([^\n]*)\n(.*?)End Polygon", body, re.S):
            reference = re.search(r"\bTexture=(\S+)", header)
            face = {"texture": reference[1] if reference else "", "Vertex": []}
            for key, value in re.findall(r"^\s*(Origin|TextureU|TextureV|Vertex|Normal)\s+([^\n]+)", lines, re.M):
                vector = tuple(map(float, value.split(",")))
                if key == "Vertex":
                    face[key].append(vector)
                else:
                    face[key] = vector
            faces.append(face)
        if faces:
            brushes.append({"name": name, "op": operation[1], "offset": offset, "faces": faces})
    return brushes


def brush_material(meshes, reference, index=None):
    if reference:
        resolved = resolve_surface(index if index is not None else material_index(meshes), meshes, reference, True, set())
        if resolved and resolved.get("sourceProperties"):
            texture = meshes.parent / resolved["texture"]
            with Image.open(texture) as image:
                size = image.size
            resolved.pop("sourceProperties")
            return {"name": reference, "doubleSided": False, **resolved}, size
    package, *groups, name = reference.split(".") if reference else ("", "")
    folder = meshes / package
    shader = folder / "Shader" / f"{name}.mat"
    if shader.exists() and (diffuse := re.search(r"^Diffuse=(.+)$", shader.read_text(), re.M)):
        name = diffuse[1]
    texture = folder / "Texture" / f"{name}.tga"
    if groups and (grouped := folder / groups[-1] / f"{name}.tga").is_file():
        texture = grouped
    material = {"name": reference, "alphaMode": "OPAQUE", "doubleSided": False}
    if texture.is_file():
        with Image.open(texture) as image:
            size = image.size
        material.update(texture=str(texture.relative_to(meshes.parent)), wrapS=10497, wrapT=10497)
    else:
        size = (1, 1)
        material["baseColor"] = [*(srgb_to_linear(n) for n in (0.32, 0.31, 0.29)), 1]
        if reference.endswith(".LondonStreetTarmac"):
            material["baseColor"] = [*(srgb_to_linear(n) for n in (0.16, 0.15, 0.14)), 1]
        if reference == "Engine.BlackTexture":
            material["baseColor"] = [0, 0, 0, 1]
    return material, size


def append_brushes(meshes, brushes, materials, rendered, positions, indices, surface_index=None):
    """The approximate pass: every additive brush as its own shell of polygons."""
    if surface_index is None:
        surface_index = material_index(meshes)
    lookup = {}
    for brush in brushes:
        name, offset, faces = brush["name"], brush["offset"], brush["faces"]
        if brush["op"] != kf1_bsp.ADD:
            continue
        if all(face["texture"] == "Engine.BlackTexture" for face in faces):
            continue
        primitives = {}
        for face in faces:
            reference = face["texture"]
            if reference not in lookup:
                material, size = brush_material(meshes, reference, surface_index)
                lookup[reference] = len(materials), size
                materials.append(material)
            index, (width, height) = lookup[reference]
            primitive = primitives.setdefault(index, {"positions": [], "indices": [], "uv": [], "rgba": [], "material": index})
            first = len(primitive["positions"]) // 3
            collision_start = len(positions) // 3
            for vertex in face["Vertex"]:
                world = [a + b for a, b in zip(vertex, offset, strict=True)]
                point = [round(n, 4) for n in world_point(world, ORIGIN, SCALE)]
                positions.extend(point)
                primitive["positions"].extend(point)
                if color := materials[index].get("baseColor"):
                    primitive["rgba"].extend(round(v * 255) for v in color)
                delta = [a - b for a, b in zip(vertex, face["Origin"], strict=True)]
                primitive["uv"].extend(
                    (math.sumprod(delta, face["TextureU"]) / width, 1 - math.sumprod(delta, face["TextureV"]) / height)
                )
            for i in range(1, len(face["Vertex"]) - 1):
                indices.extend((collision_start, collision_start + i, collision_start + i + 1))
                primitive["indices"].extend((first, first + i, first + i + 1))
        rendered.append({"name": name, "primitives": list(primitives.values())})


def append_compiled(meshes, compiled, sources, materials, rendered, positions, indices, surface_index):
    """The boolean skin: each triangle keeps the texture and UV basis of the brush face it came from."""
    lookup, hidden, groups = {}, {}, {}
    for name, face_index, triangle in compiled.triangles:
        if name not in hidden:
            hidden[name] = all(face["texture"] == "Engine.BlackTexture" for face in sources[name]["faces"])
        if hidden[name]:
            continue
        face = sources[name]["faces"][face_index] if face_index is not None else None
        reference = face["texture"] if face else ""
        if reference not in lookup:
            material, size = brush_material(meshes, reference, surface_index)
            lookup[reference] = len(materials), size
            materials.append(material)
        index, (width, height) = lookup[reference]
        group = groups.setdefault(name, {})
        primitive = group.setdefault(index, {"positions": [], "indices": [], "uv": [], "rgba": [], "material": index})
        first = len(primitive["positions"]) // 3
        collision_start = len(positions) // 3
        origin = [a + b for a, b in zip(face["Origin"], sources[name]["offset"], strict=True)] if face else (0, 0, 0)
        axis_u, axis_v = (face["TextureU"], face["TextureV"]) if face else ((1, 0, 0), (0, 1, 0))
        for vertex in triangle:
            point = [round(n, 4) for n in world_point(vertex, ORIGIN, SCALE)]
            positions.extend(point)
            primitive["positions"].extend(point)
            if color := materials[index].get("baseColor"):
                primitive["rgba"].extend(round(v * 255) for v in color)
            delta = [a - b for a, b in zip(vertex, origin, strict=True)]
            primitive["uv"].extend((math.sumprod(delta, axis_u) / width, 1 - math.sumprod(delta, axis_v) / height))
        indices.extend((collision_start, collision_start + 1, collision_start + 2))
        primitive["indices"].extend((first, first + 1, first + 2))
    for name, primitives in groups.items():
        rendered.append({"name": name, "primitives": list(primitives.values())})


@dataclass
class SurfaceIndex:
    paths: dict[str, list[Path]]
    texture_flags: dict[str, dict[str, str]]


def material_index(meshes):
    index = {}
    for pattern in ("*/**/*.tga", "*/**/*.mat", "*/**/*.props.txt"):
        for path in meshes.glob(pattern):
            name = path.name.removesuffix(".props.txt") if path.suffix == ".txt" else path.stem
            index.setdefault(name.casefold(), []).append(path)
    texture_flags = {}
    audit = meshes.parent / "native-materials.log"
    if audit.is_file():
        for name, masked, alpha, sides in re.findall(
            r"^TEXTURE (\S+) (True|False) (True|False) (True|False)$", audit.read_text(errors="replace"), re.M
        ):
            texture_flags[name.casefold()] = {
                "bMasked": masked.lower(),
                "bAlphaTexture": alpha.lower(),
                "bTwoSided": sides.lower(),
            }
    return SurfaceIndex(index, texture_flags)


def surface_paths(index, meshes, reference, qualified):
    package, *groups, name = reference.casefold().split(".")
    folders = {}
    for path in index.paths.get(name, ()):
        key = tuple(part.casefold() for part in path.relative_to(meshes).parts[:-1])
        folders.setdefault(key, {})[path.suffix] = path
    local = {key: paths for key, paths in folders.items() if key[0] == package}
    flattened = [paths for key, paths in local.items() if len(key) == 2 and key[1] in UE2_MATERIAL_CLASS_FOLDERS]
    exact = local.get((package, *groups))
    if exact:
        if ".txt" not in exact and len(local) == 2 and len(flattened) == 1 and ".txt" in flattened[0]:
            return {**exact, ".txt": flattened[0][".txt"]}
        return exact
    choices = flattened if len(flattened) == len(local) else []
    if not choices and not qualified:
        choices = list((local or folders).values())
    return choices[0] if len(choices) == 1 else {}


def source_properties(paths, meshes, reference):
    sidecar = paths.get(".txt")
    if sidecar is None:
        grouped = meshes.parent / "source-audit/grouped"
        path = next(iter(paths.values()))
        package, *groups, name = reference.split(".")
        for candidate in (
            grouped.joinpath(package, *groups, name + ".props.txt"),
            grouped / path.relative_to(meshes).with_suffix(".props.txt"),
        ):
            if candidate.is_file():
                sidecar = candidate
                break
    if sidecar is None:
        return {}
    return dict(re.findall(r"^(\w+)\s*=\s*(.+)$", sidecar.read_text(errors="replace"), re.M))


def _key_mask(rgb, key, tolerance):
    """Per texel, the largest channel distance from the key color; 0 is an exact match."""
    difference = ImageChops.difference(rgb, Image.new("RGB", rgb.size, tuple(key)))
    channels = (difference.getchannel("R"), difference.getchannel("G"), difference.getchannel("B"))
    return ImageChops.lighter(ImageChops.lighter(channels[0], channels[1]), channels[2])


def keyed_texture(meshes, texture, key, tolerance=12):
    """The diffuse with its keyed background made transparent, written where the pack builder reads it.

    Unity's own image loader refuses umodel's RLE-compressed TGAs, so the keyed texels are dropped here and the
    builder gets a PNG it can import with its alpha intact.
    """
    destination = meshes.parent / KEYED_DIRECTORY / f"{texture.stem}-{key[0]:02x}{key[1]:02x}{key[2]:02x}.png"
    destination.parent.mkdir(parents=True, exist_ok=True)
    with Image.open(texture) as image:
        rgba = image.convert("RGBA")
    flat = _key_mask(rgba.convert("RGB"), key, tolerance)
    rgba.putalpha(ImageChops.darker(rgba.getchannel("A"), flat.point(lambda value: 0 if value <= tolerance else 255)))
    rgba.save(destination)
    return destination.relative_to(meshes.parent)


ALPHA_COVERAGE_MODES = ("MODULATE", "BRIGHTEN", "DARKEN", "TRANSLUCENT")


def alpha_coverage(path, minimum=0.02):
    """Whether the export gave this texture an alpha channel that actually cuts, rather than one all white.

    umodel writes a color-keyed texture with its keyed texels already transparent. A blend that multiplies the
    framebuffer has to discard those texels: their color is the key, usually black, and multiplying by it paints
    the world black behind the sheet.
    """
    if not Path(path).is_file():
        return False
    with Image.open(path) as image:
        rgba = image.convert("RGBA")
    width, height = rgba.size
    transparent = sum(rgba.getchannel("A").histogram()[:128])
    return minimum * width * height <= transparent <= (1 - minimum) * width * height


def color_key(path, masked=0.25, share=0.08, border=0.9, tolerance=12):
    """The background color a masked texture keys out, when its export leaves that background opaque.

    UE2 drops a masked texel whose alpha falls under the cutoff, and umodel writes some DXT1 diffs with a
    partial or absent alpha channel, so the keyed background survives in the color alone. Only a texture whose
    alpha channel does no real work (fewer than `masked` of its texels under the cutoff) is read for a key, and
    the key has to run all the way round the border and cover a real share of the map; a skin that merely has
    dark texels in the middle is content and keeps them.
    """
    with Image.open(path) as image:
        rgba = image.convert("RGBA")
    rgb = rgba.convert("RGB")
    width, height = rgb.size
    if sum(rgba.getchannel("A").histogram()[: 128]) >= masked * width * height:
        return None
    key = rgb.getpixel((0, 0))
    flat = _key_mask(rgb, key, tolerance)
    if sum(flat.histogram()[: tolerance + 1]) < share * width * height:
        return None
    ring = [
        *flat.crop((0, 0, width, 1)).tobytes(),
        *flat.crop((0, height - 1, width, height)).tobytes(),
        *flat.crop((0, 0, 1, height)).tobytes(),
        *flat.crop((width - 1, 0, width, height)).tobytes(),
    ]
    if sum(1 for value in ring if value > tolerance) > (1 - border) * len(ring):
        return None
    return list(key)


def surface_flags(material, properties):
    output = properties.get("FrameBufferBlending") or properties.get("OutputBlending", "")
    blend = {
        "OB_Masked": "MASK",
        "OB_Modulate": "MODULATE",
        "OB_Translucent": "TRANSLUCENT",
        "OB_Brighten": "BRIGHTEN",
        "OB_Darken": "DARKEN",
        "OB_Invisible": "INVISIBLE",
        "FB_Modulate": "MODULATE",
        "FB_AlphaBlend": "BLEND",
        "FB_AlphaModulate_MightNotFogCorrectly": "MODULATE",
        "FB_Translucent": "TRANSLUCENT",
        "FB_Darken": "DARKEN",
        "FB_Brighten": "BRIGHTEN",
        "FB_Invisible": "INVISIBLE",
    }
    alpha_test = properties.get("AlphaTest") == "true" or properties.get("bMasked") == "true"
    if output or "AlphaTest" in properties or "bMasked" in properties or "bAlphaTexture" in properties:
        mode = blend.get(output.partition(" ")[0], "OPAQUE")
        if (not output and properties.get("bAlphaTexture") == "true" and not alpha_test) or (
            output.startswith("OB_Normal") and "opacityTexture" in material
        ):
            mode = "BLEND"
        if alpha_test and mode == "OPAQUE":
            mode = "MASK"
        material.pop("alphaCutoff", None)
        if alpha_test or mode == "MASK":
            default_ref = 128 if mode == "MASK" else 0
            cutoff = int(properties.get("AlphaRef", default_ref))
            material["alphaCutoff"] = (cutoff if alpha_test else cutoff or default_ref) / 255
        material["alphaMode"] = mode
        writes_depth = mode in ("OPAQUE", "MASK")
        depth_write = (
            properties.get("ZWrite", "false") == "true" if "FrameBufferBlending" in properties or not writes_depth else True
        )
        material["depthWrite"] = "On" if depth_write else "Off"
    sides = properties.get("TwoSided", properties.get("bTwoSided"))
    if sides is not None:
        material["doubleSided"] = sides == "true" or properties.get("TreatAsTwoSided") == "true"


def resolve_surface(index, meshes, reference, qualified, ancestors):
    paths = surface_paths(index, meshes, reference, qualified)
    path = paths.get(".tga") or paths.get(".mat") or paths.get(".txt")
    fallback = FIR_SHADER_FALLBACKS.get(reference.casefold())
    if (path is None and fallback is None) or path in ancestors:
        return None
    package = reference.partition(".")[0]
    properties = {}
    if path:
        ancestors = ancestors | {path}
        properties = source_properties(paths, meshes, reference)
        package = path.relative_to(meshes).parts[0]

    def input_surface(value, scope=package, explicit=True):
        if match := re.fullmatch(r"\w+'([^']+)'", value.strip()):
            value = match[1]
        if value and value != "None":
            child = f"{scope}.{value}" if scope and not value.casefold().startswith(f"{scope.casefold()}.") else value
            return resolve_surface(index, meshes, child, explicit, ancestors)
        return None

    if path and path.suffix == ".tga":
        properties.update(index.texture_flags.get(reference.casefold(), {}))
        material = {"texture": str(path.relative_to(meshes.parent)), "wrapS": 10497, "wrapT": 10497}
        if not ("bMasked" in properties or "bAlphaTexture" in properties):
            with Image.open(path) as image:
                if "A" in image.getbands() and image.getextrema()[-1][0] < 128 <= image.getextrema()[-1][1]:
                    material.update(alphaMode="MASK", alphaCutoff=0.5)
    else:
        exported = dict(re.findall(r"^(\w+)=(.+)$", path.read_text(errors="replace"), re.M)) if path and path.suffix == ".mat" else {}
        candidates = [(properties.get(key, ""), package, True) for key in ("Material", "Diffuse", "Material1", "FallbackMaterial")]
        candidates.extend(((exported.get("DiffuseSource", ""), "", True), (exported.get("Diffuse", ""), package, False)))
        if fallback:
            candidates.append((fallback, "", True))
            if not (properties.get("FrameBufferBlending") or properties.get("OutputBlending")):
                properties["OutputBlending"] = "OB_Masked"
        material = next((result for args in candidates if (result := input_surface(*args))), None)
        if material is None:
            return None
        for key, field in (
            ("Opacity", "opacityTexture"),
            ("SelfIllumination", "emissionTexture"),
            ("SelfIlluminationMask", "emissionMaskTexture"),
        ):
            if key in properties:
                material.pop(field, None)
                if layer := input_surface(properties[key]):
                    material[field] = layer["texture"]
        pan_axes = [axis for axis in ("U", "V") if properties.get(f"{axis}OscillationType", "").split()[:1] == ["OT_Pan"]]
        if pan_axes:
            material["uvPan"] = [
                float(properties.get(f"{axis}Oscillation{parameter}", 0)) * sign if axis in pan_axes else 0
                for parameter in ("Rate", "Phase", "Amplitude")
                for axis, sign in (("U", 1), ("V", -1 if parameter == "Amplitude" else 1))
            ]
    if properties:
        material["sourceProperties"] = True
        surface_flags(material, properties)
    if material.get("alphaMode") == "MASK" and material.get("texture"):
        diffuse = meshes.parent / material["texture"]
        if key := color_key(diffuse):
            material["colorKey"] = key
            material["texture"] = str(keyed_texture(meshes, diffuse, key))
    covered = material.get("alphaMode") in ALPHA_COVERAGE_MODES and material.get("texture")
    if covered and alpha_coverage(meshes.parent / material["texture"]):
        material["alphaCoverage"] = True
    return material


def static_material(index, meshes, reference, source, qualified=False):
    material = {"name": reference or source.get("name", ""), "doubleSided": True, "alphaMode": "OPAQUE"}
    if reference and (resolved := resolve_surface(index, meshes, reference, qualified, set())):
        resolved.pop("sourceProperties", None)
        material.update(resolved)
    else:
        material["baseColor"] = source.get("pbrMetallicRoughness", {}).get("baseColorFactor", [0.3, 0.3, 0.3, 1])
    return material


def level_anchors(level):
    """Every Megabonk position the level reserves: spawn, boss spawner, shrines, power-ups and chests."""
    anchors = [level["spawn"]["position"], level["bossSpawner"]["position"], *level["shrineSpots"], *level["powerupSpots"]]
    for edit in level["edits"]:
        payload = json.loads(edit["payload"])
        if payload["catalogId"] == "interactable/chest":
            anchors.append(payload["position"].values())
    return [tuple(anchor) for anchor in anchors]


def append_decoration(meshes, mesh, heights, terrain, level, visible=None):
    """Scatter each decoration layer over the terrain into one Decoration mesh; returns the instance count per slot."""
    deco = terrain["deco_layers"]
    masks = terrain_masks(meshes, heights, {slot: {"mask": layer["density_map"]} for slot, layer in deco.items()})
    anchors = level_anchors(level)
    primitives, counts = [], {}
    for slot, layer in sorted(deco.items()):
        instances = clear_of_anchors(
            deco_instances(heights, layer, masks[slot], terrain["deco_offset"], visible=visible),
            anchors,
            DECO_ANCHOR_CLEARANCE,
        )
        counts[slot] = len(instances)
        primitives.extend(
            deco_primitives(meshes, instances, layer["mesh"], mesh["materials"], DECO_SLOT_SKINS.get(layer["mesh"]))
        )
    mesh["meshes"].append({"name": "Decoration", "primitives": primitives})
    return counts


def is_fog_sheet(mesh):
    """The level's fog sheets are self-lit cards named after fog; the world's light never shades them."""
    return "fog" in mesh.rsplit(".", 1)[-1].casefold()


SKY_BACKDROP_RADIUS = 10.0


def mesh_radius(gltf, data, primitive, scale3):
    """The greatest distance from a primitive's own center to one of its vertices, after its actor's scale, in meters."""
    index = primitive["attributes"].get("POSITION")
    if index is None:
        return math.inf
    points = geometry.read_accessor(gltf, data, index)
    if not points:
        return math.inf
    center = [sum(point[k] for point in points) / len(points) for k in range(3)]
    # same axis swap as mesh_point: glTF Y is Unreal Z, so it takes the actor's third scale
    reach = [max(abs(point[k] - center[k]) for point in points) * scale3[[0, 2, 1][k]] for k in range(3)]
    return math.sqrt(sum(n * n for n in reach)) * MESH_UNITS * SCALE


def is_backdrop(gltf, data, actor):
    """True when a sky-zone actor's own geometry is big enough to be the level's backdrop rather than a prop."""
    return any(
        mesh_radius(gltf, data, primitive, actor["scale"]) >= SKY_BACKDROP_RADIUS
        for primitive in gltf["meshes"][0]["primitives"]
    )


def unpack_map(meshes, actors, heights, terrain, brushes=(), csg=False, compiled=None, *, layers, visible=None):
    """The survival level's mesh document: terrain, static meshes and the brush world."""
    if compiled is None and csg:
        compiled = kf1_bsp.compile_brushes(brushes)
    materials = [{"alphaMode": "OPAQUE", "doubleSided": False}]
    index = material_index(meshes)
    lookup, loaded = {}, {}
    slots = Counter()
    rendered = [{"name": "Terrain", "primitives": terrain_layer_primitives(meshes, heights, layers, materials, visible)}]
    sky_origin = next((actor["location"] for actor in actors if actor.get("class") == SKY_ZONE), None)
    for actor in actors:
        if actor["mesh"] is None:
            continue
        path, gltf, data = load_mesh(meshes, actor["mesh"], loaded)
        in_sky_zone = sky_origin is not None and actor.get("zone") == SKY_ZONE
        # Both copies of the ring dome are the veil: the upright one veils the sky above the horizon, its pitched-over twin the valley floor below it.
        sky_fog_ring = in_sky_zone and actor["mesh"] == SKY_FOG_RING_MESH
        # The native lower fog ring wraps the sky camera despite its small radius.
        sky = in_sky_zone and (sky_fog_ring or is_backdrop(gltf, data, actor))
        flags = {"sky": True} if sky else {"selfLit": True} if is_fog_sheet(actor["mesh"]) else {}
        if sky_fog_ring:
            flags["skyFogRing"] = True
        if "ambientGlow" in actor:
            flags["ambientGlow"] = actor["ambientGlow"]
        primitives = []
        for primitive in gltf["meshes"][0]["primitives"]:
            slot = primitive.get("material", 0)
            source = gltf.get("materials", [{}])[slot]
            skins = actor.get("skins", {})
            reference, qualified = primitive_reference(actor["mesh"], slot, source, skins)
            key = path, slot, reference, qualified, tuple(flags.items())
            if key not in lookup:
                lookup[key] = len(materials)
                materials.append(static_material(index, meshes, reference, source, qualified=qualified) | flags)
            material = materials[lookup[key]]
            if "texture" in material:
                status = "textured"
            elif reference is None:
                status = "empty"
            else:
                status = "unresolved" if qualified else "legacy-fallback"
            slots[actor["mesh"], slot, reference, status, material.get("texture")] += 1
            primitives.append(
                render_primitive(
                    gltf,
                    data,
                    primitive,
                    actor["rotation"],
                    actor["scale"],
                    actor["location"],
                    sky_origin if sky else ORIGIN,
                    SCALE,
                    lookup[key],
                )
            )
            converted = primitives[-1]
            color = material.get("baseColor")
            if color and not converted["rgba"]:
                converted["rgba"] = [round(v * 255) for v in color] * (len(converted["positions"]) // 3)
        rendered.append({"name": actor["name"], "primitives": primitives} | ({"sky": True} if sky else {}))
    positions, indices = terrain_mesh(heights, ORIGIN, SCALE)
    indices = walkable_terrain_indices(heights, indices, visible)
    terrain_end = len(indices)
    if compiled is not None:
        append_compiled(meshes, compiled, {brush["name"]: brush for brush in brushes}, materials, rendered, positions, indices, index)
    append_brushes(meshes, compiled.uncarved if compiled is not None else brushes, materials, rendered, positions, indices, index)
    terrain, brush_collision = indices[:terrain_end], indices[terrain_end:]
    terrain = drop_hidden_walls(heights, positions, terrain, visible, drawn_triangles(rendered))
    terrain = drop_unreachable_terrain(heights, positions, terrain, brush_collision, actors, visible)
    indices = terrain + brush_collision
    collision = {"positions": [round(n, 4) for n in positions], "indices": indices}
    return {
        "meshes": rendered,
        "materials": materials,
        "perimeter": walls(collision_triangles(collision)),
        "collision": collision,
        "staticMaterialSlots": [
            {"mesh": mesh, "slot": slot, "source": source, "status": status, "texture": texture, "count": count}
            for (mesh, slot, source, status, texture), count in sorted(
                slots.items(), key=lambda entry: (entry[0][0], entry[0][1], entry[0][2] or "")
            )
        ],
    }


def drop_unreachable_terrain(heights, positions, terrain, brush_collision, actors, visible):
    """The terrain collision indices with the undrawn quads cut off from the first PlayerStart removed; the brush tail only feeds the reach."""
    start = next((actor for actor in actors if actor.get("class") == "PlayerStart"), None)
    if start is None or visible is None:
        return terrain
    triangles = collision_triangles({"positions": positions, "indices": terrain + brush_collision})
    try:
        spawn = floor_placement(triangles, start["location"], ORIGIN, SCALE, SPAWN_CLEARANCE)
    except ValueError:
        return terrain
    reach = geometry.walkable_reach([points for points, _surface in triangles], spawn, kill_floor=KILL_FLOOR_Y)
    return reachable_terrain_indices(heights, positions, terrain, visible, reach)


def pack_textures(work):
    """The textures the pack build reads, deduplicated; names the material when one is missing."""
    path = work / MESH_NAME
    if not path.is_file():
        raise ValueError(f"{path} is missing: run uv run scripts/kf1_mountain_pass.py prepare first")
    found = []
    for material in json.loads(path.read_text()).get("materials", ()):
        for field in ("texture", "opacityTexture", "emissionTexture", "emissionMaskTexture"):
            texture = material.get(field)
            if not texture:
                continue
            if not (work / texture).is_file():
                name = material.get("name") or "<unnamed material>"
                raise ValueError(f"material {name} needs texture {texture}, which is not under {work}")
            if texture not in found:
                found.append(texture)
    return [Path(texture) for texture in found]


def prepare(source, meshes, output, csg=False):
    t3d = source / "KF-MountainPass.t3d"
    verify_export(t3d)
    text = t3d.read_text(encoding="latin-1")
    actors = parse_actors(text, ACTOR_CLASSES | {"PathNode"})
    heights = read_heightmap((source / "Terrain_Main.bmp").read_bytes())
    terrain = terrain_triangles(heights, ORIGIN, SCALE)
    skipped = []
    brushes = parse_brushes(text)
    compiled = kf1_bsp.compile_brushes(brushes) if csg else None
    terrain_layers = parse_terrain_layers(text)
    visible = quad_visibility(terrain_layers["quad_words"], len(heights) - 1)
    mesh = unpack_map(
        meshes,
        enlarge_vehicles(actors),
        heights,
        terrain,
        brushes,
        compiled=compiled,
        layers=terrain_layers["layers"],
        visible=visible,
    )
    level = make_level(
        collision_triangles(mesh["collision"]),
        actors,
        skipped,
        heights=heights,
        visible=visible,
        drawn=drawn_triangles(mesh["meshes"]),
    )
    counts = append_decoration(meshes, mesh, heights, terrain_layers, level, visible)
    print("Decoration instances: " + ", ".join(f"slot {slot} {count}" for slot, count in sorted(counts.items())))
    slots = mesh.pop("staticMaterialSlots")
    (output / "static_material_slots.json").write_text(json.dumps(slots, indent=2) + "\n")
    counts = Counter()
    for row in slots:
        counts[row["status"]] += row["count"]
    print("Static mesh primitives: " + ", ".join(f"{count} {status}" for status, count in sorted(counts.items())))
    (output / MESH_NAME).write_text(json.dumps(mesh, separators=(",", ":")))
    (output / LEVEL_NAME).write_text(json.dumps(level, indent=2) + "\n")
    return level, skipped, compiled


def terrain_inventory_command(work):
    """Write the terrain layer inventory and print its table; returns the inventory."""
    t3d = work / "export" / T3D_NAME
    verify_export(t3d)
    inventory = terrain_inventory(work / "out", t3d.read_text(encoding="latin-1"))
    (work / "terrain_layers.json").write_text(json.dumps(inventory, indent=2) + "\n")
    return inventory


def main():
    parser = argparse.ArgumentParser(description="Prepare the local Killing Floor 1 Mountain Pass survival level")
    parser.add_argument("command", choices=("verify-export", "prepare", "terrain-inventory", "verify-pack"))
    parser.add_argument("--work", type=Path, default=WORK)
    parser.add_argument("--csg", action="store_true", help="build the brush world with ordered additive and subtractive CSG")
    args = parser.parse_args()
    try:
        source = args.work / "export"
        if args.command == "verify-export":
            verify_export(source / T3D_NAME)
            print(f"Verified the KF-MountainPass level export: {source}")
        elif args.command == "terrain-inventory":
            inventory = terrain_inventory_command(args.work)
            print("\n".join(terrain_table(inventory)))
            print(f"{len(inventory['layers'])} terrain layers, {len(inventory['deco_layers'])} decoration layers")
        elif args.command == "verify-pack":
            textures = pack_textures(args.work)
            print(f"Pack inputs ready: {args.work / MESH_NAME} with {len(textures)} textures")
        else:
            level, skipped, compiled = prepare(source, args.work / "out", args.work, csg=args.csg)
            for item in skipped:
                print(f"Skipped {item}")
            if compiled is not None:
                print(
                    f"Compiled BSP: {len(compiled.triangles)} triangles, {compiled.estimated} matched by the nearest face, "
                    f"{len(compiled.uncarved)} brushes approximate, {len(compiled.cutters)} cutters dropped"
                )
            print(f"Prepared Mountain Pass: spawn {level['spawn']['position']}, boss spawner {level['bossSpawner']['position']}")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
