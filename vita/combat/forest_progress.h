#ifndef COMBAT_FOREST_PROGRESS_H
#define COMBAT_FOREST_PROGRESS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef COMBAT_OFFLINE
#include "content_tables.h"
#endif

typedef struct {
    uint32_t runs, clears, kills, best_level;
#ifdef COMBAT_OFFLINE
    uint32_t flags, silver;
#endif
} ForestProgress;

#ifdef COMBAT_OFFLINE
enum {
    FOREST_TIER_1_CLEAR = 1 << 0, FOREST_TIER_2_CLEAR = 1 << 1,
    FOREST_CL4NK_QUEST = 1 << 2, FOREST_CL4NK_CLAIMED = 1 << 3,
    FOREST_CL4NK_OWNED = 1 << 4, FOREST_DESERT_QUEST = 1 << 5,
    FOREST_TIER_3_CLEAR = 1 << 6,
    DESERT_TIER_1_CLEAR = 1 << 7, DESERT_TIER_2_CLEAR = 1 << 8,
    DESERT_TIER_3_CLEAR = 1 << 9, DESERT_GRAVE_KEY = 1 << 10,
    GRAVEYARD_QUEST = 1 << 11, GRAVEYARD_CLEAR = 1 << 12,
    // The shipped purchase multiplies the serialized price by 1.75.
    FOREST_CL4NK_PRICE = CONTENT_CHARACTER_Cl4nk_PRICE * 7 / 4,
};

typedef enum { PROGRESS_MAP_FOREST, PROGRESS_MAP_DESERT, PROGRESS_MAP_GRAVEYARD } ProgressMap;

typedef struct {
    unsigned ground_a, ground_b, wall, sky;
} MapPalette;

const MapPalette *map_palette(ProgressMap map);
bool forest_progress_tier_unlocked(const ForestProgress *progress, unsigned tier);
bool forest_progress_slice_unlocked(const ForestProgress *progress, ProgressMap map, unsigned tier);
uint32_t forest_progress_clear_flag(ProgressMap map, unsigned tier);
uint32_t forest_progress_run_clear_flag(ProgressMap map, unsigned tier, unsigned stage, bool boss_defeated);
bool forest_progress_desert_quest_met(bool is_cl4nk, ProgressMap map, unsigned tier, unsigned stage);
bool forest_progress_graveyard_quest_met(ProgressMap map, unsigned tier, bool grave_boss_defeated);
bool forest_progress_claim_cl4nk(ForestProgress *progress);
bool forest_progress_buy_cl4nk(ForestProgress *progress);
void forest_progress_add_silver(ForestProgress *progress, unsigned silver);
bool forest_progress_store_offline(const char *base, const ForestProgress *progress);
#endif

void forest_progress_record(ForestProgress *progress, bool cleared, unsigned kills, unsigned level);
bool forest_progress_load(const char *base, ForestProgress *progress);
bool forest_progress_store(const char *base, const ForestProgress *progress);

#endif
