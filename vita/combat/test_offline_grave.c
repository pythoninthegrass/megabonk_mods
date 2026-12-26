#include "test_offline_util.h"

#include <math.h>

static const CombatEnemyKind CHAIN[] = {COMBAT_ENEMY_GHOST, COMBAT_ENEMY_GREATER_GHOST, COMBAT_ENEMY_GHOST_PURPLE,
                                        COMBAT_ENEMY_GHOST_RED, COMBAT_ENEMY_SKELETON_KING};

static void start_desert_tier_two(Combat *game, const CombatCharacter *character)
{
    combat_start_slice(game, 495261, character, PROGRESS_MAP_DESERT, 1);
}

static void activate(Combat *game, unsigned step)
{
    game->player = combat_encounter_position(game, step);
    assert(combat_interact(game));
}

static void the_chain_runs_four_ghosts_then_the_statue_boss_and_sets_the_graveyard_bit(void)
{
    Combat game = {0};
    start_desert_tier_two(&game, &COMBAT_SIR_OOFIE);
    assert(!game.grave_boss_defeated);
    static const unsigned pc_hp[] = {10, 20, 40, 100, 320};
    static const float pc_speed[] = {9, 9.1f, 9.2f, 10, 8};
    for (unsigned step = 0; step < COMBAT_GRAVE_STEPS; ++step) {
        assert(!game.grave_boss_defeated);
        activate(&game, step);
        const unsigned slot = find_slot(&game, CHAIN[step]);
        assert(slot < COMBAT_CAPACITY);
        assert(game.enemies[slot].hp == lroundf(pc_hp[step] * COMBAT_SIR_OOFIE.weapon.damage / 10));
        const CombatVec origin = game.player;
        game.enemies[slot].position.z += 1.5f;
        game.cooldown = COMBAT_HZ;
        combat_tick(&game, (CombatInput){0});
        assert(fabsf(origin.z + 1.5f - game.enemies[slot].position.z -
                     pc_speed[step] / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT)) < 0.00002f);
        if (step == COMBAT_GRAVE_STEPS - 1) {
            game.enemies[slot].position = game.player;
            game.shield = 1;
            const unsigned health = game.health;
            combat_tick(&game, (CombatInput){0});
            assert(game.shield == 0 && game.health == health - 1);
            combat_tick(&game, (CombatInput){0});
            assert(game.health == health - 1);
        }
        defeat_slot(&game, slot);
    }
    assert(game.grave_boss_defeated);
}

static void a_step_cannot_be_skipped_or_started_while_a_fight_is_live(void)
{
    Combat game = {0};
    start_desert_tier_two(&game, &COMBAT_SIR_OOFIE);
    game.player = combat_encounter_position(&game, 1);
    assert(!combat_interact(&game));
    activate(&game, 0);
    game.player = combat_encounter_position(&game, 1);
    assert(!combat_interact(&game));
    game.player = combat_encounter_position(&game, 0);
    assert(!combat_interact(&game));
}

static void the_chain_is_the_same_for_every_character(void)
{
    const CombatCharacter *characters[] = {&COMBAT_SIR_OOFIE, &COMBAT_FOX, &COMBAT_CL4NK};
    for (unsigned c = 0; c < 3; ++c) {
        Combat game = {0};
        start_desert_tier_two(&game, characters[c]);
        for (unsigned step = 0; step < 5; ++step) {
            activate(&game, step);
            defeat_slot(&game, find_slot(&game, CHAIN[step]));
        }
        assert(game.grave_boss_defeated);
    }
}

static void tier_one_and_forest_have_no_grave_chain(void)
{
    Combat game = {0};
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 0);
    game.player = combat_encounter_position(&game, 0);
    assert(!combat_interact(&game));
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 1);
    game.player = combat_encounter_position(&game, 0);
    assert(!combat_interact(&game));
    assert(!game.grave_boss_defeated);
}

static void grave_row_fits_one_reachable_tile_and_the_statue_is_next_to_it(void)
{
    for (unsigned seed = 1; seed <= 64; ++seed) {
        Combat game = {0};
        combat_start_slice(&game, seed, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
        const CombatVec first = combat_encounter_position(&game, 0);
        const int row = forest_cell(first.x, first.z);
        for (unsigned i = 1; i < 4; ++i) {
            const CombatVec grave = combat_encounter_position(&game, i);
            assert(forest_cell(grave.x, grave.z) == row);
            assert(grave.z == first.z && grave.x > first.x);
        }
        const CombatVec statue = combat_encounter_position(&game, 4);
        const int cell = forest_cell(statue.x, statue.z);
        assert(cell != row && cell != game.forest.start && cell != game.forest.first);
        bool connected = false;
        for (unsigned d = 0; d < 4; ++d)
            connected |= (game.forest.tiles[row].passages & (1u << d)) && forest_neighbor(row, d) == cell;
        assert(connected);
    }
}

int main(void)
{
    grave_row_fits_one_reachable_tile_and_the_statue_is_next_to_it();
    the_chain_runs_four_ghosts_then_the_statue_boss_and_sets_the_graveyard_bit();
    a_step_cannot_be_skipped_or_started_while_a_fight_is_live();
    the_chain_is_the_same_for_every_character();
    tier_one_and_forest_have_no_grave_chain();
    return 0;
}
