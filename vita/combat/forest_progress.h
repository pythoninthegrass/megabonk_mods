#ifndef COMBAT_FOREST_PROGRESS_H
#define COMBAT_FOREST_PROGRESS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef COMBAT_OFFLINE
#include "content_tables.h"
#endif

#ifdef COMBAT_OFFLINE
// Entry kinds and value bits are part of the saved record.
typedef enum {
    PROGRESS_STAT = 1, PROGRESS_QUEST, PROGRESS_CHARACTER, PROGRESS_WEAPON, PROGRESS_TOME, PROGRESS_ITEM, PROGRESS_SHOP,
} ProgressKind;
enum { PROGRESS_QUEST_DONE = 1, PROGRESS_QUEST_CLAIMED = 2 };
enum { PROGRESS_OWNED = 1, PROGRESS_OFF = 2 };
enum { PROGRESS_NAME_MAX = 31, PROGRESS_ENTRY_MAX = 1024 };

typedef struct {
    uint8_t kind;
    char name[PROGRESS_NAME_MAX + 1];
    uint32_t value;
} ProgressEntry;
#endif

typedef struct {
    uint32_t runs, clears, kills, best_level;
#ifdef COMBAT_OFFLINE
    uint32_t flags, silver;
    uint32_t entry_count;
    ProgressEntry entries[PROGRESS_ENTRY_MAX];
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
// Entries are keyed by kind and catalog ID; a zero value is the same as no entry.
uint32_t forest_progress_value(const ForestProgress *progress, ProgressKind kind, const char *name);
bool forest_progress_set_value(ForestProgress *progress, ProgressKind kind, const char *name, uint32_t value);
float forest_progress_stat(const ForestProgress *progress, const char *name);
bool forest_progress_set_stat(ForestProgress *progress, const char *name, float value);
#endif

void forest_progress_record(ForestProgress *progress, bool cleared, unsigned kills, unsigned level);
bool forest_progress_load(const char *base, ForestProgress *progress);
bool forest_progress_store(const char *base, const ForestProgress *progress);

#endif
