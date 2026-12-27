#include "combat.h"

#include "content_data.h"
#include "content_tables.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#define SAME_STAT(name, catalog) _Static_assert((int)STAT_##name == CONTENT_STAT_##catalog, #name)
SAME_STAT(MAX_HEALTH, MaxHealth);
SAME_STAT(HEALTH_REGEN, HealthRegen);
SAME_STAT(SHIELD, Shield);
SAME_STAT(EVASION, Evasion);
SAME_STAT(SIZE, SizeMultiplier);
SAME_STAT(PROJECTILE_SPEED, ProjectileSpeedMultiplier);
SAME_STAT(DAMAGE, DamageMultiplier);
SAME_STAT(ATTACK_SPEED, AttackSpeed);
SAME_STAT(PROJECTILES, Projectiles);
SAME_STAT(CRIT_CHANCE, CritChance);
SAME_STAT(CRIT_DAMAGE, CritDamage);
SAME_STAT(KNOCKBACK, KnockbackMultiplier);
SAME_STAT(MOVE_SPEED, MoveSpeedMultiplier);
SAME_STAT(PICKUP_RANGE, PickupRange);
SAME_STAT(LUCK, Luck);
SAME_STAT(GOLD, GoldIncreaseMultiplier);
SAME_STAT(PROJECTILE_BOUNCES, ProjectileBounces);
SAME_STAT(SILVER, SilverIncreaseMultiplier);

static void revolver_table_has_all_six_upgrades(void)
{
    static const int stats[] = {CONTENT_STAT_DamageMultiplier, CONTENT_STAT_Projectiles, CONTENT_STAT_CritChance,
        CONTENT_STAT_CritDamage, CONTENT_STAT_ProjectileBounces, CONTENT_STAT_ProjectileSpeedMultiplier};
    for (unsigned i = 0; i < CONTENT_WEAPONS_COUNT; ++i) {
        const ContentWeapon *weapon = &CONTENT_WEAPONS[i];
        if (strcmp(weapon->id, "Revolver"))
            continue;
        assert(weapon->upgrade_count == 6);
        for (unsigned m = 0; m < 6; ++m)
            assert(weapon->upgrades[m].stat == stats[m]);
        return;
    }
    assert(!"no Revolver row");
}

static void sir_oofie_table_has_armor_that_the_preview_does_not_apply(void)
{
    for (unsigned i = 0; i < CONTENT_CHARACTERS_COUNT; ++i) {
        const ContentCharacter *character = &CONTENT_CHARACTERS[i];
        if (strcmp(character->id, "SirOofie"))
            continue;
        bool armor = false;
        for (unsigned m = 0; m < character->modifier_count; ++m)
            armor |= character->modifiers[m].stat == CONTENT_STAT_Armor && character->modifiers[m].value > 0;
        assert(armor);
        UpgradeState state;
        upgrades_init(&state);
        assert(upgrades_stat(&state, &COMBAT_SIR_OOFIE, (UpgradeStat)CONTENT_STAT_Armor) == 0);
        return;
    }
    assert(!"no Sir Oofie row");
}

static void revolver_offers_leave_crit_out(void)
{
    UpgradeState state;
    upgrades_init(&state);
    state.level[UPGRADE_WIRELESS_DAGGER] = 0;
    state.level[UPGRADE_REVOLVER] = 1;
    unsigned seen = 0;
    for (uint32_t seed = 1; seed < 2000; ++seed) {
        UpgradeRng rng = {seed};
        UpgradeOffer offers[UPGRADE_OFFERS];
        const unsigned count = upgrades_roll(&state, &rng, 0, offers);
        for (unsigned i = 0; i < count; ++i) {
            if (offers[i].id != UPGRADE_REVOLVER)
                continue;
            for (unsigned m = 0; m < offers[i].modifier_count; ++m) {
                const UpgradeStat stat = offers[i].modifiers[m].stat;
                assert(stat != STAT_CRIT_CHANCE && stat != STAT_CRIT_DAMAGE);
                seen |= stat == STAT_DAMAGE ? 1u : stat == STAT_PROJECTILES ? 2u
                        : stat == STAT_PROJECTILE_BOUNCES ? 4u : stat == STAT_PROJECTILE_SPEED ? 8u : 16u;
            }
        }
    }
    assert(seen == 15);
}

int main(void)
{
    revolver_table_has_all_six_upgrades();
    sir_oofie_table_has_armor_that_the_preview_does_not_apply();
    revolver_offers_leave_crit_out();
}
