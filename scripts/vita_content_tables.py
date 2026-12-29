"""Render the compiled catalog as the C headers the Vita offline preview builds from."""

import re

BANNER = "/* Generated from the local Megabonk catalog; not for source control. */"
# EStat in declaration order, so the index is the game's own value.
STAT_NAMES = [
    "MaxHealth",
    "HealthRegen",
    "Shield",
    "Thorns",
    "Armor",
    "Evasion",
    "Evolve",
    "DamageReductionMultiplier",
    "DamageCooldownMultiplier",
    "SizeMultiplier",
    "DurationMultiplier",
    "ProjectileSpeedMultiplier",
    "DamageMultiplier",
    "Unused0",
    "EffectDurationMultiplier",
    "AttackSpeed",
    "Projectiles",
    "Lifesteal",
    "CritChance",
    "CritDamage",
    "FireDamage",
    "IceDamage",
    "LightningDamage",
    "EliteDamageMultiplier",
    "KnockbackMultiplier",
    "MoveSpeedMultiplier",
    "JumpHeight",
    "FallDamageReduction",
    "Slam",
    "PickupRange",
    "Luck",
    "GoldIncreaseMultiplier",
    "XpIncreaseMultiplier",
    "ChestIncreaseMultiplier",
    "ChestPriceMultiplier",
    "ShopPriceReduction",
    "Holiness",
    "Wickedness",
    "Difficulty",
    "EliteSpawnIncrease",
    "PowerupBoostMultiplier",
    "PowerupChance",
    "BurnChance",
    "FreezeChance",
    "WeaponBurstCooldown",
    "ProjectileBounces",
    "ExtraJumps",
    "Overheal",
    "HealingMultiplier",
    "SilverIncreaseMultiplier",
    "EnemyAmountMultiplier",
    "EnemySizeMultiplier",
    "EnemySpeedMultiplier",
    "EnemyHpMultiplier",
    "EnemyDamageMultiplier",
    "EnemyScalingMultiplier",
    "PoisonDamageMultiplier",
]
STATS = {name: value for value, name in enumerate(STAT_NAMES)}
MODIFY_TYPES = {"Addition": 0, "Multiplication": 1, "Flat": 2}
# Stat or modifier type names whose rows are dropped instead of failing the build.
IGNORED_MODIFIERS: frozenset = frozenset()
MAP_FLAGS = {"None": 0, "Forest": 1, "Desert": 2, "Hell": 4, "Graveyard": 8}
# Character struct fields the preview reads, each a sum of the listed modifier types.
CHARACTER_TOTALS = {
    "MaxHealth": ("MAX_HEALTH_FLAT", {"Flat"}),
    "Shield": ("SHIELD", {"Flat"}),
    "Armor": ("ARMOR", {"Flat"}),
    "HealthRegen": ("HEALTH_REGEN", {"Flat"}),
    "Lifesteal": ("LIFESTEAL", {"Flat"}),
    "MoveSpeedMultiplier": ("MOVE_SPEED_ADDITION", {"Flat", "Addition"}),
    "PickupRange": ("PICKUP_RANGE", {"Flat"}),
    "Luck": ("LUCK", {"Flat"}),
    "Evasion": ("EVASION", {"Flat"}),
    "JumpHeight": ("JUMP_HEIGHT", {"Flat"}),
    "FallDamageReduction": ("FALL_DAMAGE_REDUCTION", {"Flat"}),
}
WEAPON_FLOATS = {
    "damage": "DAMAGE",
    "knockback": "KNOCKBACK",
    "critChance": "CRIT_CHANCE",
    "procCoefficient": "PROC_COEFFICIENT",
    "maxSizeMultiplier": "MAX_SIZE",
    "attackDuration": "ATTACK_DURATION",
    "maxDuration": "MAX_DURATION",
    "endCooldown": "END_COOLDOWN",
    "burstTime": "BURST_TIME",
    "minBurstInterval": "MIN_BURST_INTERVAL",
    "projectileSpeed": "PROJECTILE_SPEED",
    "spawnProjectileRange": "SPAWN_RANGE",
}
ENEMY_VALUES = {
    "hp": ("HP", int),
    "damage": ("DAMAGE", int),
    "speed": ("SPEED", float),
    "creditCost": ("CREDIT_COST", float),
    "canSpawnAfterTime": ("SPAWN_AFTER", float),
    "knockbackResistance": ("KNOCKBACK_RESISTANCE", float),
}
IDENTIFIER = re.compile(r"[A-Za-z][A-Za-z0-9_]*")


def identifier(key):
    if not IDENTIFIER.fullmatch(key):
        raise ValueError(f"{key} is not usable as a C identifier")
    return key


def c_value(value):
    if value is None:
        return "NULL"
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, float):
        return f"{value!r}f"
    if isinstance(value, int):
        return str(value)
    escaped = value.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\r", "\\r")
    return f'"{escaped}"'


def c_row(*values):
    return "{" + ", ".join(c_value(value) for value in values) + "}"


def entries(row, prefix):
    return [f"{prefix}[{index}]" for index in range(int(row.get(f"{prefix}.#", 0)))]


def strings(row, prefix):
    return [row[path] for path in entries(row, prefix)]


def modifier(owner, stat, kind, value):
    """Return a numbered (stat, type, value) row, or None for an ignored name."""
    if stat in IGNORED_MODIFIERS or kind in IGNORED_MODIFIERS:
        return None
    if stat not in STATS:
        raise ValueError(f"{owner} has unknown stat {stat}")
    if kind not in MODIFY_TYPES:
        raise ValueError(f"{owner} has unknown modifier type {kind} on {stat}")
    return STATS[stat], MODIFY_TYPES[kind], float(value)


def modifier_at(owner, row, path):
    if f"{path}.stat" not in row:
        return []
    found = modifier(owner, row[f"{path}.stat"], row[f"{path}.modifyType"], row[f"{path}.modification"])
    return [found] if found else []


def modifier_list(owner, row, prefix):
    return [found for path in entries(row, prefix) for found in modifier_at(owner, row, path)]


def character_defines(key, row):
    totals = {suffix: 0.0 for suffix, _ in CHARACTER_TOTALS.values()}
    kinds_by_value = {value: name for name, value in MODIFY_TYPES.items()}
    for stat, kind, value in modifier_list(f"character {key}", row, "statModifiers"):
        name = STAT_NAMES[stat]
        if name not in CHARACTER_TOTALS:
            continue
        suffix, kinds = CHARACTER_TOTALS[name]
        if kinds_by_value[kind] not in kinds:
            raise ValueError(f"character {key} has unsupported {kinds_by_value[kind]} {name}")
        totals[suffix] += value
    totals["MAX_HEALTH_FLAT"] = int(totals["MAX_HEALTH_FLAT"])
    totals["PRICE"] = int(row["price"])
    for name, value in row.items():
        if name.startswith("passive.dummyPassive.") and name.endswith("PerLevel"):
            field = re.sub("([A-Z])", r"_\1", name.rsplit(".", 1)[1]).upper()
            totals[f"PASSIVE_{field}"] = float(value)
    return [(f"CHARACTER_{key}_{suffix}", c_value(value)) for suffix, value in totals.items()]


def weapon_defines(key, row):
    defines = [(suffix, c_value(float(row[name]))) for name, suffix in WEAPON_FLOATS.items()]
    defines += [
        ("PROJECTILES", c_value(int(row["projectiles"]))),
        ("BOUNCES", c_value(int(row["projectileBounces"]))),
        ("CAN_BOUNCE", c_value(bool(row["canBounce"]))),
        ("ONLY_NEAR_ENEMIES", c_value(bool(row["onlySpawnWhenCloseEnemies"]))),
    ]
    upgrades = modifier_list(f"weapon {key}", row, "upgradeData.upgradeModifiers")
    if upgrades:
        defines += [("UPGRADES", ", ".join(c_row(*found) for found in upgrades)), ("UPGRADE_COUNT", c_value(len(upgrades)))]
    return [(f"WEAPON_{key}_{suffix}", value) for suffix, value in defines]


def tome_defines(key, row):
    return [(f"TOME_{key}_MODIFIER", c_row(*found)) for found in modifier_at(f"tome {key}", row, "statModifier")]


def enemy_defines(key, row):
    return [(f"ENEMY_{key}_{suffix}", c_value(kind(row[name]))) for name, (suffix, kind) in ENEMY_VALUES.items()]


def seconds(minutes):
    return round(minutes * 60)


def stages(maps):
    for map_key in sorted(maps):
        row = maps[map_key]
        for index in range(int(row.get("stages.#", 0))):
            yield map_key, index + 1, row, f"stages[{index}].stageTimeline"


def stage_defines(map_key, number, row, timeline):
    name = f"STAGE_{map_key}_{number}"
    defines = [(f"{name}_SECONDS", c_value(round(row[f"{timeline}.stageTime"])))]
    minibosses, swarms = [], {}
    for event in entries(row, f"{timeline}.events"):
        start = seconds(row[f"{event}.timeMinutes"])
        if row[f"{event}.eTimelineEvent"] == "EMiniBoss":
            minibosses.append(start)
        elif row[f"{event}.eTimelineEvent"] == "ESwarm":
            for enemy in strings(row, f"{event}.enemies"):
                if enemy in swarms:
                    raise ValueError(f"{map_key} stage {number} has two {enemy} swarms")
                swarms[identifier(enemy)] = start, round(row[f"{event}.duration"])
    if minibosses:
        defines.append((f"{name}_MINIBOSS_SECONDS", ", ".join(c_value(start) for start in sorted(minibosses))))
    for enemy, (start, duration) in swarms.items():
        defines += [(f"{name}_SWARM_{enemy}_SECONDS", c_value(start)), (f"{name}_SWARM_{enemy}_DURATION", c_value(duration))]
    return defines


def item_pool(rows):
    """The items a fresh save can find in a chest."""
    entries = []
    for key, row in sorted(rows.items()):
        if not (row["isEnabled"] and row["inItemPool"]) or row.get("unlockRequirement.internalName") or row["rarity"] == "Quest":
            continue
        name = re.sub("(?<=[a-z])(?=[A-Z])", " ", identifier(key))
        rarity = f"ITEM_{row['rarity'].upper()}"
        entries.append(f'X({identifier(key)}, "{name}", {rarity}, {int(row["maxAmount"])})')
    return [("ITEM_POOL(X)", " ".join(entries))]


def tables_header(catalog):
    """Macros for the values the preview plays."""
    rows = catalog["catalog"]
    builders = {"characters": character_defines, "weapons": weapon_defines, "tomes": tome_defines, "enemies": enemy_defines}
    defines = []
    for kind, build in builders.items():
        for key in sorted(rows[kind]):
            defines += build(identifier(key), rows[kind][key])
    for map_key, number, row, timeline in stages(rows["maps"]):
        defines += stage_defines(identifier(map_key), number, row, timeline)
    for key, row in sorted(rows["maps"].items()):
        if "numChestsMultiplier" in row:
            defines.append((f"MAP_{identifier(key)}_CHEST_MULTIPLIER", c_value(float(row["numChestsMultiplier"]))))
        if "numShrinesPotsAndOtherMultiplier" in row:
            defines.append((f"MAP_{identifier(key)}_SHRINE_MULTIPLIER", c_value(float(row["numShrinesPotsAndOtherMultiplier"]))))
        if "numShrinesMultiplier" in row:
            defines.append((f"MAP_{identifier(key)}_ALTAR_MULTIPLIER", c_value(float(row["numShrinesMultiplier"]))))
    defines += item_pool(rows["items"])
    return "\n".join([BANNER, *(f"#define CONTENT_{name} {value}" for name, value in defines)]) + "\n"


class DataHeader:
    def __init__(self):
        stats = ", ".join(f"CONTENT_STAT_{name} = {value}" for name, value in STATS.items())
        self.lines = [BANNER, "#pragma once", "#include <stdbool.h>", "#include <stddef.h>", f"enum {{ {stats}, }};"]
        self.struct("ContentModifier", "int stat, type; float value;")
        self.struct("ContentParam", "const char *name; float value;")

    def struct(self, name, fields):
        self.lines.append(f"typedef struct {{ {fields} }} {name};")

    def array(self, ctype, name, items):
        """Declare an array and return the (pointer, count) pair that refers to it."""
        if not items:
            return "NULL", 0
        self.lines.append(f"static const {ctype} {name}[] = {{")
        self.lines += [f"    {item}," for item in items]
        self.lines.append("};")
        return name, len(items)

    def table(self, ctype, name, rows):
        _, count = self.array(ctype, name, rows)
        self.lines.append(f"enum {{ {name}_COUNT = {count} }};")

    def modifiers(self, name, found):
        return self.array("ContentModifier", name, [c_row(*item) for item in found])

    def params(self, name, row, prefix):
        """Scalar numeric tuning fields of a serialized ability object."""
        found = [
            (path[len(prefix) + 1 :], float(value))
            for path, value in row.items()
            if path.startswith(f"{prefix}.") and "." not in path[len(prefix) + 1 :] and isinstance(value, bool | int | float)
        ]
        return self.array("ContentParam", name, [c_row(*item) for item in sorted(found)])

    def names(self, name, values):
        return self.array("char *const", name, [c_value(value) for value in values])

    def render(self):
        return "\n".join(self.lines) + "\n"


def with_refs(values, *refs):
    """Join plain values with (pointer, count) pairs, which are emitted unquoted."""
    parts = [c_value(value) for value in values]
    for pointer, count in refs:
        parts += [pointer, str(count)]
    return "{" + ", ".join(parts) + "}"


def add_characters(header, rows):
    header.struct(
        "ContentCharacter",
        "const char *id, *passive, *quest; int price; bool enabled; "
        "const ContentModifier *modifiers; unsigned modifier_count; const ContentParam *params; unsigned param_count;",
    )
    table = []
    for key, row in sorted(rows.items()):
        mods = header.modifiers(f"content_{key}_modifiers", modifier_list(f"character {key}", row, "statModifiers"))
        params = header.params(f"content_{key}_passive", row, "passive.dummyPassive")
        values = (
            key,
            row["passive.ePassive"],
            row.get("achievementRequirement.internalName"),
            int(row["price"]),
            bool(row["isEnabled"]),
        )
        table.append(with_refs(values, mods, params))
    header.table("ContentCharacter", "CONTENT_CHARACTERS", table)


def add_weapons(header, rows):
    header.struct(
        "ContentWeapon",
        "const char *id, *quest, *element; int price; bool enabled; "
        "float damage, knockback, crit_chance, proc_coefficient, attack_duration, max_duration, end_cooldown, burst_time, "
        "min_burst_interval, projectile_speed, spawn_range, effect_duration, max_size; "
        "int projectiles, bounces; bool can_bounce, can_multi_hit, is_aura, only_near_enemies; "
        "const ContentModifier *base_stats; unsigned base_stat_count; const ContentModifier *upgrades; unsigned upgrade_count;",
    )
    floats = [
        "damage",
        "knockback",
        "critChance",
        "procCoefficient",
        "attackDuration",
        "maxDuration",
        "endCooldown",
        "burstTime",
        "minBurstInterval",
        "projectileSpeed",
        "spawnProjectileRange",
        "effectDuration",
        "maxSizeMultiplier",
    ]
    table = []
    for key, row in sorted(rows.items()):
        base = [
            found
            for path, value in row.items()
            if (match := re.fullmatch(r"baseStats\[(.+)\]", path))
            and (found := modifier(f"weapon {key}", match[1], "Flat", value))
        ]
        base_ref = header.modifiers(f"content_{key}_base_stats", sorted(base))
        found = modifier_list(f"weapon {key}", row, "upgradeData.upgradeModifiers")
        upgrade_ref = header.modifiers(f"content_{key}_upgrades", found)
        values = [key, row.get("AchievementRequirement.internalName"), row["element"], int(row["price"]), bool(row["isEnabled"])]
        values += [float(row[name]) for name in floats]
        values += [int(row["projectiles"]), int(row["projectileBounces"])]
        values += [bool(row[name]) for name in ("canBounce", "canMultiHit", "isAura", "onlySpawnWhenCloseEnemies")]
        table.append(with_refs(values, base_ref, upgrade_ref))
    header.table("ContentWeapon", "CONTENT_WEAPONS", table)


def add_tomes(header, rows):
    header.struct(
        "ContentTome",
        "const char *id, *quest; int price; bool enabled; const ContentModifier *modifiers; unsigned modifier_count;",
    )
    table = []
    for key, row in sorted(rows.items()):
        mods = header.modifiers(f"content_{key}_tome", modifier_at(f"tome {key}", row, "statModifier"))
        values = (key, row.get("AchievementRequirement.internalName"), int(row["price"]), bool(row["isEnabled"]))
        table.append(with_refs(values, mods))
    header.table("ContentTome", "CONTENT_TOMES", table)


def add_enemies(header, rows):
    header.struct(
        "ContentEnemy",
        "const char *id; int hp, damage; float speed, credit_cost, spawn_after; int maps, min_stage, xp, shield; "
        "float knockback_resistance, renderer_scale;",
    )
    table = []
    for key, row in sorted(rows.items()):
        maps = row["maps"] if isinstance(row["maps"], int) else MAP_FLAGS.get(row["maps"])
        if maps is None:
            raise ValueError(f"enemy {key} has unknown map {row['maps']}")
        table.append(
            c_row(
                key,
                int(row["hp"]),
                int(row["damage"]),
                float(row["speed"]),
                float(row["creditCost"]),
                float(row["canSpawnAfterTime"]),
                maps,
                int(row["minStage"]),
                int(row["xp"]),
                int(row["shield"]),
                float(row["knockbackResistance"]),
                float(row["rendererScale"]),
            )
        )
    header.table("ContentEnemy", "CONTENT_ENEMIES", table)


def add_items(header, rows):
    header.struct(
        "ContentItem",
        "const char *id, *rarity, *quest; int price; bool enabled, in_pool; int max_amount, max_amount_per_run, "
        "tick_priority; const ContentParam *params; unsigned param_count;",
    )
    table = []
    for key, row in sorted(rows.items()):
        params = header.params(f"content_{key}_item", row, "dummyItem")
        values = (
            key,
            row["rarity"],
            row.get("unlockRequirement.internalName"),
            int(row["price"]),
            bool(row["isEnabled"]),
            bool(row["inItemPool"]),
            int(row["maxAmount"]),
            int(row["maxAmountPerRun"]),
            int(row["itemTickPriority"]),
        )
        table.append(with_refs(values, params))
    header.table("ContentItem", "CONTENT_ITEMS", table)


def add_shop(header, rows):
    header.struct(
        "ContentShopItem",
        "const char *id, *quest; int price, linear_increase; float exponential_multiplier; int max_level; float value; "
        "int sorting_order; bool can_refund, enabled;",
    )
    table = [
        c_row(
            key,
            row.get("unlockRequirement.internalName"),
            int(row["price"]),
            int(row["linearIncrease"]),
            float(row["exponentialMultiplier"]),
            int(row["maxLevel"]),
            float(row["value"]),
            int(row["sortingOrder"]),
            bool(row["canRefund"]),
            bool(row["isEnabled"]),
        )
        for key, row in sorted(rows.items())
    ]
    header.table("ContentShopItem", "CONTENT_SHOP", table)


def add_encounters(header, rows):
    header.struct(
        "ContentEncounterEffect",
        "const char *encounter; int offer; const char *rarity, *effect; float value, duration; "
        "bool positive, permanent; const ContentModifier *modifiers; unsigned modifier_count;",
    )
    table = []
    for key, row in sorted(rows.items()):
        for offer, offer_path in enumerate(entries(row, "offers")):
            for index, path in enumerate(entries(row, f"{offer_path}.effects")):
                found = modifier_at(f"encounter {key}", row, f"{path}.statModifier")
                mods = header.modifiers(f"content_{key}_{offer}_{index}", found)
                values = (
                    key,
                    offer,
                    row[f"{offer_path}.rarity"],
                    row[f"{path}.effectType"],
                    float(row[f"{path}.value"]),
                    float(row[f"{path}.duration"]),
                    bool(row[f"{path}.isPositiveEffect"]),
                    bool(row[f"{path}.permanent"]),
                )
                table.append(with_refs(values, mods))
    header.table("ContentEncounterEffect", "CONTENT_ENCOUNTER_EFFECTS", table)


def add_stages(header, maps):
    header.struct(
        "ContentStage",
        "const char *map; int stage, seconds; const char *const *start_enemies; unsigned start_enemy_count; "
        "const char *const *minibosses; unsigned miniboss_count;",
    )
    header.struct(
        "ContentEvent",
        "const char *map; int stage; const char *type; float minute, duration; const char *const *enemies; unsigned enemy_count;",
    )
    stage_table, event_table = [], []
    for map_key, number, row, timeline in stages(maps):
        name = f"content_{map_key}_{number}"
        start = header.names(f"{name}_start", strings(row, f"{timeline}.startEnemies"))
        minibosses = header.names(f"{name}_minibosses", strings(row, f"{timeline}.minibosses"))
        stage_table.append(with_refs((map_key, number, round(row[f"{timeline}.stageTime"])), start, minibosses))
        for index, path in enumerate(entries(row, f"{timeline}.events")):
            enemies = header.names(f"{name}_event_{index}", strings(row, f"{path}.enemies"))
            values = (
                map_key,
                number,
                row[f"{path}.eTimelineEvent"],
                float(row[f"{path}.timeMinutes"]),
                float(row[f"{path}.duration"]),
            )
            event_table.append(with_refs(values, enemies))
    header.table("ContentStage", "CONTENT_STAGES", stage_table)
    header.table("ContentEvent", "CONTENT_EVENTS", event_table)


REWARD_TABLES = {"Character": "Characters", "Weapon": "Weapons", "Tome": "Tomes", "Item": "Items", "Map": "Maps", "Shop upgrade": "ShopItems"}
# Rewards whose text-table key is not their ID.
REWARD_KEYS = {
    "SirChadwell": "CHADWELL",
    "SoulHarvester": "SouldHarvester",
    "Rockets": "SLUTTYROCKET",
    "Weapons": "WEAPON_SLOTS",
    "Tomes": "TOME_SLOTS",
}


def reward_name(kind, reward, localization):
    """The game's display name for a reward, or its ID split into words."""
    stem = REWARD_KEYS.get(reward, reward)
    if kind in ("Tome", "Map"):
        stem = f"{kind}_{stem}"
    wanted = f"{stem}_name".replace("_", "").lower()
    for table, texts in sorted(localization.items()):
        if table.startswith(REWARD_TABLES.get(kind, kind)):
            for key, text in texts.items():
                if key.replace("_", "").lower() == wanted:
                    return re.sub(r"\{(\w+)\}", lambda match: match[1].title(), text)
    return re.sub("(?<=[a-z])(?=[A-Z])", " ", reward)


def quest_text(row):
    """The quest description with its placeholders filled in."""
    text = row["desc"]
    if text is None:
        return None
    for placeholder, name in [*row.get("keys", []), ("value", str(int(row["target"])))]:
        text = text.replace(f"{{{placeholder}}}", name)
    return text


def add_quests(header, quests, localization):
    header.struct(
        "ContentQuest",
        "const char *id, *stat, *description, *reward_kind, *reward, *reward_name; int type, difficulty, target; "
        "float target_float; "
        "const char *target_string; bool use_iterations; int iteration, sorting_order; bool enabled, hidden;",
    )
    table = []
    for key, row in sorted(quests.items()):
        kind, reward = row["reward"] or (None, None)
        table.append(
            c_row(
                key,
                row["stat"],
                quest_text(row),
                kind,
                reward,
                reward and reward_name(kind, reward, localization),
                int(row["type"]),
                int(row["difficulty"]),
                int(row["target"]),
                float(row["targetF"]),
                row["targetS"],
                bool(row["useIter"]),
                int(row["iter"]),
                int(row["sort"]),
                bool(row["enabled"]),
                bool(row["hidden"]),
            )
        )
    header.table("ContentQuest", "CONTENT_QUESTS", table)


def data_header(catalog):
    """Typed rows for every table, including the ones nothing plays yet."""
    rows = catalog["catalog"]
    for table in rows.values():
        for key in table:
            identifier(key)
    header = DataHeader()
    add_characters(header, rows["characters"])
    add_weapons(header, rows["weapons"])
    add_tomes(header, rows["tomes"])
    add_enemies(header, rows["enemies"])
    add_items(header, rows["items"])
    add_shop(header, rows["shop"])
    add_encounters(header, rows["encounters"])
    add_stages(header, rows["maps"])
    add_quests(header, catalog["quests"], catalog.get("localization", {}))
    return header.render()
