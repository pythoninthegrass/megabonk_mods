"""Compile the pinned local Megabonk data export into an offline Vita catalog."""

import argparse
import hashlib
import json
import re
import tempfile
from pathlib import Path

RELEASE = {
    "version": "1.0.69",
    "build": "21750826",
    "depot": "3405342",
    "manifest": "446680890915713051",
    "data_revision": "093dac234d15b3c7d937a6d33ed4810ea2cc4bc2",
}
INPUT_SHA256 = {
    "src/data/game_data.json": "78bd3eb99ea123b95ab06fe2c46df471c3bcf08f5241866f2ae50f15d6b8e0c0",
    "src/achievements_raw.json": "9993351f8db787a018ce0aa74a7bd39a510166dfca205ce9edd1919cb77c2887",
    "src/ach_unlocks.json": "254a960a50d9f4143e9ccf6383e350f6a6de71b3b19627e648b422024adfecde",
    "src/challenges.json": "85e309a6ee63949253a7c5f6630b1bdaf7514bdbdf3de68c1adfd8cfd33026b3",
    "src/loc_en.json": "33b082b098b5ca8e547f254af739f50a7b461afa25519093210bdfa9f011acf8",
}
COLLECTIONS = {
    "items": ("unsortedItems", "eItem"),
    "weapons": ("unsortedWeapons", "eWeapon"),
    "tomes": ("unsortedTomes", "eTome"),
    "characters": ("unsortedCharacterData", "eCharacter"),
    "enemies": ("unsortedEnemies", "enemyName"),
    "maps": ("maps", "eMap"),
    "encounters": ("unsortedEncounters", "encounterType"),
    "shop": ("unsortedShopItems", "eShopItem"),
}
ADDITIONAL_REWARDS = {
    "a_desert": ["Map", "Desert"],
    "a_graveyard": ["Map", "Graveyard"],
    "a_weaponSlots2": ["Shop upgrade", "Weapons"],
    "a_tomeSlots2": ["Shop upgrade", "Tomes"],
}


def read_snapshot(source):
    snapshot = {}
    for relative_path, expected in INPUT_SHA256.items():
        raw = (source / relative_path).read_bytes()
        if hashlib.sha256(raw).hexdigest() != expected:
            raise ValueError(f"unsupported snapshot: {relative_path} does not match the pinned v1.0.69 export")
        snapshot[relative_path] = json.loads(raw)
    return snapshot


def index_rows(rows, field, source):
    indexed = {}
    for index, row in enumerate(rows):
        key = row.get(field)
        if not isinstance(key, str) or not key:
            raise ValueError(f"{source}[{index}] is missing a valid {field}")
        if key in indexed:
            raise ValueError(f"{source} contains duplicate {field} {key}")
        indexed[key] = row
    return indexed


def catalog_rows(dump, collection, field):
    prefix = re.compile(rf"{re.escape(collection)}\[(\d+)\]\.(.+)")
    rows = [{} for _ in range(dump[f"{collection}.#"])]
    for path, value in dump.items():
        match = prefix.fullmatch(path)
        if match:
            index = int(match[1])
            if index >= len(rows):
                raise ValueError(f"{collection}[{index}] exceeds the declared count")
            rows[index][match[2]] = value
    return index_rows(rows, field, collection)


def build_catalog(source, output):
    snapshot = read_snapshot(source)
    dump = snapshot["src/data/game_data.json"]
    rewards = ADDITIONAL_REWARDS | snapshot["src/ach_unlocks.json"]
    quests = index_rows(snapshot["src/achievements_raw.json"], "internal", "quests")
    catalog = {
        "schema": 1,
        "release": RELEASE,
        "catalog": {kind: catalog_rows(dump, collection, field) for kind, (collection, field) in COLLECTIONS.items()},
        "quests": {key: row | {"reward": rewards.get(key)} for key, row in quests.items()},
        "challenges": index_rows(snapshot["src/challenges.json"], "asset", "challenges"),
        "localization": snapshot["src/loc_en.json"],
    }
    header = tables_header(catalog)
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as temporary:
        staged = Path(temporary) / output.name
        with staged.open("w", encoding="utf-8") as stream:
            json.dump(catalog, stream, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
            stream.write("\n")
        header_staged = Path(temporary) / "content_tables.h"
        header_staged.write_text(header, encoding="utf-8")
        header_staged.replace(output.with_name("content_tables.h"))
        staged.replace(output)


CHARACTER_STATS = {
    "MaxHealth": ("MAX_HEALTH_FLAT", {"Flat"}),
    "Shield": ("SHIELD", {"Flat"}),
    "MoveSpeedMultiplier": ("MOVE_SPEED_ADDITION", {"Flat", "Addition"}),
    "PickupRange": ("PICKUP_RANGE", {"Flat"}),
    "Luck": ("LUCK", {"Flat"}),
    "Evasion": ("EVASION", {"Flat"}),
    "JumpHeight": ("JUMP_HEIGHT", {"Flat"}),
    "FallDamageReduction": ("FALL_DAMAGE_REDUCTION", {"Flat"}),
}
WEAPON_FIELDS = {
    "damage": "DAMAGE",
    "knockback": "KNOCKBACK",
    "attackDuration": "ATTACK_DURATION",
    "maxDuration": "MAX_DURATION",
    "endCooldown": "END_COOLDOWN",
    "burstTime": "BURST_TIME",
    "minBurstInterval": "MIN_BURST_INTERVAL",
    "projectileSpeed": "PROJECTILE_SPEED",
    "spawnProjectileRange": "SPAWN_RANGE",
}
IDENTIFIER = re.compile(r"[A-Za-z][A-Za-z0-9_]*")


def c_float(value):
    return f"{float(value)!r}f"


def check_identifier(key):
    if not IDENTIFIER.fullmatch(key):
        raise ValueError(f"{key} is not usable as a C identifier")


def character_defines(key, row):
    check_identifier(key)
    totals = {suffix: 0.0 for suffix, _ in CHARACTER_STATS.values()}
    for index in range(int(row.get("statModifiers.#", 0))):
        stat = row[f"statModifiers[{index}].stat"]
        if stat not in CHARACTER_STATS:
            continue
        suffix, kinds = CHARACTER_STATS[stat]
        kind = row[f"statModifiers[{index}].modifyType"]
        if kind not in kinds:
            raise ValueError(f"character {key} has unsupported {kind} {stat}")
        totals[suffix] += row[f"statModifiers[{index}].modification"]
    return [
        f"#define CONTENT_CHARACTER_{key}_{suffix} " + (str(int(value)) if suffix == "MAX_HEALTH_FLAT" else c_float(value))
        for suffix, value in totals.items()
    ]


def weapon_defines(key, row):
    check_identifier(key)
    lines = [f"#define CONTENT_WEAPON_{key}_{suffix} {c_float(row[name])}" for name, suffix in WEAPON_FIELDS.items()]
    return lines + [f"#define CONTENT_WEAPON_{key}_PROJECTILES {int(row['projectiles'])}"]


def tables_header(catalog):
    characters = catalog["catalog"]["characters"]
    weapons = catalog["catalog"]["weapons"]
    lines = ["/* Generated from the local Megabonk catalog; not for source control. */"]
    for key in sorted(characters):
        lines += character_defines(key, characters[key])
    for key in sorted(weapons):
        lines += weapon_defines(key, weapons[key])
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="root of the pinned local megabonk_data checkout")
    args = parser.parse_args()
    output = Path(".tools/vita-offline/content.json")
    try:
        build_catalog(args.source, output)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")
    print(output)


if __name__ == "__main__":
    main()
