#include "forest_progress.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ForestProgress with(uint32_t flags)
{
    return (ForestProgress){.flags = flags};
}

static void flags_are_distinct_single_bits(void)
{
    const uint32_t all[] = {FOREST_TIER_1_CLEAR, FOREST_TIER_2_CLEAR, FOREST_CL4NK_QUEST, FOREST_CL4NK_CLAIMED,
                            FOREST_CL4NK_OWNED, FOREST_DESERT_QUEST, FOREST_TIER_3_CLEAR, DESERT_TIER_1_CLEAR,
                            DESERT_TIER_2_CLEAR, DESERT_TIER_3_CLEAR, DESERT_GRAVE_KEY, GRAVEYARD_QUEST,
                            GRAVEYARD_CLEAR};
    uint32_t seen = 0;
    for (unsigned i = 0; i < sizeof all / sizeof all[0]; ++i) {
        assert(all[i] && !(all[i] & (all[i] - 1)));
        assert(!(seen & all[i]));
        seen |= all[i];
    }
}

static void forest_tiers_need_the_prior_tier_cleared(void)
{
    ForestProgress fresh = with(0);
    assert(forest_progress_slice_unlocked(&fresh, PROGRESS_MAP_FOREST, 0));
    assert(!forest_progress_slice_unlocked(&fresh, PROGRESS_MAP_FOREST, 1));
    assert(!forest_progress_slice_unlocked(&fresh, PROGRESS_MAP_FOREST, 2));
    ForestProgress one = with(FOREST_TIER_1_CLEAR);
    assert(forest_progress_slice_unlocked(&one, PROGRESS_MAP_FOREST, 1));
    assert(!forest_progress_slice_unlocked(&one, PROGRESS_MAP_FOREST, 2));
    ForestProgress two = with(FOREST_TIER_1_CLEAR | FOREST_TIER_2_CLEAR);
    assert(forest_progress_slice_unlocked(&two, PROGRESS_MAP_FOREST, 2));
    assert(!forest_progress_slice_unlocked(&two, PROGRESS_MAP_FOREST, 3));
}

static void desert_needs_its_quest_and_then_the_prior_desert_tier(void)
{
    ForestProgress forest_only = with(FOREST_TIER_1_CLEAR | FOREST_TIER_2_CLEAR | FOREST_TIER_3_CLEAR);
    for (unsigned tier = 0; tier < 3; ++tier)
        assert(!forest_progress_slice_unlocked(&forest_only, PROGRESS_MAP_DESERT, tier));

    ForestProgress opened = with(FOREST_DESERT_QUEST);
    assert(forest_progress_slice_unlocked(&opened, PROGRESS_MAP_DESERT, 0));
    assert(!forest_progress_slice_unlocked(&opened, PROGRESS_MAP_DESERT, 1));
    assert(!forest_progress_slice_unlocked(&opened, PROGRESS_MAP_DESERT, 2));

    ForestProgress forest_clears = with(FOREST_DESERT_QUEST | FOREST_TIER_1_CLEAR | FOREST_TIER_2_CLEAR);
    assert(!forest_progress_slice_unlocked(&forest_clears, PROGRESS_MAP_DESERT, 1));

    ForestProgress one = with(FOREST_DESERT_QUEST | DESERT_TIER_1_CLEAR);
    assert(forest_progress_slice_unlocked(&one, PROGRESS_MAP_DESERT, 1));
    assert(!forest_progress_slice_unlocked(&one, PROGRESS_MAP_DESERT, 2));

    ForestProgress two = with(FOREST_DESERT_QUEST | DESERT_TIER_1_CLEAR | DESERT_TIER_2_CLEAR);
    assert(forest_progress_slice_unlocked(&two, PROGRESS_MAP_DESERT, 2));
    assert(!forest_progress_slice_unlocked(&two, PROGRESS_MAP_DESERT, 3));
}

static void graveyard_needs_its_quest_and_has_a_single_tier(void)
{
    ForestProgress desert = with(FOREST_DESERT_QUEST | DESERT_TIER_1_CLEAR | DESERT_TIER_2_CLEAR | DESERT_GRAVE_KEY);
    assert(!forest_progress_slice_unlocked(&desert, PROGRESS_MAP_GRAVEYARD, 0));
    ForestProgress opened = with(GRAVEYARD_QUEST);
    assert(forest_progress_slice_unlocked(&opened, PROGRESS_MAP_GRAVEYARD, 0));
    assert(!forest_progress_slice_unlocked(&opened, PROGRESS_MAP_GRAVEYARD, 1));
    assert(!forest_progress_slice_unlocked(&opened, PROGRESS_MAP_GRAVEYARD, 2));
}

static void unknown_maps_are_locked(void)
{
    ForestProgress all = with(UINT32_MAX);
    assert(!forest_progress_slice_unlocked(&all, (ProgressMap)99, 0));
}

static void desert_quest_is_met_only_by_cl4nk_entering_forest_stage_two_on_tier_two(void)
{
    assert(forest_progress_desert_quest_met(true, PROGRESS_MAP_FOREST, 1, 1));
    assert(!forest_progress_desert_quest_met(false, PROGRESS_MAP_FOREST, 1, 1));
    assert(!forest_progress_desert_quest_met(true, PROGRESS_MAP_FOREST, 0, 0));
    assert(!forest_progress_desert_quest_met(true, PROGRESS_MAP_FOREST, 1, 0));
    assert(!forest_progress_desert_quest_met(true, PROGRESS_MAP_FOREST, 2, 1));
    assert(!forest_progress_desert_quest_met(true, PROGRESS_MAP_FOREST, 2, 2));
    assert(!forest_progress_desert_quest_met(true, PROGRESS_MAP_DESERT, 1, 1));
}

static void graveyard_quest_is_met_by_any_character_defeating_the_grave_boss_on_desert_tier_two(void)
{
    assert(forest_progress_graveyard_quest_met(PROGRESS_MAP_DESERT, 1, true));
    assert(!forest_progress_graveyard_quest_met(PROGRESS_MAP_DESERT, 1, false));
    assert(!forest_progress_graveyard_quest_met(PROGRESS_MAP_DESERT, 0, true));
    assert(!forest_progress_graveyard_quest_met(PROGRESS_MAP_DESERT, 2, true));
    assert(!forest_progress_graveyard_quest_met(PROGRESS_MAP_FOREST, 1, true));
    assert(!forest_progress_graveyard_quest_met(PROGRESS_MAP_GRAVEYARD, 1, true));
}

static void clear_flags_follow_the_map_and_tier(void)
{
    assert(forest_progress_clear_flag(PROGRESS_MAP_FOREST, 0) == FOREST_TIER_1_CLEAR);
    assert(forest_progress_clear_flag(PROGRESS_MAP_FOREST, 1) == FOREST_TIER_2_CLEAR);
    assert(forest_progress_clear_flag(PROGRESS_MAP_FOREST, 2) == FOREST_TIER_3_CLEAR);
    assert(forest_progress_clear_flag(PROGRESS_MAP_DESERT, 0) == DESERT_TIER_1_CLEAR);
    assert(forest_progress_clear_flag(PROGRESS_MAP_DESERT, 1) == DESERT_TIER_2_CLEAR);
    assert(forest_progress_clear_flag(PROGRESS_MAP_DESERT, 2) == DESERT_TIER_3_CLEAR);
    assert(forest_progress_clear_flag(PROGRESS_MAP_GRAVEYARD, 0) == GRAVEYARD_CLEAR);
    assert(forest_progress_clear_flag(PROGRESS_MAP_GRAVEYARD, 1) == 0);
    assert(forest_progress_clear_flag(PROGRESS_MAP_DESERT, 3) == 0);
    assert(forest_progress_clear_flag((ProgressMap)99, 0) == 0);
}

static void only_a_last_stage_boss_kill_saves_a_clear(void)
{
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_DESERT, 0, 0, true) == DESERT_TIER_1_CLEAR);
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_DESERT, 1, 1, true) == DESERT_TIER_2_CLEAR);
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_DESERT, 2, 2, true) == DESERT_TIER_3_CLEAR);
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_FOREST, 1, 1, true) == FOREST_TIER_2_CLEAR);
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_DESERT, 1, 1, false) == 0);
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_DESERT, 1, 0, true) == 0);
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_GRAVEYARD, 0, 0, true) == GRAVEYARD_CLEAR);
    assert(forest_progress_run_clear_flag(PROGRESS_MAP_GRAVEYARD, 0, 0, false) == 0);
}

static void new_flags_survive_a_relaunch_and_legacy_records_unlock_nothing(const char *dir)
{
    char base[256];
    snprintf(base, sizeof base, "%s/gates", dir);
    ForestProgress saved = {.runs = 3, .clears = 1, .kills = 40, .best_level = 5,
                            .flags = FOREST_DESERT_QUEST | DESERT_TIER_1_CLEAR | DESERT_GRAVE_KEY | GRAVEYARD_QUEST | GRAVEYARD_CLEAR | DESERT_TIER_3_CLEAR};
    assert(forest_progress_store_offline(base, &saved));
    ForestProgress loaded = {0};
    assert(forest_progress_load(base, &loaded));
    assert(loaded.flags == saved.flags);
    assert(forest_progress_slice_unlocked(&loaded, PROGRESS_MAP_DESERT, 1));
    assert(forest_progress_slice_unlocked(&loaded, PROGRESS_MAP_GRAVEYARD, 0));

    char legacy[256];
    snprintf(legacy, sizeof legacy, "%s/legacy", dir);
    ForestProgress old = {.runs = 2, .clears = 1, .kills = 10, .best_level = 3};
    assert(forest_progress_store(legacy, &old));
    ForestProgress from_legacy = {0};
    assert(forest_progress_load(legacy, &from_legacy));
    assert(from_legacy.flags == 0);
    assert(!forest_progress_slice_unlocked(&from_legacy, PROGRESS_MAP_DESERT, 0));
    assert(!forest_progress_slice_unlocked(&from_legacy, PROGRESS_MAP_GRAVEYARD, 0));
}

static void each_map_has_its_own_ground_wall_and_sky_colors(void)
{
    const MapPalette *forest = map_palette(PROGRESS_MAP_FOREST), *desert = map_palette(PROGRESS_MAP_DESERT),
                     *graveyard = map_palette(PROGRESS_MAP_GRAVEYARD);
    assert(forest->ground_a == 0xff506844 && forest->ground_b == 0xff4c6240 && forest->wall == 0xff454932 &&
           forest->sky == 0xff343529);
    assert(desert->ground_a != forest->ground_a && desert->wall != forest->wall && desert->sky != forest->sky);
    assert(desert->ground_a != desert->ground_b);
    assert(graveyard->sky == forest->sky && graveyard->ground_a == forest->ground_a);
    assert(map_palette((ProgressMap)99) == forest);
}

int main(int argc, char **argv)
{
    each_map_has_its_own_ground_wall_and_sky_colors();
    flags_are_distinct_single_bits();
    forest_tiers_need_the_prior_tier_cleared();
    desert_needs_its_quest_and_then_the_prior_desert_tier();
    graveyard_needs_its_quest_and_has_a_single_tier();
    unknown_maps_are_locked();
    desert_quest_is_met_only_by_cl4nk_entering_forest_stage_two_on_tier_two();
    graveyard_quest_is_met_by_any_character_defeating_the_grave_boss_on_desert_tier_two();
    clear_flags_follow_the_map_and_tier();
    only_a_last_stage_boss_kill_saves_a_clear();
    new_flags_survive_a_relaunch_and_legacy_records_unlock_nothing(argc > 1 ? argv[1] : ".");
    puts("progress gates ok");
    return 0;
}
