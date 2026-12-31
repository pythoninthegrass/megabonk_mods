#include "content_tables.h"
#include "combat.h"

#include <assert.h>
#include <math.h>
#include <string.h>

static void fox_comes_from_catalog(void)
{
    const CombatWeapon *staff = &COMBAT_FOX.weapon;
    assert(COMBAT_FOX.luck == CONTENT_CHARACTER_Fox_LUCK && COMBAT_FOX.evasion == CONTENT_CHARACTER_Fox_EVASION);
    assert(COMBAT_FOX.pickup_range == CONTENT_CHARACTER_Fox_PICKUP_RANGE);
    assert(COMBAT_FOX.move_speed_addition == CONTENT_CHARACTER_Fox_MOVE_SPEED_ADDITION);
    assert(staff->damage == CONTENT_WEAPON_FireStaff_DAMAGE && staff->projectile_speed == CONTENT_WEAPON_FireStaff_PROJECTILE_SPEED);
    assert(staff->spawn_range == CONTENT_WEAPON_FireStaff_SPAWN_RANGE && !staff->can_bounce);
}

static void fox_run_uses_firestaff(void)
{
    Combat game = {0};
    combat_start_forest_as(&game, 495261, &COMBAT_FOX);
    assert(game.character == &COMBAT_FOX && strcmp(game.character->weapon.name, "Firestaff") == 0);
    assert(game.upgrades.level[UPGRADE_FIRESTAFF] == 1 && game.upgrades.level[UPGRADE_WIRELESS_DAGGER] == 0);
    assert(fabsf(upgrades_stat(&game.upgrades, game.character, STAT_LUCK) - 0.15f) < 1e-5f);
    assert(fabsf(upgrades_stat(&game.upgrades, game.character, STAT_PICKUP_RANGE) - (5 + CONTENT_CHARACTER_Fox_PICKUP_RANGE)) < 1e-5f);
    assert(!strcmp(upgrade_name(UPGRADE_FIRESTAFF), "Firestaff") && !upgrade_is_tome(UPGRADE_FIRESTAFF));

    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 1;
    game.enemies[0] = (CombatEnemy){{game.player.x + 3.0f, game.player.z}, 100, COMBAT_ENEMY_NORMAL};
    combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.shots[0].ticks_left > 0 && game.weapons[0].cooldown > 0);
    for (unsigned i = 0; i < 120 && game.enemies[0].hp == 100; ++i)
        combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.enemies[0].hp < 100);
}

static void fox_offers_a_weapon_it_lacks_only_as_a_new_one(void)
{
    Combat game = {0};
    combat_start_forest_as(&game, 7, &COMBAT_FOX);
    for (uint32_t seed = 1; seed < 100; ++seed) {
        UpgradeRng rng = {seed};
        UpgradeOffer offers[UPGRADE_OFFERS];
        const unsigned count = upgrades_roll(&game.upgrades, &rng, 0.15f, offers);
        for (unsigned i = 0; i < count; ++i)
            if (offers[i].id == UPGRADE_WIRELESS_DAGGER || offers[i].id == UPGRADE_SWORD)
                assert(offers[i].rarity == RARITY_NEW && !offers[i].modifier_count);
    }
}

int main(void)
{
    fox_comes_from_catalog();
    fox_run_uses_firestaff();
    fox_offers_a_weapon_it_lacks_only_as_a_new_one();
}
