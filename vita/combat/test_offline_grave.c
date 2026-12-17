#include "test_offline_util.h"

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
    for (unsigned step = 0; step < 5; ++step) {
        assert(!game.grave_boss_defeated);
        activate(&game, step);
        const unsigned slot = find_slot(&game, CHAIN[step]);
        assert(slot < COMBAT_CAPACITY);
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

int main(void)
{
    the_chain_runs_four_ghosts_then_the_statue_boss_and_sets_the_graveyard_bit();
    a_step_cannot_be_skipped_or_started_while_a_fight_is_live();
    the_chain_is_the_same_for_every_character();
    tier_one_and_forest_have_no_grave_chain();
    return 0;
}
