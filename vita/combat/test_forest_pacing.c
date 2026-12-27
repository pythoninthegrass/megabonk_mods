#include "forest_pacing.h"

#include <assert.h>

int main(void)
{
    ForestPacing pacing = {0};
    assert(forest_pacing_percentile(&pacing, 99) == 0);
    for (unsigned i = 0; i < 95; ++i)
        forest_pacing_add(&pacing, 16667, 1);
    for (unsigned i = 0; i < 3; ++i)
        forest_pacing_add(&pacing, 33300, 2);
    forest_pacing_add(&pacing, 33301, 2);
    forest_pacing_add(&pacing, 240012, 14);
    assert(pacing.intervals == 100 && pacing.missed == 17);
    assert(pacing.late == 2 && pacing.hitches == 1 && pacing.maximum == 240012);
    assert(forest_pacing_percentile(&pacing, 95) == 16700);
    assert(forest_pacing_percentile(&pacing, 99) == 33400);
    assert(forest_pacing_percentile(&pacing, 100) == 240012);
    assert(forest_pacing_vblanks(100, 102) == 2);
    assert(forest_pacing_vblanks(0xFFFF, 0) == 1);
    assert(forest_pacing_vblanks(0xFFFE, 1) == 3);
}
