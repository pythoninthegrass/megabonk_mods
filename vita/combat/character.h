#ifndef CHARACTER_H
#define CHARACTER_H

#include <stdbool.h>

// The offline preview reads a value from the generated tables; the builds without a catalog use the literal.
#ifdef COMBAT_OFFLINE
#define CATALOG_OR(catalog, ...) catalog
#else
#define CATALOG_OR(catalog, ...) __VA_ARGS__
#endif

typedef enum {
    WEAPON_DAGGER, WEAPON_SWORD, WEAPON_FIRESTAFF, WEAPON_REVOLVER,
    WEAPON_AXE, WEAPON_BONE, WEAPON_BOW, WEAPON_SHOTGUN, WEAPON_COUNT
} WeaponKind;

typedef struct {
    const char *name;
    WeaponKind kind;
    float damage, knockback, crit_chance, proc_coefficient, attack_duration, max_duration, projectile_speed;
    float end_cooldown, burst_time, min_burst_interval, spawn_range;
    // WeaponData.maxSizeMultiplier and the attack prefab's WeaponAttack.projectileSizeMultiplier.
    float max_size, size_multiplier;
    unsigned projectiles, bounces;
    bool can_bounce, only_when_enemies_close;
} CombatWeapon;

typedef struct {
    const char *name;
    int max_health_flat;
    float shield, move_speed_addition, pickup_range, luck, evasion, jump_height, fall_damage_reduction;
    float armor, health_regen, lifesteal;
    // What the passive adds per PC level.
    float armor_per_level, luck_per_level, crit_chance_per_level;
    CombatWeapon weapon;
} CombatCharacter;

extern const CombatCharacter COMBAT_TONY_MCZOOM;
#ifdef COMBAT_OFFLINE
extern const CombatCharacter COMBAT_SIR_OOFIE;
extern const CombatCharacter COMBAT_FOX;
extern const CombatCharacter COMBAT_CL4NK;
enum { COMBAT_CHARACTER_OOFIE, COMBAT_CHARACTER_FOX, COMBAT_CHARACTER_CL4NK, COMBAT_CHARACTER_COUNT };
extern const CombatCharacter *const COMBAT_CHARACTERS[COMBAT_CHARACTER_COUNT];
#endif

// The stats of one weapon whoever holds it; the builds without a catalog only have the Dagger.
const CombatWeapon *combat_weapon(WeaponKind kind);
unsigned combat_character_health(const CombatCharacter *character);
float combat_character_speed_scale(const CombatCharacter *character);

#endif
