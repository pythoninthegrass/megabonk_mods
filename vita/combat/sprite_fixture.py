"""Generate local, synthetic PNGs for the desktop manifest render fixture."""

import json
import struct
import sys
import zlib
from pathlib import Path


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def png(index, alpha):
    rgba = bytes((index, 0, 255 - index, alpha))
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 2, 8, 6, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress((b"\0" + rgba * 2) * 2))
        + chunk(b"IEND", b"")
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
    )
    for mode in ("mapped", "fallback"):
        directory = root / mode
        directory.mkdir()
        entries = []
        for index, slot in enumerate(slots, 1):
            file = f"{index}.png"
            if mode == "fallback" and slot in {"character.cl4nk", "enemy.boss", "drop.xp", "enemy.skeleton_king", "enemy.mummy", "enemy.head"}:
                continue
            if mode != "fallback" or slot not in {"portal.final", "projectile.dagger"}:
                (directory / file).write_bytes(
                    b"unreadable"
                    if mode == "fallback" and slot == "enemy.ghost_red"
                    else png(index, 0 if mode == "fallback" and slot == "enemy.ghost_greater" else 255)
                )
            entries.append({"slot": slot, "file": file})
        (directory / "asset_manifest.json").write_text(
            json.dumps({"format": "megabonk-vita-asset-manifest/v1", "slots": entries}), encoding="utf-8"
        )


if __name__ == "__main__":
    main(Path(sys.argv[1]))
