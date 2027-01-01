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

static void sir_oofie_starts_with_the_armor_of_the_table(void)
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
        assert(upgrades_stat(&state, &COMBAT_SIR_OOFIE, (UpgradeStat)CONTENT_STAT_Armor) > 0.16f);
        return;
    }
    assert(!"no Sir Oofie row");
}

// Level-ups of a held weapon offer exactly the stats its catalog row lists.
static void each_weapon_offers_the_upgrades_of_its_table(void)
{
    static const struct {
        const char *id;
        UpgradeId upgrade;
    } held[] = {{"Revolver", UPGRADE_REVOLVER}, {"Axe", UPGRADE_AXE}, {"Bone", UPGRADE_BONE},
                {"Bow", UPGRADE_BOW}, {"Shotgun", UPGRADE_SHOTGUN}};
    for (unsigned w = 0; w < sizeof held / sizeof *held; ++w) {
        uint64_t listed = 0, seen = 0;
        for (unsigned i = 0; i < CONTENT_WEAPONS_COUNT; ++i)
            for (unsigned m = 0; !strcmp(CONTENT_WEAPONS[i].id, held[w].id) && m < CONTENT_WEAPONS[i].upgrade_count; ++m)
                listed |= UINT64_C(1) << CONTENT_WEAPONS[i].upgrades[m].stat;
        UpgradeState state;
        upgrades_init(&state);
        state.level[UPGRADE_WIRELESS_DAGGER] = 0;
        state.level[held[w].upgrade] = 1;
        for (uint32_t seed = 1; seed < 2000; ++seed) {
            UpgradeRng rng = {seed};
            UpgradeOffer offers[UPGRADE_OFFERS];
            const unsigned count = upgrades_roll(&state, &rng, 0, offers);
            for (unsigned i = 0; i < count; ++i)
                for (unsigned m = 0; offers[i].id == held[w].upgrade && m < offers[i].modifier_count; ++m)
                    seen |= UINT64_C(1) << offers[i].modifiers[m].stat;
        }
        assert(listed && seen == listed);
    }
}

int main(void)
{
    revolver_table_has_all_six_upgrades();
    sir_oofie_starts_with_the_armor_of_the_table();
    each_weapon_offers_the_upgrades_of_its_table();
}
