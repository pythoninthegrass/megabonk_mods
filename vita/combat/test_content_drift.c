// Compares the literals of the builds that have no catalog with the generated values.
#include "content_tables.h"
#include "upgrades.c"

#include <assert.h>

static bool same(const UpgradeModifier *literal, UpgradeModifier catalog)
{
    return literal->stat == catalog.stat && literal->type == catalog.type && literal->value == catalog.value;
}

static void tony_matches_the_catalog(void)
{
    const CombatCharacter *tony = &COMBAT_TONY_MCZOOM;
    const CombatWeapon *dagger = &tony->weapon;
#define TONY(field, suffix) assert(tony->field == CONTENT_CHARACTER_TonyMcZoom_##suffix)
#define DAGGER(field, suffix) assert(dagger->field == CONTENT_WEAPON_BluetoothDagger_##suffix)
    TONY(max_health_flat, MAX_HEALTH_FLAT);
    TONY(shield, SHIELD);
    TONY(move_speed_addition, MOVE_SPEED_ADDITION);
    TONY(pickup_range, PICKUP_RANGE);
    TONY(luck, LUCK);
    TONY(evasion, EVASION);
    TONY(jump_height, JUMP_HEIGHT);
    TONY(fall_damage_reduction, FALL_DAMAGE_REDUCTION);
    DAGGER(damage, DAMAGE);
    DAGGER(knockback, KNOCKBACK);
    DAGGER(attack_duration, ATTACK_DURATION);
    DAGGER(max_duration, MAX_DURATION);
    DAGGER(projectile_speed, PROJECTILE_SPEED);
    DAGGER(end_cooldown, END_COOLDOWN);
    DAGGER(burst_time, BURST_TIME);
    DAGGER(min_burst_interval, MIN_BURST_INTERVAL);
    DAGGER(spawn_range, SPAWN_RANGE);
    DAGGER(projectiles, PROJECTILES);
    DAGGER(bounces, BOUNCES);
    DAGGER(can_bounce, CAN_BOUNCE);
    DAGGER(only_when_enemies_close, ONLY_NEAR_ENEMIES);
}

static void dagger_upgrades_match_the_catalog(void)
{
    static const UpgradeModifier catalog[] = {CONTENT_WEAPON_BluetoothDagger_UPGRADES};
    assert(sizeof catalog == sizeof DAGGER_UPGRADES);
    for (unsigned i = 0; i < sizeof catalog / sizeof *catalog; ++i)
        assert(same(&DAGGER_UPGRADES[i], catalog[i]));
}

static void tomes_match_the_catalog(void)
{
#define TOME(id, key) assert(same(&TOMES[id].tome, (UpgradeModifier)CONTENT_TOME_##key##_MODIFIER))
    TOME(UPGRADE_TOME_AGILITY, Agility);
    TOME(UPGRADE_TOME_COOLDOWN, Cooldown);
    TOME(UPGRADE_TOME_DAMAGE, Damage);
    TOME(UPGRADE_TOME_EVASION, Evasion);
    TOME(UPGRADE_TOME_GOLDEN, Golden);
    TOME(UPGRADE_TOME_HEALTH, Health);
    TOME(UPGRADE_TOME_KNOCKBACK, Knockback);
    TOME(UPGRADE_TOME_PRECISION, Precision);
    TOME(UPGRADE_TOME_PROJECTILE_SPEED, ProjectileSpeed);
    TOME(UPGRADE_TOME_REGEN, Regeneration);
    TOME(UPGRADE_TOME_SHIELD, Shield);
    TOME(UPGRADE_TOME_SILVER, Silver);
    TOME(UPGRADE_TOME_SIZE, Size);
    _Static_assert(UPGRADE_COUNT == 14, "a new tome needs a drift check");
}

int main(void)
{
    tony_matches_the_catalog();
    dagger_upgrades_match_the_catalog();
    tomes_match_the_catalog();
}
