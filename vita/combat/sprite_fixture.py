"""Generate local, synthetic PNGs for the desktop manifest render fixture."""

import json
import random
import struct
import sys
import zlib
from pathlib import Path


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def encode(width, height, rows):
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + row for row in rows)))
        + chunk(b"IEND", b"")
    )


def png(index, alpha):
    rgba = bytes((index, 0, 255 - index, alpha))
    return encode(2, 2, [rgba * 2] * 2)


def solid_png(width, height):
    return encode(width, height, [b"\x80\x80\x80\xff" * width] * height)


def noise_png(seed, width, height):
    """Opaque random texels, which compression cannot shrink: the loader's largest case for a size."""
    pixels = random.Random(seed).randbytes(width * height * 4)
    rows = [bytearray(pixels[y * width * 4 : (y + 1) * width * 4]) for y in range(height)]
    for row in rows:
        row[3::4] = b"\xff" * width
    return encode(width, height, rows)


# Slots the preview draws today, and the planned total per group (see docs/vita-offline.md).
DRAWN = {
    "character": ("fox", "cl4nk", "sir_oofie", "tony"),
    "weapon": ("sword", "revolver", "firestaff"),
    "tome": (),
    "item": (),
    "enemy": (
        "normal",
        "boss",
        "ghost",
        "ghost_greater",
        "ghost_purple",
        "ghost_red",
        "skeleton_king",
        "ghostham",
        "mummy",
        "scorpion",
        "zombie",
        "head",
        "skeleton",
        "ghoul",
        "skeleton_armored",
        "slime",
        "bee",
        "boomer_spider",
        "golem",
        "goblin_tank",
        "miniboss_golem",
        "miniboss_pig",
    ),
    "shop": (),
    "world": ("drop.xp", "projectile.dagger", "portal.normal", "portal.final", "deco.tree"),
}
PLANNED = {"character": 21, "weapon": 30, "tome": 26, "item": 87, "enemy": 53, "shop": 8, "world": 5}


def planned_slots():
    """Every planned slot, with the drawn ones last so a short manifest table drops them."""
    drawn, filler = [], []
    for group, total in PLANNED.items():
        names = DRAWN[group]
        drawn += [name if group == "world" else f"{group}.{name}" for name in names]
        filler += [f"{group}.planned_{index:02}" for index in range(total - len(names))]
    return filler + drawn


def write_set(directory, slots, width, height):
    """Write one distinct PNG per slot and the manifest that names them."""
    directory.mkdir(parents=True, exist_ok=True)
    entries = []
    for index, slot in enumerate(slots):
        (directory / f"{slot}.png").write_bytes(noise_png(index, width, height))
        entries.append({"slot": slot, "file": f"{slot}.png"})
    write_manifest(directory, entries)


def write_manifest(directory, entries):
    (directory / "asset_manifest.json").write_text(
        json.dumps({"format": "megabonk-vita-asset-manifest/v1", "slots": entries}), encoding="utf-8"
    )


def main(root):
    slots = (
        "character.fox",
        "character.cl4nk",
        "character.sir_oofie",
        "character.tony",
        "enemy.normal",
        "enemy.boss",
        "enemy.ghost",
        "enemy.ghost_greater",
        "enemy.ghost_purple",
        "enemy.ghost_red",
        "drop.xp",
        "projectile.dagger",
        "portal.normal",
        "portal.final",
        "deco.tree",
        "weapon.sword",
        "weapon.revolver",
        "weapon.firestaff",
        "enemy.skeleton_king",
        "enemy.ghostham",
        "enemy.mummy",
        "enemy.scorpion",
        "enemy.zombie",
        "enemy.head",
        "enemy.skeleton",
        "enemy.ghoul",
        "enemy.skeleton_armored",
        "enemy.slime",
        "enemy.bee",
        "enemy.boomer_spider",
        "enemy.golem",
        "enemy.goblin_tank",
        "enemy.miniboss_golem",
        "enemy.miniboss_pig",
    )
    for mode in ("mapped", "fallback"):
        directory = root / mode
        directory.mkdir()
        entries = []
        for index, slot in enumerate(slots, 1):
            file = f"{index}.png"
            if mode == "fallback" and slot in {
                "character.cl4nk",
                "enemy.boss",
                "drop.xp",
                "enemy.skeleton_king",
                "enemy.mummy",
                "enemy.head",
                "enemy.slime",
                "enemy.miniboss_pig",
            }:
                continue
            if mode != "fallback" or slot not in {"portal.final", "projectile.dagger"}:
                (directory / file).write_bytes(
                    b"unreadable"
                    if mode == "fallback" and slot == "enemy.ghost_red"
                    else png(index, 0 if mode == "fallback" and slot == "enemy.ghost_greater" else 255)
                )
            entries.append({"slot": slot, "file": file})
        write_manifest(directory, entries)


if __name__ == "__main__":
    if sys.argv[1] == "--planned":
        write_set(Path(sys.argv[2]), planned_slots(), 256, 256)
    else:
        main(Path(sys.argv[1]))
