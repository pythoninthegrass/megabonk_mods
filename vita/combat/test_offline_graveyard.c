#include "test_offline_util.h"

#include <math.h>

static void start_graveyard(Combat *game, uint32_t seed)
{
    combat_start_slice(game, seed, &COMBAT_SIR_OOFIE, PROGRESS_MAP_GRAVEYARD, 0);
}

static void win_coffin(Combat *game, unsigned coffin)
{
    game->player = combat_encounter_position(game, coffin);
    assert(combat_interact(game));
    unsigned slot = find_slot(game, COMBAT_ENEMY_SKELETON_KING);
    if (slot == COMBAT_CAPACITY)
        slot = find_slot(game, COMBAT_ENEMY_GHOSTHAM);
    defeat_slot(game, slot);
}

static void graveyard_loads_with_the_960_second_clock_and_the_ghost_pool(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    assert(game.map == PROGRESS_MAP_GRAVEYARD && game.tier == 0 && game.stage == 0);
    assert(combat_stage_ticks(&game) == 960 * COMBAT_HZ);
    assert(game.live > 0);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game.enemies[i].hp)
            assert(game.enemies[i].kind == COMBAT_ENEMY_GHOST);
}

static void ghost_kinds_join_the_pool_at_minutes_8_11_and_14(void)
{
    static const unsigned MINUTES[] = {8, 11, 14};
    static const CombatEnemyKind JOINING[] = {COMBAT_ENEMY_GREATER_GHOST, COMBAT_ENEMY_GHOST_PURPLE,
                                              COMBAT_ENEMY_GHOST_RED};
    for (unsigned index = 0; index < 8; ++index)
        assert(combat_graveyard_pool_kind(8 * 60 - 1, index) == COMBAT_ENEMY_GHOST);
    for (unsigned n = 0; n < 3; ++n) {
        bool seen = false;
        for (unsigned index = 0; index < 8; ++index) {
            const CombatEnemyKind before = combat_graveyard_pool_kind(MINUTES[n] * 60 - 1, index);
            const CombatEnemyKind kind = combat_graveyard_pool_kind(MINUTES[n] * 60, index);
            assert(before != JOINING[n]);
            seen |= kind == JOINING[n];
        }
        assert(seen);
    }
}

static void four_coffins_each_hold_a_miniboss_fight_that_drops_one_key(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    assert(game.keys == 0);
    game.player = game.spawner;
    assert(!combat_interact(&game));
    for (unsigned coffin = 0; coffin < COMBAT_COFFINS; ++coffin) {
        game.player = combat_encounter_position(&game, coffin);
        assert(combat_interact(&game));
        if (coffin + 1 < COMBAT_COFFINS) {
            game.player = combat_encounter_position(&game, coffin + 1);
            assert(!combat_interact(&game));
            game.player = combat_encounter_position(&game, coffin);
        }
        unsigned slot = find_slot(&game, COMBAT_ENEMY_SKELETON_KING);
        if (slot == COMBAT_CAPACITY)
            slot = find_slot(&game, COMBAT_ENEMY_GHOSTHAM);
        assert(slot < COMBAT_CAPACITY);
        defeat_slot(&game, slot);
        assert(game.keys == coffin + 1);
        assert(!combat_interact(&game));
    }
}

static void the_boss_needs_four_keys_then_scales_and_clears_without_a_portal(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    for (unsigned coffin = 0; coffin < COMBAT_COFFINS; ++coffin) {
        game.player = game.spawner;
        assert(!combat_interact(&game) && !game.boss_spawned);
        win_coffin(&game, coffin);
    }
    game.player = game.spawner;
    assert(combat_interact(&game) && game.boss_spawned);
    const unsigned boss = find_slot(&game, COMBAT_ENEMY_BOSS);
    assert(boss < COMBAT_CAPACITY);
    assert(game.enemies[boss].hp == (unsigned)lroundf(2.5f * COMBAT_OFFLINE_BOSS_HP * COMBAT_SIR_OOFIE.weapon.damage));
    defeat_slot(&game, boss);
    assert(game.boss_defeated && !game.portal_open && !combat_exit(&game));
    assert(forest_progress_run_clear_flag(game.map, game.tier, game.stage, game.boss_defeated) == GRAVEYARD_CLEAR);
}

static void a_defeat_leaves_no_clear_bit(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    assert(forest_progress_run_clear_flag(game.map, game.tier, game.stage, game.boss_defeated) == 0);
}

static void every_encounter_cell_is_reachable_on_many_seeds(void)
{
    for (uint32_t seed = 1; seed <= 64; ++seed) {
        Combat game = {0};
        start_graveyard(&game, seed);
        int16_t next[FOREST_CELLS];
        forest_routes(&game.forest, game.forest.start, next);
        int cells[COMBAT_COFFINS + 1];
        for (unsigned i = 0; i < COMBAT_COFFINS; ++i) {
            const CombatVec at = combat_encounter_position(&game, i);
            cells[i] = forest_cell(at.x, at.z);
            assert(cells[i] >= 0 && cells[i] != game.forest.start && cells[i] != game.forest.first);
            assert(cells[i] == game.forest.start || next[cells[i]] >= 0);
            for (unsigned j = 0; j < i; ++j)
                assert(cells[i] != cells[j]);
        }
        assert(next[game.forest.first] >= 0);
    }
}

int main(void)
{
    graveyard_loads_with_the_960_second_clock_and_the_ghost_pool();
    ghost_kinds_join_the_pool_at_minutes_8_11_and_14();
    four_coffins_each_hold_a_miniboss_fight_that_drops_one_key();
    the_boss_needs_four_keys_then_scales_and_clears_without_a_portal();
    a_defeat_leaves_no_clear_bit();
    every_encounter_cell_is_reachable_on_many_seeds();
    return 0;
}
