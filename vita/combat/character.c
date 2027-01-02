#include "character.h"

#ifdef COMBAT_OFFLINE
#include "content_tables.h"
#endif

enum { BASE_MAX_HEALTH = 100 };

const CombatCharacter COMBAT_TONY_MCZOOM = {
    .name = "Tony McZoom",
    .max_health_flat = CATALOG_OR(CONTENT_CHARACTER_TonyMcZoom_MAX_HEALTH_FLAT, -30),
    .shield = CATALOG_OR(CONTENT_CHARACTER_TonyMcZoom_SHIELD, 10),
    .move_speed_addition = CATALOG_OR(CONTENT_CHARACTER_TonyMcZoom_MOVE_SPEED_ADDITION, 0.3f),
    .pickup_range = CATALOG_OR(CONTENT_CHARACTER_TonyMcZoom_PICKUP_RANGE, 3),
    .jump_height = CATALOG_OR(CONTENT_CHARACTER_TonyMcZoom_JUMP_HEIGHT, 3),
    .fall_damage_reduction = CATALOG_OR(CONTENT_CHARACTER_TonyMcZoom_FALL_DAMAGE_REDUCTION, 1),
    .weapon = {
        .name = "Wireless Dagger",
        .kind = WEAPON_DAGGER,
        .damage = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_DAMAGE, 9),
        .knockback = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_KNOCKBACK, 0.4f),
        .attack_duration = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_ATTACK_DURATION, 2.5f),
        .max_duration = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_MAX_DURATION, 8),
        .projectile_speed = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_PROJECTILE_SPEED, 0.75f),
        .end_cooldown = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_END_COOLDOWN, 0.5f),
        .burst_time = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_BURST_TIME, 1.1f),
        .min_burst_interval = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_MIN_BURST_INTERVAL, 0.02f),
        .spawn_range = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_SPAWN_RANGE, 40),
        .crit_chance = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_CRIT_CHANCE, 0),
        .proc_coefficient = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_PROC_COEFFICIENT, 0.9f),
        .max_size = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_MAX_SIZE, 3.5f),
        .size_multiplier = 1,
        .projectiles = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_PROJECTILES, 1),
        .bounces = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_BOUNCES, 1),
        .can_bounce = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_CAN_BOUNCE, true),
        .only_when_enemies_close = CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_ONLY_NEAR_ENEMIES, true),
    },
};

#ifdef COMBAT_OFFLINE
const CombatCharacter COMBAT_SIR_OOFIE = {
    .name = "Sir Oofie",
    .max_health_flat = CONTENT_CHARACTER_SirOofie_MAX_HEALTH_FLAT,
    .shield = CONTENT_CHARACTER_SirOofie_SHIELD,
    .move_speed_addition = CONTENT_CHARACTER_SirOofie_MOVE_SPEED_ADDITION,
    .pickup_range = CONTENT_CHARACTER_SirOofie_PICKUP_RANGE,
    .luck = CONTENT_CHARACTER_SirOofie_LUCK,
    .evasion = CONTENT_CHARACTER_SirOofie_EVASION,
    .jump_height = CONTENT_CHARACTER_SirOofie_JUMP_HEIGHT,
    .fall_damage_reduction = CONTENT_CHARACTER_SirOofie_FALL_DAMAGE_REDUCTION,
    .armor = CONTENT_CHARACTER_SirOofie_ARMOR,
    .armor_per_level = CONTENT_CHARACTER_SirOofie_PASSIVE_ARMOR_PER_LEVEL,
    .health_regen = CONTENT_CHARACTER_SirOofie_HEALTH_REGEN,
    .lifesteal = CONTENT_CHARACTER_SirOofie_LIFESTEAL,
    .weapon = {
        .name = "Sword",
        .kind = WEAPON_SWORD,
        .damage = CONTENT_WEAPON_Sword_DAMAGE,
        .knockback = CONTENT_WEAPON_Sword_KNOCKBACK,
        .crit_chance = CONTENT_WEAPON_Sword_CRIT_CHANCE,
        .proc_coefficient = CONTENT_WEAPON_Sword_PROC_COEFFICIENT,
        .max_size = CONTENT_WEAPON_Sword_MAX_SIZE,
        .size_multiplier = 1,
        .attack_duration = CONTENT_WEAPON_Sword_ATTACK_DURATION,
        .max_duration = CONTENT_WEAPON_Sword_MAX_DURATION,
        .end_cooldown = CONTENT_WEAPON_Sword_END_COOLDOWN,
        .burst_time = CONTENT_WEAPON_Sword_BURST_TIME,
        .min_burst_interval = CONTENT_WEAPON_Sword_MIN_BURST_INTERVAL,
        .projectiles = CONTENT_WEAPON_Sword_PROJECTILES,
        .bounces = CONTENT_WEAPON_Sword_BOUNCES,
        .can_bounce = CONTENT_WEAPON_Sword_CAN_BOUNCE,
        .only_when_enemies_close = CONTENT_WEAPON_Sword_ONLY_NEAR_ENEMIES,
    },
};

const CombatCharacter COMBAT_FOX = {
    .name = "Fox",
    .max_health_flat = CONTENT_CHARACTER_Fox_MAX_HEALTH_FLAT,
    .shield = CONTENT_CHARACTER_Fox_SHIELD,
    .move_speed_addition = CONTENT_CHARACTER_Fox_MOVE_SPEED_ADDITION,
    .pickup_range = CONTENT_CHARACTER_Fox_PICKUP_RANGE,
    .luck = CONTENT_CHARACTER_Fox_LUCK,
    .evasion = CONTENT_CHARACTER_Fox_EVASION,
    .jump_height = CONTENT_CHARACTER_Fox_JUMP_HEIGHT,
    .fall_damage_reduction = CONTENT_CHARACTER_Fox_FALL_DAMAGE_REDUCTION,
    .armor = CONTENT_CHARACTER_Fox_ARMOR,
    .luck_per_level = CONTENT_CHARACTER_Fox_PASSIVE_LUCK_PER_LEVEL,
    .health_regen = CONTENT_CHARACTER_Fox_HEALTH_REGEN,
    .lifesteal = CONTENT_CHARACTER_Fox_LIFESTEAL,
    .weapon = {
        .name = "Firestaff",
        .kind = WEAPON_FIRESTAFF,
        .damage = CONTENT_WEAPON_FireStaff_DAMAGE,
        .knockback = CONTENT_WEAPON_FireStaff_KNOCKBACK,
        .crit_chance = CONTENT_WEAPON_FireStaff_CRIT_CHANCE,
        .proc_coefficient = CONTENT_WEAPON_FireStaff_PROC_COEFFICIENT,
        .max_size = CONTENT_WEAPON_FireStaff_MAX_SIZE,
        .size_multiplier = 0.15f,
        .attack_duration = CONTENT_WEAPON_FireStaff_ATTACK_DURATION,
        .max_duration = CONTENT_WEAPON_FireStaff_MAX_DURATION,
        .projectile_speed = CONTENT_WEAPON_FireStaff_PROJECTILE_SPEED,
        .end_cooldown = CONTENT_WEAPON_FireStaff_END_COOLDOWN,
        .burst_time = CONTENT_WEAPON_FireStaff_BURST_TIME,
        .min_burst_interval = CONTENT_WEAPON_FireStaff_MIN_BURST_INTERVAL,
        .spawn_range = CONTENT_WEAPON_FireStaff_SPAWN_RANGE,
        .projectiles = CONTENT_WEAPON_FireStaff_PROJECTILES,
        .bounces = CONTENT_WEAPON_FireStaff_BOUNCES,
        .can_bounce = CONTENT_WEAPON_FireStaff_CAN_BOUNCE,
        .only_when_enemies_close = CONTENT_WEAPON_FireStaff_ONLY_NEAR_ENEMIES,
    },
};

const CombatCharacter COMBAT_CL4NK = {
    .name = "CL4NK",
    .max_health_flat = CONTENT_CHARACTER_Cl4nk_MAX_HEALTH_FLAT,
    .shield = CONTENT_CHARACTER_Cl4nk_SHIELD,
    .move_speed_addition = CONTENT_CHARACTER_Cl4nk_MOVE_SPEED_ADDITION,
    .pickup_range = CONTENT_CHARACTER_Cl4nk_PICKUP_RANGE,
    .jump_height = CONTENT_CHARACTER_Cl4nk_JUMP_HEIGHT,
    .fall_damage_reduction = CONTENT_CHARACTER_Cl4nk_FALL_DAMAGE_REDUCTION,
    .armor = CONTENT_CHARACTER_Cl4nk_ARMOR,
    .crit_chance_per_level = CONTENT_CHARACTER_Cl4nk_PASSIVE_CRIT_CHANCE_PER_LEVEL,
    .health_regen = CONTENT_CHARACTER_Cl4nk_HEALTH_REGEN,
    .lifesteal = CONTENT_CHARACTER_Cl4nk_LIFESTEAL,
    .weapon = {
        .name = "Revolver",
        .kind = WEAPON_REVOLVER,
        .damage = CONTENT_WEAPON_Revolver_DAMAGE,
        .knockback = CONTENT_WEAPON_Revolver_KNOCKBACK,
        .crit_chance = CONTENT_WEAPON_Revolver_CRIT_CHANCE,
        .proc_coefficient = CONTENT_WEAPON_Revolver_PROC_COEFFICIENT,
        .max_size = CONTENT_WEAPON_Revolver_MAX_SIZE,
        .size_multiplier = 1,
        .attack_duration = CONTENT_WEAPON_Revolver_ATTACK_DURATION,
        .max_duration = CONTENT_WEAPON_Revolver_MAX_DURATION,
        .projectile_speed = CONTENT_WEAPON_Revolver_PROJECTILE_SPEED,
        .end_cooldown = CONTENT_WEAPON_Revolver_END_COOLDOWN,
        .burst_time = CONTENT_WEAPON_Revolver_BURST_TIME,
        .min_burst_interval = CONTENT_WEAPON_Revolver_MIN_BURST_INTERVAL,
        .spawn_range = CONTENT_WEAPON_Revolver_SPAWN_RANGE,
        .projectiles = CONTENT_WEAPON_Revolver_PROJECTILES,
        .bounces = CONTENT_WEAPON_Revolver_BOUNCES,
        .can_bounce = CONTENT_WEAPON_Revolver_CAN_BOUNCE,
        .only_when_enemies_close = CONTENT_WEAPON_Revolver_ONLY_NEAR_ENEMIES,
    },
};

// Weapons no playable character starts with; every attack prefab has projectileSizeMultiplier 1.
static const CombatWeapon AXE = {
    .name = "Axe",
    .kind = WEAPON_AXE,
    .size_multiplier = 1,
    .damage = CONTENT_WEAPON_Axe_DAMAGE,
    .knockback = CONTENT_WEAPON_Axe_KNOCKBACK,
    .crit_chance = CONTENT_WEAPON_Axe_CRIT_CHANCE,
    .proc_coefficient = CONTENT_WEAPON_Axe_PROC_COEFFICIENT,
    .max_size = CONTENT_WEAPON_Axe_MAX_SIZE,
    .attack_duration = CONTENT_WEAPON_Axe_ATTACK_DURATION,
    .max_duration = CONTENT_WEAPON_Axe_MAX_DURATION,
    .projectile_speed = CONTENT_WEAPON_Axe_PROJECTILE_SPEED,
    .end_cooldown = CONTENT_WEAPON_Axe_END_COOLDOWN,
    .burst_time = CONTENT_WEAPON_Axe_BURST_TIME,
    .min_burst_interval = CONTENT_WEAPON_Axe_MIN_BURST_INTERVAL,
    .spawn_range = CONTENT_WEAPON_Axe_SPAWN_RANGE,
    .projectiles = CONTENT_WEAPON_Axe_PROJECTILES,
    .bounces = CONTENT_WEAPON_Axe_BOUNCES,
    .can_bounce = CONTENT_WEAPON_Axe_CAN_BOUNCE,
    .only_when_enemies_close = CONTENT_WEAPON_Axe_ONLY_NEAR_ENEMIES,
};

static const CombatWeapon BONE = {
    .name = "Bone",
    .kind = WEAPON_BONE,
    .size_multiplier = 1,
    .damage = CONTENT_WEAPON_Bone_DAMAGE,
    .knockback = CONTENT_WEAPON_Bone_KNOCKBACK,
    .crit_chance = CONTENT_WEAPON_Bone_CRIT_CHANCE,
    .proc_coefficient = CONTENT_WEAPON_Bone_PROC_COEFFICIENT,
    .max_size = CONTENT_WEAPON_Bone_MAX_SIZE,
    .attack_duration = CONTENT_WEAPON_Bone_ATTACK_DURATION,
    .max_duration = CONTENT_WEAPON_Bone_MAX_DURATION,
    .projectile_speed = CONTENT_WEAPON_Bone_PROJECTILE_SPEED,
    .end_cooldown = CONTENT_WEAPON_Bone_END_COOLDOWN,
    .burst_time = CONTENT_WEAPON_Bone_BURST_TIME,
    .min_burst_interval = CONTENT_WEAPON_Bone_MIN_BURST_INTERVAL,
    .spawn_range = CONTENT_WEAPON_Bone_SPAWN_RANGE,
    .projectiles = CONTENT_WEAPON_Bone_PROJECTILES,
    .bounces = CONTENT_WEAPON_Bone_BOUNCES,
    .can_bounce = CONTENT_WEAPON_Bone_CAN_BOUNCE,
    .only_when_enemies_close = CONTENT_WEAPON_Bone_ONLY_NEAR_ENEMIES,
};

static const CombatWeapon BOW = {
    .name = "Bow",
    .kind = WEAPON_BOW,
    .size_multiplier = 1,
    .damage = CONTENT_WEAPON_Bow_DAMAGE,
    .knockback = CONTENT_WEAPON_Bow_KNOCKBACK,
    .crit_chance = CONTENT_WEAPON_Bow_CRIT_CHANCE,
    .proc_coefficient = CONTENT_WEAPON_Bow_PROC_COEFFICIENT,
    .max_size = CONTENT_WEAPON_Bow_MAX_SIZE,
    .attack_duration = CONTENT_WEAPON_Bow_ATTACK_DURATION,
    .max_duration = CONTENT_WEAPON_Bow_MAX_DURATION,
    .projectile_speed = CONTENT_WEAPON_Bow_PROJECTILE_SPEED,
    .end_cooldown = CONTENT_WEAPON_Bow_END_COOLDOWN,
    .burst_time = CONTENT_WEAPON_Bow_BURST_TIME,
    .min_burst_interval = CONTENT_WEAPON_Bow_MIN_BURST_INTERVAL,
    .spawn_range = CONTENT_WEAPON_Bow_SPAWN_RANGE,
    .projectiles = CONTENT_WEAPON_Bow_PROJECTILES,
    .bounces = CONTENT_WEAPON_Bow_BOUNCES,
    .can_bounce = CONTENT_WEAPON_Bow_CAN_BOUNCE,
    .only_when_enemies_close = CONTENT_WEAPON_Bow_ONLY_NEAR_ENEMIES,
};

static const CombatWeapon SHOTGUN = {
    .name = "Shotgun",
    .kind = WEAPON_SHOTGUN,
    .size_multiplier = 1,
    .damage = CONTENT_WEAPON_Shotgun_DAMAGE,
    .knockback = CONTENT_WEAPON_Shotgun_KNOCKBACK,
    .crit_chance = CONTENT_WEAPON_Shotgun_CRIT_CHANCE,
    .proc_coefficient = CONTENT_WEAPON_Shotgun_PROC_COEFFICIENT,
    .max_size = CONTENT_WEAPON_Shotgun_MAX_SIZE,
    .attack_duration = CONTENT_WEAPON_Shotgun_ATTACK_DURATION,
    .max_duration = CONTENT_WEAPON_Shotgun_MAX_DURATION,
    .projectile_speed = CONTENT_WEAPON_Shotgun_PROJECTILE_SPEED,
    .end_cooldown = CONTENT_WEAPON_Shotgun_END_COOLDOWN,
    .burst_time = CONTENT_WEAPON_Shotgun_BURST_TIME,
    .min_burst_interval = CONTENT_WEAPON_Shotgun_MIN_BURST_INTERVAL,
    .spawn_range = CONTENT_WEAPON_Shotgun_SPAWN_RANGE,
    .projectiles = CONTENT_WEAPON_Shotgun_PROJECTILES,
    .bounces = CONTENT_WEAPON_Shotgun_BOUNCES,
    .can_bounce = CONTENT_WEAPON_Shotgun_CAN_BOUNCE,
    .only_when_enemies_close = CONTENT_WEAPON_Shotgun_ONLY_NEAR_ENEMIES,
};

const CombatCharacter *const COMBAT_CHARACTERS[COMBAT_CHARACTER_COUNT] = {
    [COMBAT_CHARACTER_OOFIE] = &COMBAT_SIR_OOFIE,
    [COMBAT_CHARACTER_FOX] = &COMBAT_FOX,
    [COMBAT_CHARACTER_CL4NK] = &COMBAT_CL4NK,
};
#endif

const CombatWeapon *combat_weapon(WeaponKind kind)
{
#ifdef COMBAT_OFFLINE
    static const CombatWeapon *const WEAPONS[WEAPON_COUNT] = {
        [WEAPON_DAGGER] = &COMBAT_TONY_MCZOOM.weapon, [WEAPON_SWORD] = &COMBAT_SIR_OOFIE.weapon,
        [WEAPON_FIRESTAFF] = &COMBAT_FOX.weapon,      [WEAPON_REVOLVER] = &COMBAT_CL4NK.weapon,
        [WEAPON_AXE] = &AXE, [WEAPON_BONE] = &BONE, [WEAPON_BOW] = &BOW, [WEAPON_SHOTGUN] = &SHOTGUN,
    };
    return WEAPONS[kind];
#else
    (void)kind;
    return &COMBAT_TONY_MCZOOM.weapon;
#endif
}

unsigned combat_character_health(const CombatCharacter *character)
{
    return (unsigned)(BASE_MAX_HEALTH + character->max_health_flat);
}

float combat_character_speed_scale(const CombatCharacter *character)
{
    return 1 + character->move_speed_addition;
}
