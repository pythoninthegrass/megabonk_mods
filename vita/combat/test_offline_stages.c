#include "combat.h"

#include <assert.h>
#include <math.h>
#include <string.h>

static unsigned find_boss(const Combat *game)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp && game->enemies[i].kind == COMBAT_ENEMY_BOSS)
            return i;
    return COMBAT_CAPACITY;
}

static void kill_boss(Combat *game)
{
    game->player = game->spawner;
    assert(combat_interact(game));
    const unsigned boss = find_boss(game);
    assert(boss < COMBAT_CAPACITY);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (i != boss)
            game->enemies[i].hp = 0;
    game->live = 1;
    game->enemies[boss].hp = 1;
    game->enemies[boss].position = (CombatVec){game->player.x + 1.0f, game->player.z};
    game->cooldown = 0;
    for (unsigned i = 0; i < COMBAT_HZ && !game->boss_defeated; ++i)
        combat_tick(game, (CombatInput){.aim = {1, 0}});
    assert(game->boss_defeated);
}

static void tier_one_boss_opens_no_portal(void)
{
    Combat game = {0};
    combat_start_forest_tier(&game, 495261, &COMBAT_SIR_OOFIE, 0);
    assert(game.tier == 0 && game.stage == 0);
    game.player = game.spawner;
    assert(combat_interact(&game));
    assert(game.enemies[find_boss(&game)].hp == 8 * (unsigned)COMBAT_SIR_OOFIE.weapon.damage);
    combat_start_forest_tier(&game, 495261, &COMBAT_SIR_OOFIE, 0);
    kill_boss(&game);
    assert(!game.portal_open && !combat_exit(&game) && game.stage == 0);
}

static void tier_two_boss_opens_a_portal_to_stage_two(void)
{
    Combat game = {0};
    combat_start_forest_tier(&game, 495261, &COMBAT_CL4NK, 1);
    assert(game.tier == 1 && game.stage == 0);
    assert(combat_stage_ticks(&game) == 600 * COMBAT_HZ);
    assert(!combat_exit(&game));
    kill_boss(&game);
    assert(game.portal_open);
    game.level = 4;
    game.xp = 2;
    game.shield = 1;
    game.silver = 3;
    game.upgrades.level[UPGRADE_REVOLVER] = 2;
    game.upgrades.weapon_flat[STAT_DAMAGE] = 2.5f;
    game.upgrades.level[UPGRADE_TOME_DAMAGE] = 3;
    const unsigned kills = game.kills, health = game.health;
    const uint32_t seed = game.forest_seed;
    const unsigned silver_deadline = game.next_silver_tick, run_ticks = game.run_ticks;

    game.player.x = game.spawner.x + 6;
    assert(!combat_exit(&game));
    game.player = game.spawner;
    assert(combat_exit(&game));
    assert(game.phase == COMBAT_PLAY && game.stage == 1 && game.tier == 1);
    assert(game.forest_seed != seed);
    assert(game.ticks == 0 && game.swarm_ticks == 0 && !game.final_swarm);
    assert(!game.boss_spawned && !game.boss_defeated && !game.portal_open);
    assert(game.live == 20 && game.level == 4 && game.xp == 2 && game.kills == kills && game.health == health);
    assert(game.upgrades.level[UPGRADE_REVOLVER] == 2 && game.upgrades.level[UPGRADE_TOME_DAMAGE] == 3);
    assert(game.upgrades.weapon_flat[STAT_DAMAGE] == 2.5f);
    assert(game.character == &COMBAT_CL4NK && game.shield == 1 && game.silver == 3);
    assert(game.next_silver_tick == silver_deadline && game.run_ticks == run_ticks);
    assert(combat_stage_ticks(&game) == 540 * COMBAT_HZ);

    game.ticks = 540 * COMBAT_HZ - 1;
    combat_tick(&game, (CombatInput){0});
    combat_tick(&game, (CombatInput){0});
    assert(game.final_swarm);
}

static void tier_final_stage_boss_opens_no_portal_and_scales(void)
{
    Combat game = {0};
    combat_start_forest_tier(&game, 7, &COMBAT_SIR_OOFIE, 1);
    kill_boss(&game);
    game.player = game.spawner;
    assert(combat_exit(&game) && game.stage == 1);

    game.player = game.spawner;
    assert(combat_interact(&game));
    const unsigned boss = find_boss(&game);
    const unsigned expected = (unsigned)lroundf(lroundf(COMBAT_OFFLINE_BOSS_HP * 2.5f) * COMBAT_SIR_OOFIE.weapon.damage);
    assert(game.enemies[boss].hp == expected);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (i != boss)
            game.enemies[i].hp = 0;
    game.live = 1;
    game.enemies[boss].hp = 1;
    game.enemies[boss].position = (CombatVec){game.player.x + 1.0f, game.player.z};
    game.cooldown = 0;
    combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.boss_defeated && !game.portal_open && !combat_exit(&game) && game.stage == 1);
}

static void three_stage_tier_scales_the_last_boss_five_times(void)
{
    Combat game = {0};
    combat_start_forest_tier(&game, 11, &COMBAT_SIR_OOFIE, 2);
    for (unsigned stage = 0; stage < 2; ++stage) {
        kill_boss(&game);
        game.player = game.spawner;
        assert(combat_exit(&game) && game.stage == stage + 1);
    }
    assert(combat_stage_ticks(&game) == 480 * COMBAT_HZ);
    game.player = game.spawner;
    assert(combat_interact(&game));
    assert(game.enemies[find_boss(&game)].hp == COMBAT_OFFLINE_BOSS_HP * 5 * (unsigned)COMBAT_SIR_OOFIE.weapon.damage);
}

int main(void)
{
    tier_one_boss_opens_no_portal();
    tier_two_boss_opens_a_portal_to_stage_two();
    tier_final_stage_boss_opens_no_portal_and_scales();
    three_stage_tier_scales_the_last_boss_five_times();
}
