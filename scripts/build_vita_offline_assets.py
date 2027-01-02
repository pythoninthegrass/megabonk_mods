"""Freeze the user-supplied asset manifest for the Vita port."""

import argparse
import json
import os
import struct
import tempfile
from pathlib import Path

PNG_MAGIC = b"\x89PNG\r\n\x1a\n"

# Graybox render slot to an exact reference-art filename, or None when the
# audit found no standalone candidate and the slot stays a graybox fallback.
SLOT_CANDIDATES = {
    "character.cl4nk": "Clank1.png",
    "character.fox": "Fox.png",
    "character.sir_oofie": None,
    "character.tony": None,
    "deco.tree": "b_tree_Color.png",
    "drop.xp": None,
    "enemy.boss": None,
    "enemy.ghost": "GhostDefault.png",
    "enemy.ghost_greater": None,
    "enemy.ghost_purple": "GhostPurple.png",
    "enemy.ghost_red": "GhostRed.png",
    "enemy.ghostham": None,
    "enemy.mummy": None,
    "enemy.scorpion": None,
    "enemy.zombie": None,
    "enemy.head": None,
    "enemy.skeleton": None,
    "enemy.ghoul": None,
    "enemy.skeleton_armored": None,
    "enemy.slime": None,
    "enemy.bee": None,
    "enemy.boomer_spider": None,
    "enemy.golem": None,
    "enemy.goblin_tank": None,
    "enemy.miniboss_golem": None,
    "enemy.miniboss_pig": None,
    "enemy.normal": None,
    "enemy.skeleton_king": None,
    "portal.final": "BossPortalFinal.png",
    "portal.normal": "BossPortalNormal.png",
    "projectile.dagger": None,
    "weapon.firestaff": "Firestaff.png",
    "weapon.revolver": "Revolver.png",
    "weapon.sword": "Sword.png",
}

FALLBACK_REASONS = {
    "character.sir_oofie": "no standalone sprite in the reference art; the stock sprite is only reachable from unindexed atlases or an unconfirmed name",
    "character.tony": "Tony McZoom is the development character and has no stock sprite in the reference art",
    "drop.xp": "experience orb art exists only inside unindexed atlases",
    "enemy.boss": "Forest stage 0 spawns Lil Bark (Ent1); Ent1.png through Ent3.png are model textures, not standalone sprites",
    "enemy.ghost_greater": "no standalone greater-ghost sprite; _Ghost.png is an ambiguous variant, and task vita:offline:sprites renders the black ghost from the game install",
    "enemy.mummy": "the Mummy is a baked animation frame, not a standalone sprite; task vita:offline:sprites renders it from the game install",
    "enemy.scorpion": "the Scorpion is a baked animation frame, not a standalone sprite; task vita:offline:sprites renders it from the game install",
    "enemy.zombie": "uses a graybox unless a local billboard is staged",
    "enemy.head": "uses a graybox unless a local billboard is staged",
    "enemy.skeleton": "uses a graybox unless a local billboard is staged",
    "enemy.ghoul": "uses a graybox unless a local billboard is staged",
    "enemy.skeleton_armored": "uses a graybox unless a local billboard is staged",
    "enemy.slime": "uses a graybox unless a local billboard is staged",
    "enemy.bee": "uses a graybox unless a local billboard is staged",
    "enemy.boomer_spider": "uses a graybox unless a local billboard is staged",
    "enemy.golem": "uses a graybox unless a local billboard is staged",
    "enemy.goblin_tank": "uses a graybox unless a local billboard is staged",
    "enemy.miniboss_golem": "uses a graybox unless a local billboard is staged",
    "enemy.miniboss_pig": "uses a graybox unless a local billboard is staged",
    "enemy.normal": "the Goblin has no standalone sprite in the reference art; the slot also draws GoblinStrong",
    "enemy.ghostham": "the Ghostham model is not a standalone sprite; task vita:offline:sprites renders it from the game install",
    "enemy.skeleton_king": "Calcium's Dad is a baked animation frame, not a standalone sprite; task vita:offline:sprites renders it from the game install",
    "projectile.dagger": "the Wireless Dagger projectile has no standalone sprite; JoesDagger.png is a weapon icon, not a projectile",
}


def read_png_geometry(path):
    header = path.read_bytes()[:33]
    if not header.startswith(PNG_MAGIC) or header[12:16] != b"IHDR":
        raise ValueError(f"{path.name} is not a PNG file with an IHDR header")
    width, height, bit_depth, color_type, _, _, interlace = struct.unpack(">IIBBBBB", header[16:29])
    return width, height, bit_depth, color_type, interlace


def build_manifest(art_dir):
    art_dir = Path(art_dir)
    if not art_dir.is_dir():
        raise FileNotFoundError(f"reference art directory is not present: {art_dir}")
    slots, fallbacks = [], []
    for slot in sorted(SLOT_CANDIDATES):
        candidate = SLOT_CANDIDATES[slot]
        if candidate is None:
            fallbacks.append({"slot": slot, "reason": FALLBACK_REASONS[slot]})
            continue
        path = art_dir / candidate
        if not path.is_file():
            fallbacks.append({"slot": slot, "reason": f"candidate {candidate} is not present in the reference art"})
            continue
        width, height, bit_depth, color_type, interlace = read_png_geometry(path)
        slots.append(
            {
                "slot": slot,
                "file": candidate,
                "width": width,
                "height": height,
                "bit_depth": bit_depth,
                "color_type": color_type,
                "interlace": interlace,
            }
        )
    return {
        "format": "megabonk-vita-asset-manifest/v1",
        "decisions": {
            "extraction": "standalone PNG files only; atlas UV extraction is deferred because the pinned export carries no UV metadata",
            "matching": "exact filename matches against the reference art; the mapping is not confirmed against the shipped game",
        },
        "slots": slots,
        "fallbacks": fallbacks,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    default_root = os.environ.get("VITA_MEGABONK_DATA_DIR") or str(Path.home() / "git" / "megabonk_data")
    parser.add_argument("art_dir", nargs="?", default=None, help="reference art directory (default: <data checkout>/src/art)")
    args = parser.parse_args()
    art_dir = Path(args.art_dir) if args.art_dir else Path(default_root) / "src" / "art"
    manifest = build_manifest(art_dir)
    output = Path(".tools/vita-offline/asset_manifest.json")
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as temporary:
        staged = Path(temporary) / output.name
        staged.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        staged.replace(output)
    print(f"asset manifest: {len(manifest['slots'])} slots resolved, {len(manifest['fallbacks'])} graybox fallbacks -> {output}")


if __name__ == "__main__":
    main()
