#ifndef COMBAT_FOREST_PACING_H
#define COMBAT_FOREST_PACING_H

#include <stdint.h>

enum { FOREST_PACING_BIN_US = 100, FOREST_PACING_BINS = 2001 };

typedef struct {
    uint32_t bins[FOREST_PACING_BINS];
    uint32_t intervals, missed, late, hitches, maximum;
} ForestPacing;

// The display vblank counter wraps at 16 bits.
uint32_t forest_pacing_vblanks(uint32_t previous, uint32_t current);
void forest_pacing_add(ForestPacing *pacing, uint32_t interval, uint32_t vblanks);
uint32_t forest_pacing_percentile(const ForestPacing *pacing, unsigned percentile);

#endif
