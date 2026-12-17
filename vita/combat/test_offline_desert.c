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
    if (!game->boss_spawned)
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

static void forest_runs_stay_on_the_forest_map(void)
{
    Combat game = {0};
    combat_start_forest_tier(&game, 495261, &COMBAT_SIR_OOFIE, 0);
    assert(game.map == PROGRESS_MAP_FOREST);
}

static void desert_tier_one_loads_with_a_mummy_pool_and_the_desert_clock(void)
{
    Combat game = {0};
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 0);
    assert(game.map == PROGRESS_MAP_DESERT && game.tier == 0 && game.stage == 0);
    assert(combat_stage_ticks(&game) == 600 * COMBAT_HZ);
    assert(game.live > 0);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game.enemies[i].hp)
            assert(game.enemies[i].kind == COMBAT_ENEMY_MUMMY);
}

static void desert_scorpions_join_the_pool_at_each_stages_scorpion_swarm(void)
{
    static const unsigned SWARM_SECONDS[] = {7 * 60, 6 * 60, 4 * 60};
    for (unsigned stage = 0; stage < 3; ++stage) {
        for (unsigned index = 0; index < 8; ++index)
            assert(combat_desert_pool_kind(stage, SWARM_SECONDS[stage] - 1, index) == COMBAT_ENEMY_MUMMY);
        bool scorpion = false;
        for (unsigned index = 0; index < 8; ++index) {
            const CombatEnemyKind kind = combat_desert_pool_kind(stage, SWARM_SECONDS[stage], index);
            assert(kind == COMBAT_ENEMY_MUMMY || kind == COMBAT_ENEMY_SCORPION);
            scorpion |= kind == COMBAT_ENEMY_SCORPION;
        }
        assert(scorpion);
    }
}

static void desert_tier_one_boss_opens_no_portal(void)
{
    Combat game = {0};
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 0);
    kill_boss(&game);
    assert(!game.portal_open && !combat_exit(&game) && game.stage == 0);
}

static void desert_tier_two_portal_keeps_the_run_and_the_map_and_changes_the_clock(void)
{
    Combat game = {0};
    combat_start_slice(&game, 495261, &COMBAT_CL4NK, PROGRESS_MAP_DESERT, 1);
    assert(combat_stage_ticks(&game) == 600 * COMBAT_HZ);
    kill_boss(&game);
    assert(game.portal_open);
    game.level = 4;
    game.xp = 2;
    game.shield = 1;
    game.silver = 3;
    game.upgrades.level[UPGRADE_REVOLVER] = 2;
    game.player = game.spawner;
    assert(combat_exit(&game));
    assert(game.map == PROGRESS_MAP_DESERT && game.tier == 1 && game.stage == 1);
    assert(game.level == 4 && game.xp == 2 && game.shield == 1 && game.silver == 3);
    assert(game.upgrades.level[UPGRADE_REVOLVER] == 2);
    assert(!game.boss_spawned && !game.boss_defeated && !game.portal_open);
    assert(combat_stage_ticks(&game) == 540 * COMBAT_HZ);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game.enemies[i].hp)
            assert(game.enemies[i].kind == COMBAT_ENEMY_MUMMY);
}

static void desert_last_stage_boss_scales_like_the_forest_and_opens_no_portal(void)
{
    Combat game = {0};
    combat_start_slice(&game, 495261, &COMBAT_CL4NK, PROGRESS_MAP_DESERT, 1);
    kill_boss(&game);
    game.player = game.spawner;
    assert(combat_exit(&game));
    game.player = game.spawner;
    assert(combat_interact(&game));
    assert(game.enemies[find_boss(&game)].hp ==
           (unsigned)lroundf(2.5f * COMBAT_OFFLINE_BOSS_HP * COMBAT_CL4NK.weapon.damage));
    kill_boss(&game);
    assert(!game.portal_open && game.stage == 1 && game.boss_defeated);
}

int main(void)
{
    forest_runs_stay_on_the_forest_map();
    desert_tier_one_loads_with_a_mummy_pool_and_the_desert_clock();
    desert_scorpions_join_the_pool_at_each_stages_scorpion_swarm();
    desert_tier_one_boss_opens_no_portal();
    desert_tier_two_portal_keeps_the_run_and_the_map_and_changes_the_clock();
    desert_last_stage_boss_scales_like_the_forest_and_opens_no_portal();
    return 0;
}
