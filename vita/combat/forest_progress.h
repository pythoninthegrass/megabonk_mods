#ifndef COMBAT_FOREST_PROGRESS_H
#define COMBAT_FOREST_PROGRESS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t runs, clears, kills, best_level;
} ForestProgress;

void forest_progress_record(ForestProgress *progress, bool cleared, unsigned kills, unsigned level);
bool forest_progress_load(const char *base, ForestProgress *progress);
bool forest_progress_store(const char *base, const ForestProgress *progress);

#endif
