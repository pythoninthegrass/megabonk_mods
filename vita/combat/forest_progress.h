#ifndef COMBAT_FOREST_PROGRESS_H
#define COMBAT_FOREST_PROGRESS_H

#include <stdbool.h>
#include <stdint.h>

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
    FOREST_CL4NK_PRICE = 14,
};

bool forest_progress_tier_unlocked(const ForestProgress *progress, unsigned tier);
bool forest_progress_claim_cl4nk(ForestProgress *progress);
bool forest_progress_buy_cl4nk(ForestProgress *progress);
void forest_progress_add_silver(ForestProgress *progress, unsigned silver);
bool forest_progress_store_offline(const char *base, const ForestProgress *progress);
#endif

void forest_progress_record(ForestProgress *progress, bool cleared, unsigned kills, unsigned level);
bool forest_progress_load(const char *base, ForestProgress *progress);
bool forest_progress_store(const char *base, const ForestProgress *progress);

#endif
