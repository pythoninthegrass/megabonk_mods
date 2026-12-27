#include "combat.h"
#include "forest_progress.h"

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

static void desert_last_stage_boss_uses_pharaoh_stats_and_opens_no_portal(void)
{
    Combat game = {0};
    combat_start_slice(&game, 495261, &COMBAT_CL4NK, PROGRESS_MAP_DESERT, 1);
    kill_boss(&game);
    game.player = game.spawner;
    assert(combat_exit(&game));
    game.player = game.spawner;
    assert(combat_interact(&game));
    assert(game.enemies[find_boss(&game)].hp ==
           (unsigned)lroundf(8000 * COMBAT_CL4NK.weapon.damage / 10));
    kill_boss(&game);
    assert(!game.portal_open && game.stage == 1 && game.boss_defeated);
}

static void desert_runs_use_the_desert_terrain_and_forest_runs_do_not(void)
{
    static Combat desert, forest;
    static DesertMap expected_desert;
    combat_start_slice(&desert, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 0);
    combat_start_slice(&forest, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    ForestMap expected_forest;
    desert_generate(&expected_desert, desert.forest_seed, 0);
    forest_generate_style(&expected_forest, forest.forest_seed, FOREST_STYLE_FOREST);
    assert(desert.desert_active && !forest.desert_active);
    assert(!memcmp(desert.desert.height, expected_desert.height, sizeof expected_desert.height));
    assert(!memcmp(forest.forest.tiles, expected_forest.tiles, sizeof forest.forest.tiles));
}

static void desert_minibosses_spawn_once_at_each_stages_events(void)
{
    static const unsigned seconds[][2] = {{180, 480}, {120, 420}, {90, 300}};
    for (unsigned stage = 0; stage < 3; ++stage) {
        Combat game = {0};
        combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 2);
        game.stage = stage;
        unsigned previous = COMBAT_ENEMY_KIND_COUNT;
        for (unsigned event = 0; event < 2; ++event) {
            const unsigned live = game.live;
            game.ticks = seconds[stage][event] * COMBAT_HZ - 2;
            combat_tick(&game, (CombatInput){0});
            assert(game.live == live);
            combat_tick(&game, (CombatInput){0});
            assert(game.live == live + 2);
            const CombatEnemy boss = game.enemies[live];
            assert(boss.kind == COMBAT_ENEMY_MINIBOSS_GOLEM_SAND || boss.kind == COMBAT_ENEMY_MINIBOSS_SCORPION);
            assert(boss.hp == lroundf(250 * COMBAT_SIR_OOFIE.weapon.damage / 10));
            assert(boss.kind != previous && !game.boss_spawned && !game.fight_active);
            previous = boss.kind;
            combat_tick(&game, (CombatInput){0});
            assert(game.live == live + 2);
        }
    }
}

static void enter_desert_tier_three_arena(Combat *game, const CombatCharacter *character)
{
    combat_start_slice(game, 495261, character, PROGRESS_MAP_DESERT, 2);
    for (unsigned stage = 0; stage < 2; ++stage) {
        kill_boss(game);
        assert(game->portal_open);
        game->player = game->spawner;
        assert(combat_exit(game) && game->stage == stage + 1);
    }
    assert(!game->boss_spawned && combat_has_final_portal(game));
    game->player = game->spawner;
    assert(combat_interact(game) && game->final_boss && game->boss_spawned);
    assert(game->map == PROGRESS_MAP_DESERT && game->stage == 2 && game->live == 1);
}

static void desert_tier_three_arena_fights_pharaoh_three(void)
{
    Combat game = {0};
    enter_desert_tier_three_arena(&game, &COMBAT_SIR_OOFIE);
    const unsigned boss = find_boss(&game);
    assert(game.enemies[boss].hp == 8800);

    game.enemies[boss].position = (CombatVec){game.player.x + 1.0f, game.player.z};
    combat_tick(&game, (CombatInput){0});
    const float walked = game.player.x + 1.0f - game.enemies[boss].position.x;
    assert(fabsf(walked - 3.0f / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT)) < 0.0001f);

    game.enemies[boss].position = game.player;
    game.hit_cooldown = 0;
    game.shield = 0;
    const unsigned health = game.health;
    combat_tick(&game, (CombatInput){0});
    assert(health - game.health == 2);
}

static void desert_tier_three_arena_has_no_minibosses(void)
{
    Combat game = {0};
    enter_desert_tier_three_arena(&game, &COMBAT_CL4NK);
    game.ticks = 90 * COMBAT_HZ - 1;
    combat_tick(&game, (CombatInput){0});
    assert(game.live == 1);
}

static void desert_tier_three_victory_exit_earns_the_tier_three_flag(void)
{
    Combat game = {0};
    enter_desert_tier_three_arena(&game, &COMBAT_SIR_OOFIE);
    kill_boss(&game);
    assert(game.portal_open && !game.final_swarm);
    game.player = game.spawner;
    assert(combat_exit(&game) && game.phase == COMBAT_EXITED);
    assert(forest_progress_run_clear_flag(game.map, game.tier, game.stage, game.boss_defeated) ==
           DESERT_TIER_3_CLEAR);
}

int main(void)
{
    desert_tier_three_arena_fights_pharaoh_three();
    desert_tier_three_arena_has_no_minibosses();
    desert_tier_three_victory_exit_earns_the_tier_three_flag();
    desert_minibosses_spawn_once_at_each_stages_events();
    desert_runs_use_the_desert_terrain_and_forest_runs_do_not();
    forest_runs_stay_on_the_forest_map();
    desert_tier_one_loads_with_a_mummy_pool_and_the_desert_clock();
    desert_scorpions_join_the_pool_at_each_stages_scorpion_swarm();
    desert_tier_one_boss_opens_no_portal();
    desert_tier_two_portal_keeps_the_run_and_the_map_and_changes_the_clock();
    desert_last_stage_boss_uses_pharaoh_stats_and_opens_no_portal();
    return 0;
}
