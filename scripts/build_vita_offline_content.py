"""Compile the pinned local Megabonk data export into an offline Vita catalog."""

import argparse
import hashlib
import json
import re
import tempfile
import vita_content_tables as tables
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
    headers = {"content_tables.h": tables.tables_header(catalog), "content_data.h": tables.data_header(catalog)}
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as temporary:
        staged = Path(temporary) / output.name
        with staged.open("w", encoding="utf-8") as stream:
            json.dump(catalog, stream, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
            stream.write("\n")
        for name, header in headers.items():
            (Path(temporary) / name).write_text(header, encoding="utf-8")
            (Path(temporary) / name).replace(output.with_name(name))
        staged.replace(output)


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
