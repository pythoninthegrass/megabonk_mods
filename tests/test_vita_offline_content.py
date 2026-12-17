import hashlib
import json
import pytest
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

import build_vita_offline_content as content  # noqa: E402


@pytest.fixture
def snapshot(tmp_path, monkeypatch):
    source = tmp_path / "source"
    dump = {}
    for collection, id_field in content.COLLECTIONS.values():
        dump[f"{collection}.#"] = 1
        separator = "_" if collection in ("unsortedCharacterData", "unsortedWeapons") else "-"
        dump[f"{collection}[0].{id_field}"] = f"sample{separator}{collection}"
        dump[f"{collection}[0].nested.value"] = 5
    for name in content.WEAPON_FIELDS:
        dump[f"unsortedWeapons[0].{name}"] = 1.0
    dump["unsortedWeapons[0].projectiles"] = 1

    def write():
        inputs = {
            "src/data/game_data.json": dump,
            "src/achievements_raw.json": [{"internal": "sample_quest"}],
            "src/ach_unlocks.json": {"sample_quest": ["Map", "sample-maps"]},
            "src/challenges.json": [{"asset": "sample_challenge"}],
            "src/loc_en.json": {"sample": "English"},
        }
        hashes = {}
        for relative_path, payload in inputs.items():
            path = source / relative_path
            path.parent.mkdir(parents=True, exist_ok=True)
            encoded = json.dumps(payload).encode()
            path.write_bytes(encoded)
            hashes[relative_path] = hashlib.sha256(encoded).hexdigest()
        monkeypatch.setattr(content, "INPUT_SHA256", hashes)

    write()
    return source, dump, write


def test_builds_deterministic_catalog_with_stable_lookup_keys(snapshot, tmp_path):
    source, _, _ = snapshot
    output = tmp_path / "generated" / "catalog.json"
    content.build_catalog(source, output)
    first = output.read_bytes()
    catalog = json.loads(first)
    assert catalog["release"]["build"] == "21750826"
    assert catalog["catalog"]["maps"]["sample-maps"]["nested.value"] == 5
    assert catalog["quests"]["sample_quest"]["reward"] == ["Map", "sample-maps"]
    assert catalog["challenges"]["sample_challenge"]["asset"] == "sample_challenge"
    content.build_catalog(source, output)
    assert output.read_bytes() == first


def test_bad_input_does_not_replace_existing_catalog(snapshot, tmp_path):
    source, _, _ = snapshot
    output = tmp_path / "catalog.json"
    content.build_catalog(source, output)
    previous = output.read_bytes()
    (source / "src/challenges.json").write_text("[]", encoding="utf-8")

    with pytest.raises(ValueError, match=r"unsupported snapshot: src/challenges\.json"):
        content.build_catalog(source, output)

    assert output.read_bytes() == previous


def test_rejects_missing_or_duplicate_ids(snapshot, tmp_path):
    source, dump, write = snapshot
    dump["maps.#"] = 2
    write()
    with pytest.raises(ValueError, match=r"maps\[1\].*eMap"):
        content.build_catalog(source, tmp_path / "catalog.json")

    dump["maps[1].eMap"] = dump["maps[0].eMap"]
    write()
    with pytest.raises(ValueError, match=r"duplicate.*sample-maps"):
        content.build_catalog(source, tmp_path / "catalog.json")


def test_cli_reports_missing_input_without_output(tmp_path):
    result = subprocess.run(
        [sys.executable, content.__file__, str(tmp_path)],
        cwd=tmp_path,
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode != 0
    assert "src/data/game_data.json" in result.stderr
    assert not (tmp_path / ".tools").exists()


def stat_row(stat, kind, value, index=0):
    return {
        f"statModifiers[{index}].stat": stat,
        f"statModifiers[{index}].modifyType": kind,
        f"statModifiers[{index}].modification": value,
    }


def sample_catalog():
    oofie = {"eCharacter": "SirOofie", "statModifiers.#": 3}
    oofie |= stat_row("MaxHealth", "Flat", 50.0) | stat_row("MoveSpeedMultiplier", "Addition", -0.02, 1)
    oofie |= stat_row("Shield", "Flat", 4.0, 2)
    fox = {"eCharacter": "Fox", "statModifiers.#": 3} | stat_row("PickupRange", "Flat", 4.0)
    fox |= stat_row("Luck", "Flat", 0.15, 1) | stat_row("JumpHeight", "Flat", 1.0, 2)
    oofie["statModifiers.#"] = 4
    oofie |= stat_row("FallDamageReduction", "Flat", 0.5, 3)
    sword = {
        "eWeapon": "Sword",
        "damage": 11.0,
        "knockback": 2.0,
        "attackDuration": 0.5,
        "maxDuration": 0.5,
        "endCooldown": 0.75,
        "burstTime": 0.5,
        "minBurstInterval": 0.1,
        "projectiles": 1,
        "projectileSpeed": 0.5,
        "spawnProjectileRange": 40.0,
    }
    return {"catalog": {"characters": {"SirOofie": oofie, "Fox": fox}, "weapons": {"Sword": sword}}}


def test_tables_header_carries_character_and_weapon_stats():
    header = content.tables_header(sample_catalog())
    assert "#define CONTENT_CHARACTER_SirOofie_MAX_HEALTH_FLAT 50\n" in header
    assert "#define CONTENT_CHARACTER_SirOofie_SHIELD 4.0f\n" in header
    assert "#define CONTENT_CHARACTER_SirOofie_MOVE_SPEED_ADDITION -0.02f\n" in header
    assert "#define CONTENT_CHARACTER_Fox_PICKUP_RANGE 4.0f\n" in header
    assert "#define CONTENT_CHARACTER_Fox_LUCK 0.15f\n" in header
    assert "#define CONTENT_CHARACTER_Fox_EVASION 0.0f\n" in header
    assert "#define CONTENT_CHARACTER_Fox_JUMP_HEIGHT 1.0f\n" in header
    assert "#define CONTENT_CHARACTER_SirOofie_JUMP_HEIGHT 0.0f\n" in header
    assert "#define CONTENT_CHARACTER_SirOofie_FALL_DAMAGE_REDUCTION 0.5f\n" in header
    assert "#define CONTENT_WEAPON_Sword_PROJECTILE_SPEED 0.5f\n" in header
    assert "#define CONTENT_WEAPON_Sword_SPAWN_RANGE 40.0f\n" in header
    assert "#define CONTENT_WEAPON_Sword_DAMAGE 11.0f\n" in header
    assert "#define CONTENT_WEAPON_Sword_END_COOLDOWN 0.75f\n" in header
    assert "#define CONTENT_WEAPON_Sword_PROJECTILES 1\n" in header
    assert content.tables_header(sample_catalog()) == header


def test_tables_header_rejects_unknown_character_stat_type():
    catalog = sample_catalog()
    catalog["catalog"]["characters"]["Fox"] |= stat_row("MaxHealth", "Multiply", 2.0, 1) | {"statModifiers.#": 2}
    with pytest.raises(ValueError, match="Fox"):
        content.tables_header(catalog)
