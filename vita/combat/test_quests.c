#include "quests.h"
#include "test_offline_util.h"

#include <stdio.h>
#include <string.h>

static ForestProgress progress, loaded;
static Combat game;

static bool done(const ForestProgress *p, const char *quest)
{
    return forest_progress_value(p, PROGRESS_QUEST, quest) & PROGRESS_QUEST_DONE;
}

static void start(const CombatCharacter *character, ProgressMap map, unsigned tier)
{
    memset(&progress, 0, sizeof progress);
    memset(&game, 0, sizeof game);
    combat_start_slice(&game, 495261, character, map, tier);
}

static void kill_boss(void)
{
    game.player = game.spawner;
    assert(combat_interact(&game));
    defeat_slot(&game, find_slot(&game, COMBAT_ENEMY_BOSS));
    assert(game.boss_defeated);
    game.phase = COMBAT_PLAY;
}

static void enter_portal(void)
{
    game.player = game.spawner;
    assert(combat_exit(&game));
}

static void a_clank_completes_on_the_forest_stage_one_boss(void)
{
    for (unsigned tier = 0; tier < 3; ++tier) {
        start(&COMBAT_FOX, PROGRESS_MAP_FOREST, tier);
        assert(!quests_apply(&progress, &game) && !done(&progress, "a_clank"));
        kill_boss();
        assert(quests_apply(&progress, &game) && done(&progress, "a_clank"));
        assert(progress.unlocks & UNLOCK_CL4NK_QUEST);
        assert(!game.quest_events && !quests_apply(&progress, &game));
    }
}

static void a_clank_ignores_other_maps_and_later_stages(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 0);
    kill_boss();
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_clank"));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 1);
    kill_boss();
    game.quest_events = 0;
    enter_portal();
    quests_apply(&progress, &game);
    kill_boss();
    quests_apply(&progress, &game);
    assert(game.stage == 1 && !done(&progress, "a_clank"));
}

static void a_desert_completes_when_cl4nk_enters_forest_stage_two_on_any_tier(void)
{
    for (unsigned tier = 1; tier < 3; ++tier) {
        start(&COMBAT_CL4NK, PROGRESS_MAP_FOREST, tier);
        kill_boss();
        quests_apply(&progress, &game);
        assert(!done(&progress, "a_desert"));
        enter_portal();
        assert(quests_apply(&progress, &game) && done(&progress, "a_desert"));
        assert(forest_progress_slice_unlocked(&progress, PROGRESS_MAP_DESERT, 0));
    }
}

static void a_desert_needs_cl4nk_the_forest_and_the_second_stage(void)
{
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 1);
    kill_boss();
    enter_portal();
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_desert"));

    start(&COMBAT_CL4NK, PROGRESS_MAP_DESERT, 1);
    kill_boss();
    enter_portal();
    quests_apply(&progress, &game);
    assert(game.stage == 1 && !done(&progress, "a_desert"));

    start(&COMBAT_CL4NK, PROGRESS_MAP_FOREST, 2);
    kill_boss();
    enter_portal();
    game.quest_events = 0;
    kill_boss();
    enter_portal();
    quests_apply(&progress, &game);
    assert(game.stage == 2 && !done(&progress, "a_desert"));
}

static const CombatEnemyKind CHAIN[] = {COMBAT_ENEMY_GHOST, COMBAT_ENEMY_GREATER_GHOST, COMBAT_ENEMY_GHOST_PURPLE,
                                        COMBAT_ENEMY_GHOST_RED, COMBAT_ENEMY_SKELETON_KING};

static void run_grave_chain(unsigned steps)
{
    for (unsigned step = 0; step < steps; ++step) {
        game.player = combat_encounter_position(&game, step);
        assert(combat_interact(&game));
        defeat_slot(&game, find_slot(&game, CHAIN[step]));
        game.phase = COMBAT_PLAY;
    }
}

static void a_graveyard_completes_on_the_desert_tier_two_grave_boss(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
    run_grave_chain(COMBAT_GRAVE_STEPS - 1);
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_graveyard"));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
    run_grave_chain(COMBAT_GRAVE_STEPS);
    assert(quests_apply(&progress, &game) && done(&progress, "a_graveyard"));
    assert(forest_progress_slice_unlocked(&progress, PROGRESS_MAP_GRAVEYARD, 0));
}

static void a_graveyard_ignores_the_stage_boss(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
    kill_boss();
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_graveyard"));
}

static void a_run_without_a_map_completes_nothing(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.forest_active = false;
    game.quest_events = QUEST_EVENT_STAGE_BOSS;
    assert(!quests_apply(&progress, &game) && !progress.entry_count && !game.quest_events);
}

static void completion_keeps_the_claim_and_survives_a_relaunch(void)
{
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    progress.runs = progress.best_level = 1;
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_clank",
                                     PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED));
    kill_boss();
    assert(!quests_apply(&progress, &game));
    assert(forest_progress_value(&progress, PROGRESS_QUEST, "a_clank") ==
           (PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED));
    assert(forest_progress_store_offline("relaunch", &progress));
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load("relaunch", &loaded));
    assert(done(&loaded, "a_clank") && loaded.unlocks == (UNLOCK_CL4NK_QUEST | UNLOCK_CL4NK_CLAIMED));
}

enum {
    ALL_UNLOCKS = UNLOCK_CL4NK_QUEST | UNLOCK_CL4NK_CLAIMED | UNLOCK_CL4NK_OWNED | UNLOCK_DESERT | UNLOCK_GRAVEYARD,
};

static void flag_only_unlocks_are_in_the_entries(const ForestProgress *p)
{
    assert(p->flags == (FOREST_TIER_1_CLEAR | GRAVEYARD_CLEAR) && p->unlocks == ALL_UNLOCKS);
    assert(forest_progress_value(p, PROGRESS_QUEST, "a_clank") == (PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED));
    assert(forest_progress_value(p, PROGRESS_CHARACTER, "Cl4nk") == PROGRESS_OWNED);
    assert(done(p, "a_desert") && done(p, "a_graveyard") && p->entry_count == 4);
}

// The first pass reads the flags from an MFR3 record, which keeps no entry for them.
static void flag_only_saves_keep_their_unlocks(void)
{
    memset(&progress, 0, sizeof progress);
    progress = (ForestProgress){.runs = 2, .best_level = 3,
                                .flags = ALL_UNLOCKS | FOREST_TIER_1_CLEAR | GRAVEYARD_CLEAR};
    assert(forest_progress_store_offline("flags", &progress));
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load("flags", &loaded));
    flag_only_unlocks_are_in_the_entries(&loaded);
    assert(forest_progress_store_offline("flags", &loaded));
    memset(&progress, 0, sizeof progress);
    assert(forest_progress_load("flags", &progress));
    flag_only_unlocks_are_in_the_entries(&progress);
}

static void a_fresh_save_unlocks_nothing(void)
{
    memset(&progress, 0, sizeof progress);
    progress.runs = progress.best_level = 1;
    assert(forest_progress_store_offline("fresh", &progress));
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load("fresh", &loaded));
    assert(!loaded.unlocks && !loaded.entry_count);
    assert(!forest_progress_slice_unlocked(&loaded, PROGRESS_MAP_DESERT, 0));
}

static void removing_an_entry_locks_it_again(void)
{
    memset(&progress, 0, sizeof progress);
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_desert", PROGRESS_QUEST_DONE));
    assert(progress.unlocks == UNLOCK_DESERT);
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_desert", 0));
    assert(!progress.unlocks);
}

int main(void)
{
    a_clank_completes_on_the_forest_stage_one_boss();
    a_clank_ignores_other_maps_and_later_stages();
    a_desert_completes_when_cl4nk_enters_forest_stage_two_on_any_tier();
    a_desert_needs_cl4nk_the_forest_and_the_second_stage();
    a_graveyard_completes_on_the_desert_tier_two_grave_boss();
    a_graveyard_ignores_the_stage_boss();
    a_run_without_a_map_completes_nothing();
    completion_keeps_the_claim_and_survives_a_relaunch();
    flag_only_saves_keep_their_unlocks();
    a_fresh_save_unlocks_nothing();
    removing_an_entry_locks_it_again();
    puts("quests ok");
    return 0;
}
