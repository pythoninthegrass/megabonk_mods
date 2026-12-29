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
    rows = sample_catalog()["catalog"]
    for kind, (collection, id_field) in content.COLLECTIONS.items():
        dump[f"{collection}.#"] = 1
        row = next(iter(rows[kind].values()))
        for name, value in row.items():
            dump[f"{collection}[0].{name}"] = value
        dump[f"{collection}[0].{id_field}"] = f"sample_{kind}"
        dump[f"{collection}[0].nested.value"] = 5

    def write():
        inputs = {
            "src/data/game_data.json": dump,
            "src/achievements_raw.json": [sample_quest()],
            "src/ach_unlocks.json": {"sample_quest": ["Map", "sample_maps"]},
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
    assert catalog["catalog"]["maps"]["sample_maps"]["nested.value"] == 5
    assert catalog["quests"]["sample_quest"]["reward"] == ["Map", "sample_maps"]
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
    with pytest.raises(ValueError, match=r"duplicate.*sample_maps"):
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


def stat_row(stat, kind, value, index=0, prefix="statModifiers"):
    return {
        f"{prefix}[{index}].stat": stat,
        f"{prefix}[{index}].modifyType": kind,
        f"{prefix}[{index}].modification": value,
    }


def stat_rows(*modifiers, prefix="statModifiers"):
    rows = {f"{prefix}.#": len(modifiers)}
    for index, (stat, kind, value) in enumerate(modifiers):
        rows |= stat_row(stat, kind, value, index, prefix)
    return rows


def sample_quest():
    return {
        "internal": "sample_quest",
        "stat": "sirOofieKills",
        "desc": 'Kill {value} "enemies"',
        "type": 5,
        "difficulty": 0,
        "target": 5000,
        "targetF": 0.0,
        "targetS": "",
        "useIter": False,
        "iter": 0,
        "enabled": True,
        "hidden": False,
        "sort": 2,
    }


def sample_weapon():
    return {
        "eWeapon": "Revolver",
        "damage": 5.0,
        "knockback": 0.4,
        "critChance": 0.05,
        "procCoefficient": 0.9,
        "attackDuration": 1.0,
        "maxDuration": 5.0,
        "endCooldown": 1.4,
        "burstTime": 1.1,
        "minBurstInterval": 0.02,
        "projectiles": 6,
        "projectileBounces": 0,
        "projectileSpeed": 2.0,
        "spawnProjectileRange": 40.0,
        "canBounce": True,
        "onlySpawnWhenCloseEnemies": True,
        "isEnabled": True,
        "element": "Neutral",
        "effectDuration": 1.5,
        "maxSizeMultiplier": 4.0,
        "canMultiHit": True,
        "isAura": False,
        "price": 5,
        "AchievementRequirement.internalName": "a_revolver",
        "baseStats.#": 2,
        "baseStats[CritDamage]": 0.0,
        "baseStats[Projectiles]": 6.0,
    } | stat_rows(
        ("DamageMultiplier", "Flat", 2.5),
        ("CritDamage", "Flat", 0.2),
        prefix="upgradeData.upgradeModifiers",
    )


def sample_catalog():
    oofie = {"eCharacter": "SirOofie", "isEnabled": True, "price": 0, "passive.ePassive": "Reinforced"}
    oofie |= {"passive.dummyPassive.@": "PassiveAbilityReinforced", "passive.dummyPassive.armorPerLevel": 0.01}
    oofie |= {"passive.dummyPassive.reuseDc.damage": 3.0, "passive.dummyPassive.damageSource": "Flex"}
    oofie |= stat_rows(
        ("MaxHealth", "Flat", 50.0),
        ("MoveSpeedMultiplier", "Addition", -0.02),
        ("Shield", "Flat", 4.0),
        ("FallDamageReduction", "Flat", 0.5),
        ("Armor", "Flat", 0.15),
    )
    fox = {"eCharacter": "Fox", "isEnabled": True, "price": 8, "achievementRequirement.internalName": "a_clank"}
    fox |= {"passive.ePassive": "RngBlessing", "passive.dummyPassive.luckPerLevel": 0.015}
    fox |= stat_rows(("PickupRange", "Flat", 4.0), ("Luck", "Flat", 0.15), ("JumpHeight", "Flat", 1.0))
    tome = {"eTome": "Agility", "isEnabled": True, "price": 0}
    tome |= {
        "statModifier.stat": "MoveSpeedMultiplier",
        "statModifier.modifyType": "Addition",
        "statModifier.modification": 0.15,
    }
    enemy = {
        "enemyName": "Ghost",
        "hp": 10,
        "damage": 10,
        "speed": 6.0,
        "maps": "Graveyard",
        "creditCost": 1.0,
        "canSpawnAfterTime": 0.0,
        "minStage": 0,
        "xp": 1,
        "shield": 0,
        "knockbackResistance": 0.0,
        "rendererScale": 1.0,
    }
    item = {
        "eItem": "Clover",
        "rarity": "Common",
        "isEnabled": True,
        "inItemPool": True,
        "maxAmount": 0,
        "maxAmountPerRun": 0,
        "price": 0,
        "itemTickPriority": 0,
        "dummyItem.@": "ItemClover",
        "dummyItem.luckPerAmount": 0.1,
    }
    shop = {
        "eShopItem": "Banish",
        "price": 8,
        "linearIncrease": 5,
        "exponentialMultiplier": 1.3,
        "maxLevel": 6,
        "value": 0.0,
        "canRefund": True,
        "isEnabled": True,
        "sortingOrder": 3,
        "unlockRequirement.internalName": "a_banish",
    }
    encounter = {
        "encounterType": "GreedAltar",
        "offers.#": 1,
        "offers[0].rarity": "Common",
        "offers[0].effects.#": 1,
        "offers[0].effects[0].effectType": "EGold",
        "offers[0].effects[0].isPositiveEffect": True,
        "offers[0].effects[0].permanent": False,
        "offers[0].effects[0].value": 0.5,
        "offers[0].effects[0].duration": 0.0,
        "offers[0].effects[0].statModifier.stat": "Difficulty",
        "offers[0].effects[0].statModifier.modifyType": "Flat",
        "offers[0].effects[0].statModifier.modification": 0.1,
    }
    timeline = "stages[0].stageTimeline"
    desert = {
        "eMap": "Desert",
        "price": 0,
        "numChestsMultiplier": 1.0,
        "numShrinesPotsAndOtherMultiplier": 1.0,
        "numShrinesMultiplier": 1.0,
        "stages.#": 1,
        f"{timeline}.stageTime": 600.0,
        f"{timeline}.startEnemies.#": 1,
        f"{timeline}.startEnemies[0]": "Mummy",
        f"{timeline}.minibosses.#": 0,
        f"{timeline}.events.#": 3,
    }
    for index, (kind, minute, enemy_name) in enumerate(
        [("EMiniBoss", 3.0, "MinibossScorpion"), ("ESwarm", 7.0, "Scorpion"), ("EMiniBoss", 8.0, "MinibossPig")]
    ):
        desert |= {
            f"{timeline}.events[{index}].eTimelineEvent": kind,
            f"{timeline}.events[{index}].timeMinutes": minute,
            f"{timeline}.events[{index}].duration": 30.0,
            f"{timeline}.events[{index}].enemies.#": 1,
            f"{timeline}.events[{index}].enemies[0]": enemy_name,
        }
    return {
        "catalog": {
            "characters": {"SirOofie": oofie, "Fox": fox},
            "weapons": {"Revolver": sample_weapon()},
            "tomes": {"Agility": tome},
            "enemies": {"Ghost": enemy},
            "items": {"Clover": item},
            "shop": {"Banish": shop},
            "encounters": {"GreedAltar": encounter},
            "maps": {"Desert": desert},
        },
        "quests": {"sample_quest": sample_quest() | {"reward": ["Map", "Desert"]}},
    }


def test_tables_header_carries_the_values_the_preview_plays():
    header = content.tables.tables_header(sample_catalog())
    for line in (
        "CHARACTER_SirOofie_MAX_HEALTH_FLAT 50",
        "CHARACTER_SirOofie_SHIELD 4.0f",
        "CHARACTER_SirOofie_MOVE_SPEED_ADDITION -0.02f",
        "CHARACTER_SirOofie_FALL_DAMAGE_REDUCTION 0.5f",
        "CHARACTER_SirOofie_JUMP_HEIGHT 0.0f",
        "CHARACTER_Fox_PICKUP_RANGE 4.0f",
        "CHARACTER_Fox_LUCK 0.15f",
        "CHARACTER_Fox_EVASION 0.0f",
        "CHARACTER_SirOofie_ARMOR 0.15f",
        "CHARACTER_Fox_HEALTH_REGEN 0.0f",
        "CHARACTER_Fox_LIFESTEAL 0.0f",
        "CHARACTER_Fox_PRICE 8",
        "CHARACTER_Fox_PASSIVE_LUCK_PER_LEVEL 0.015f",
        "CHARACTER_SirOofie_PASSIVE_ARMOR_PER_LEVEL 0.01f",
        "WEAPON_Revolver_DAMAGE 5.0f",
        "WEAPON_Revolver_CRIT_CHANCE 0.05f",
        "WEAPON_Revolver_PROC_COEFFICIENT 0.9f",
        "WEAPON_Revolver_MAX_SIZE 4.0f",
        "WEAPON_Revolver_PROJECTILE_SPEED 2.0f",
        "WEAPON_Revolver_SPAWN_RANGE 40.0f",
        "WEAPON_Revolver_PROJECTILES 6",
        "WEAPON_Revolver_BOUNCES 0",
        "WEAPON_Revolver_CAN_BOUNCE true",
        "WEAPON_Revolver_ONLY_NEAR_ENEMIES true",
        "WEAPON_Revolver_UPGRADES {12, 2, 2.5f}, {19, 2, 0.2f}",
        "TOME_Agility_MODIFIER {25, 0, 0.15f}",
        "ENEMY_Ghost_HP 10",
        "ENEMY_Ghost_DAMAGE 10",
        "ENEMY_Ghost_SPEED 6.0f",
        "ENEMY_Ghost_CREDIT_COST 1.0f",
        "ENEMY_Ghost_SPAWN_AFTER 0.0f",
        "ENEMY_Ghost_KNOCKBACK_RESISTANCE 0.0f",
        "STAGE_Desert_1_SECONDS 600",
        "STAGE_Desert_1_MINIBOSS_SECONDS 180, 480",
        "STAGE_Desert_1_SWARM_Scorpion_SECONDS 420",
        "STAGE_Desert_1_SWARM_Scorpion_DURATION 30",
        "MAP_Desert_CHEST_MULTIPLIER 1.0f",
        "MAP_Desert_SHRINE_MULTIPLIER 1.0f",
        "MAP_Desert_ALTAR_MULTIPLIER 1.0f",
        'ITEM_POOL(X) X(Clover, "Clover", ITEM_COMMON, 0)',
    ):
        assert f"#define CONTENT_{line}\n" in header
    assert content.tables.tables_header(sample_catalog()) == header


def test_item_pool_holds_what_a_fresh_save_can_find():
    catalog = sample_catalog()
    items = catalog["catalog"]["items"]
    clover = items["Clover"]
    items["OverpoweredLamp"] = clover | {"eItem": "OverpoweredLamp", "rarity": "Legendary", "maxAmount": 2}
    items["Anvil"] = clover | {"eItem": "Anvil", "unlockRequirement.internalName": "a_anvil"}
    items["CageKey"] = clover | {"eItem": "CageKey", "rarity": "Quest"}
    items["GoldenRing"] = clover | {"eItem": "GoldenRing", "inItemPool": False}
    header = content.tables.tables_header(catalog)
    pool = 'X(Clover, "Clover", ITEM_COMMON, 0) X(OverpoweredLamp, "Overpowered Lamp", ITEM_LEGENDARY, 2)'
    assert f"#define CONTENT_ITEM_POOL(X) {pool}\n" in header


def test_data_header_carries_every_table():
    data = content.tables.data_header(sample_catalog())
    for text in (
        "CONTENT_STAT_Armor = 4,",
        "{4, 2, 0.15f}",
        '{"armorPerLevel", 0.01f}',
        '"Reinforced"',
        '"Revolver"',
        '"a_revolver"',
        '{"luckPerAmount", 0.1f}',
        '"Clover"',
        '"Banish"',
        '"a_banish"',
        '"GreedAltar"',
        '"EGold"',
        '"sirOofieKills"',
        r'"Kill 5000 \"enemies\""',
        '"Map", "Desert"',
        '"MinibossPig"',
    ):
        assert text in data
    assert "reuseDc" not in data and '"damageSource"' not in data
    assert content.tables.data_header(sample_catalog()) == data


def test_quest_text_and_reward_names_are_filled_from_the_localization():
    catalog = sample_catalog()
    quest = catalog["quests"]["sample_quest"]
    quest["desc"] = "Kill {value} enemies as {sir_oofie}"
    quest["keys"] = [["sir_oofie", "Sir Oofie"]]
    quest["reward"] = ["Item", "Rollerblades"]
    catalog["localization"] = {"ItemsPink": {"Rollerblades_NAME": "Turbo Skates"}}
    data = content.tables.data_header(catalog)
    assert '"Kill 5000 enemies as Sir Oofie"' in data
    assert '"Item", "Rollerblades", "Turbo Skates"' in data
    catalog["localization"] = {}
    quest["reward"] = ["Item", "BrassKnuckles"]
    assert '"BrassKnuckles", "Brass Knuckles"' in content.tables.data_header(catalog)


def test_header_rejects_unsupported_modifier_on_a_value_the_preview_plays():
    catalog = sample_catalog()
    catalog["catalog"]["characters"]["Fox"] |= stat_rows(("MaxHealth", "Multiplication", 2.0))
    with pytest.raises(ValueError, match="Fox"):
        content.tables.tables_header(catalog)


def with_modifier(place, stat, kind):
    catalog = sample_catalog()
    rows = catalog["catalog"]
    if place == "character":
        rows["characters"]["Fox"] |= stat_rows((stat, kind, 1.0))
    elif place == "weapon":
        rows["weapons"]["Revolver"] |= stat_rows((stat, kind, 1.0), prefix="upgradeData.upgradeModifiers")
    elif place == "tome":
        rows["tomes"]["Agility"] |= {"statModifier.stat": stat, "statModifier.modifyType": kind}
    else:
        rows["encounters"]["GreedAltar"] |= {
            "offers[0].effects[0].statModifier.stat": stat,
            "offers[0].effects[0].statModifier.modifyType": kind,
        }
    return catalog


PLACES = ["character", "weapon", "tome", "encounter"]


@pytest.mark.parametrize("place", PLACES)
@pytest.mark.parametrize("stat,kind,unknown", [("Swagger", "Flat", "Swagger"), ("Luck", "Divide", "Divide")])
def test_unknown_stat_or_modifier_type_fails_the_build(place, stat, kind, unknown):
    with pytest.raises(ValueError, match=unknown):
        content.tables.data_header(with_modifier(place, stat, kind))


@pytest.mark.parametrize("place", PLACES)
@pytest.mark.parametrize("stat,kind,unknown", [("Swagger", "Flat", "Swagger"), ("Luck", "Divide", "Divide")])
def test_ignore_list_drops_a_named_unknown_modifier(monkeypatch, place, stat, kind, unknown):
    monkeypatch.setattr(content.tables, "IGNORED_MODIFIERS", frozenset({unknown}))
    catalog = with_modifier(place, stat, kind)
    data = content.tables.data_header(catalog)
    content.tables.tables_header(catalog)
    assert unknown not in data


def test_unknown_base_stat_fails_the_build():
    catalog = sample_catalog()
    catalog["catalog"]["weapons"]["Revolver"]["baseStats[Swagger]"] = 1.0
    with pytest.raises(ValueError, match="Swagger"):
        content.tables.data_header(catalog)


def test_build_writes_both_headers_beside_the_catalog(snapshot, tmp_path):
    source, _, _ = snapshot
    content.build_catalog(source, tmp_path / "out" / "content.json")
    names = sorted(path.name for path in (tmp_path / "out").iterdir())
    assert names == ["content.json", "content_data.h", "content_tables.h"]
