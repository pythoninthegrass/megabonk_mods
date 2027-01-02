// Character passives, each PC level times the per-level value, traced to the pinned build.
#include "test_offline_util.h"

#include <math.h>

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-4f;
}

static Combat start(const CombatCharacter *character)
{
    static Combat game;
    combat_start_slice(&game, 495261, character, PROGRESS_MAP_FOREST, 0);
    for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
        game.enemies[slot].hp = 0;
    game.live = 0;
    return game;
}

static float stat(const Combat *game, UpgradeStat which)
{
    return upgrades_stat(&game->upgrades, game->character, which);
}

static void collect(Combat *game, unsigned xp)
{
    for (unsigned i = 0; i < xp; ++i)
        game->drops[i] = (CombatDrop){.position = game->player, .active = true};
    combat_tick(game, (CombatInput){0});
}

// The boss's collect-all pays every drop on the field before the first menu opens.
static void collect_all(Combat *game, unsigned xp)
{
    game->player = game->spawner;
    assert(combat_interact(game));
    for (unsigned i = 0; i < xp; ++i)
        game->drops[i] = (CombatDrop){.position = {game->player.x + 30, game->player.z}, .active = true};
    defeat_slot(game, find_slot(game, COMBAT_ENEMY_BOSS));
}

// A silver tome offer changes no stat the passives touch.
static void take_level(Combat *game)
{
    assert(game->phase == COMBAT_UPGRADE);
    game->offers[0] = (UpgradeOffer){.id = UPGRADE_TOME_SILVER, .modifiers = {{STAT_SILVER, MODIFY_ADDITION, 0.12f}},
                                     .modifier_count = 1};
    game->offer_count = 1;
    assert(combat_choose(game, 0));
}

// PlayerXp.level starts at 0, so no passive bonus before the first level-up.
static void passives_start_at_nothing(void)
{
    Combat game = start(&COMBAT_FOX);
    assert(close_to(stat(&game, STAT_LUCK), 0.15f));
    game = start(&COMBAT_SIR_OOFIE);
    assert(close_to(stat(&game, STAT_ARMOR), 0.15f / 0.9f * 0.999f));
    game = start(&COMBAT_CL4NK);
    assert(close_to(combat_crit_chance(&game), 0.06f));
}

// RngBlessing: 1.5% luck per level, already counted when the level-up menu rolls its offers.
static void rng_blessing_grows_luck(void)
{
    Combat game = start(&COMBAT_FOX);
    collect(&game, 7);
    assert(game.phase == COMBAT_UPGRADE && close_to(stat(&game, STAT_LUCK), 0.165f));
    take_level(&game);
    assert(game.level == 2 && close_to(stat(&game, STAT_LUCK), 0.165f));
    assert(close_to(stat(&game, STAT_CRIT_CHANCE), 0.01f) && close_to(stat(&game, STAT_ARMOR), 0));
}

// AddXp raises the PC level once per level gained before the first menu opens.
static void queued_levels_count_at_once(void)
{
    Combat game = start(&COMBAT_FOX);
    collect_all(&game, 45);
    for (unsigned menu = 0; menu < 3; ++menu) {
        assert(close_to(stat(&game, STAT_LUCK), 0.15f + 3 * 0.015f));
        take_level(&game);
    }
    assert(game.phase == COMBAT_PLAY && close_to(stat(&game, STAT_LUCK), 0.195f));
}

// Reinforced: 1% flat armor per level, under CheckFinalValue's diminishing returns.
static void reinforced_grows_armor(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    collect_all(&game, 45);
    for (unsigned menu = 0; menu < 3; ++menu)
        take_level(&game);
    assert(close_to(stat(&game, STAT_ARMOR), 0.18f / 0.93f * 0.999f));
    assert(close_to(stat(&game, STAT_LUCK), 0));
}

// CritHappens: 1% crit chance per level on top of the player's 1% and the Revolver's 5%.
static void crit_happens_grows_crit_chance(void)
{
    Combat game = start(&COMBAT_CL4NK);
    collect_all(&game, 45);
    for (unsigned menu = 0; menu < 3; ++menu)
        take_level(&game);
    assert(close_to(combat_crit_chance(&game), 0.09f));
}

static void a_new_run_starts_the_passive_over(void)
{
    Combat game = start(&COMBAT_FOX);
    collect(&game, 7);
    take_level(&game);
    combat_start_slice(&game, 495261, &COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    assert(close_to(stat(&game, STAT_LUCK), 0.15f));
}

int main(void)
{
    passives_start_at_nothing();
    rng_blessing_grows_luck();
    queued_levels_count_at_once();
    reinforced_grows_armor();
    crit_happens_grows_crit_chance();
    a_new_run_starts_the_passive_over();
    return 0;
}
