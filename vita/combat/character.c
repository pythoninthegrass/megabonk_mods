#include "character.h"

#ifdef COMBAT_OFFLINE
#include "content_tables.h"
#endif

enum { BASE_MAX_HEALTH = 100 };

const CombatCharacter COMBAT_TONY_MCZOOM = {
    .name = "Tony McZoom",
    .max_health_flat = -30,
    .shield = 10,
    .move_speed_addition = 0.3f,
    .pickup_range = 3,
    .jump_height = 3,
    .fall_damage_reduction = 1,
    .weapon = {
        .name = "Wireless Dagger",
        .damage = 9,
        .knockback = 0.4f,
        .attack_duration = 2.5f,
        .max_duration = 8,
        .projectile_speed = 0.75f,
        .end_cooldown = 0.5f,
        .burst_time = 1.1f,
        .min_burst_interval = 0.02f,
        .spawn_range = 40,
        .projectiles = 1,
        .bounces = 1,
        .can_bounce = true,
        .only_when_enemies_close = true,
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
    .weapon = {
        .name = "Sword",
        .damage = CONTENT_WEAPON_Sword_DAMAGE,
        .knockback = CONTENT_WEAPON_Sword_KNOCKBACK,
        .attack_duration = CONTENT_WEAPON_Sword_ATTACK_DURATION,
        .max_duration = CONTENT_WEAPON_Sword_MAX_DURATION,
        .end_cooldown = CONTENT_WEAPON_Sword_END_COOLDOWN,
        .burst_time = CONTENT_WEAPON_Sword_BURST_TIME,
        .min_burst_interval = CONTENT_WEAPON_Sword_MIN_BURST_INTERVAL,
        .projectiles = CONTENT_WEAPON_Sword_PROJECTILES,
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
    .weapon = {
        .name = "Firestaff",
        .damage = CONTENT_WEAPON_FireStaff_DAMAGE,
        .knockback = CONTENT_WEAPON_FireStaff_KNOCKBACK,
        .attack_duration = CONTENT_WEAPON_FireStaff_ATTACK_DURATION,
        .max_duration = CONTENT_WEAPON_FireStaff_MAX_DURATION,
        .projectile_speed = CONTENT_WEAPON_FireStaff_PROJECTILE_SPEED,
        .end_cooldown = CONTENT_WEAPON_FireStaff_END_COOLDOWN,
        .burst_time = CONTENT_WEAPON_FireStaff_BURST_TIME,
        .min_burst_interval = CONTENT_WEAPON_FireStaff_MIN_BURST_INTERVAL,
        .spawn_range = CONTENT_WEAPON_FireStaff_SPAWN_RANGE,
        .projectiles = CONTENT_WEAPON_FireStaff_PROJECTILES,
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
    .weapon = {
        .name = "Revolver",
        .damage = CONTENT_WEAPON_Revolver_DAMAGE,
        .knockback = CONTENT_WEAPON_Revolver_KNOCKBACK,
        .attack_duration = CONTENT_WEAPON_Revolver_ATTACK_DURATION,
        .max_duration = CONTENT_WEAPON_Revolver_MAX_DURATION,
        .projectile_speed = CONTENT_WEAPON_Revolver_PROJECTILE_SPEED,
        .end_cooldown = CONTENT_WEAPON_Revolver_END_COOLDOWN,
        .burst_time = CONTENT_WEAPON_Revolver_BURST_TIME,
        .min_burst_interval = CONTENT_WEAPON_Revolver_MIN_BURST_INTERVAL,
        .spawn_range = CONTENT_WEAPON_Revolver_SPAWN_RANGE,
        .projectiles = CONTENT_WEAPON_Revolver_PROJECTILES,
        .can_bounce = true,
        .only_when_enemies_close = true,
    },
};

const CombatCharacter *const COMBAT_CHARACTERS[COMBAT_CHARACTER_COUNT] = {
    [COMBAT_CHARACTER_OOFIE] = &COMBAT_SIR_OOFIE,
    [COMBAT_CHARACTER_FOX] = &COMBAT_FOX,
    [COMBAT_CHARACTER_CL4NK] = &COMBAT_CL4NK,
};
#endif

unsigned combat_character_health(const CombatCharacter *character)
{
    return (unsigned)(BASE_MAX_HEALTH + character->max_health_flat);
}

float combat_character_speed_scale(const CombatCharacter *character)
{
    return 1 + character->move_speed_addition;
}
