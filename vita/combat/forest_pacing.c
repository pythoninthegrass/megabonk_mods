#include "forest_pacing.h"
#include "benchmark.h"

uint32_t forest_pacing_vblanks(uint32_t previous, uint32_t current)
{
    return (current - previous) & 0xFFFF;
}

void forest_pacing_add(ForestPacing *pacing, uint32_t interval, uint32_t vblanks)
{
    const unsigned bin = interval / FOREST_PACING_BIN_US + (interval % FOREST_PACING_BIN_US != 0);
    ++pacing->bins[bin < FOREST_PACING_BINS ? bin : FOREST_PACING_BINS - 1];
    ++pacing->intervals;
    pacing->missed += vblanks > 0 ? vblanks - 1 : 0;
    pacing->late += interval > BENCHMARK_BUDGET_US;
    pacing->hitches += interval > BENCHMARK_HITCH_US;
    if (interval > pacing->maximum)
        pacing->maximum = interval;
}

uint32_t forest_pacing_percentile(const ForestPacing *pacing, unsigned percentile)
{
    if (!pacing->intervals || !percentile || percentile > 100)
        return 0;
    const uint64_t rank = ((uint64_t)pacing->intervals * percentile + 99) / 100;
    uint32_t count = 0;
    for (unsigned bin = 0; bin < FOREST_PACING_BINS - 1; ++bin) {
        count += pacing->bins[bin];
        if (count >= rank)
            return bin * FOREST_PACING_BIN_US;
    }
    return pacing->maximum;
}
