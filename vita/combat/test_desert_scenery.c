#include "desert_scenery.h"

#include <assert.h>
#include <math.h>

static DesertMap map;
static DesertProp first[DESERT_PROP_CAPACITY], second[DESERT_PROP_CAPACITY];

int main(void)
{
    desert_generate(&map, 424242, 0);
    const unsigned count = desert_scenery_place(&map, 424242, 0, first);
    assert(count == 435);
    assert(desert_scenery_place(&map, 424242, 0, second) == count);
    unsigned buckets[DESERT_PROP_KINDS] = {0};
    for (unsigned i = 0; i < count; ++i) {
        const DesertProp p = first[i];
        assert(p.kind < DESERT_PROP_KINDS);
        ++buckets[p.kind];
        assert(p.kind == second[i].kind && p.x == second[i].x && p.z == second[i].z && p.scale == second[i].scale);
        switch (p.kind) {
        case DESERT_PROP_BUSH: assert(p.scale >= 0.75f && p.scale <= 1.5f); break;
        case DESERT_PROP_CACTUS_1:
        case DESERT_PROP_CACTUS_2: assert(p.scale >= 0.8f && p.scale <= 4); break;
        default: assert(p.scale >= 0.5f && p.scale <= 2.5f); break;
        }
        assert(desert_inside(&map, p.x, p.z));
        assert(desert_surface(&map, p.x, p.z) >= 6 / CAMERA_PC_UNITS_PER_WORLD);
        assert(hypotf(p.x, p.z) >= 3);
    }
    assert(buckets[DESERT_PROP_BUSH] == 300);
    assert(buckets[DESERT_PROP_CACTUS_1] + buckets[DESERT_PROP_CACTUS_2] == 120);
    assert(buckets[DESERT_PROP_TREE_1] + buckets[DESERT_PROP_TREE_2] == 15);
    assert(buckets[DESERT_PROP_CACTUS_1] && buckets[DESERT_PROP_CACTUS_2]);
    assert(buckets[DESERT_PROP_TREE_1] && buckets[DESERT_PROP_TREE_2]);
    desert_scenery_place(&map, 1234567, 0, second);
    assert(first[0].x != second[0].x || first[0].z != second[0].z);
    desert_generate(&map, 424242, 1);
    assert(desert_scenery_place(&map, 424242, 1, second) == 435);
    assert(first[0].x != second[0].x || first[0].z != second[0].z);
    desert_generate(&map, 424242, 2);
    assert(desert_scenery_place(&map, 424242, 2, second) == 470);
    unsigned trees = 0;
    for (unsigned i = 0; i < 470; ++i)
        trees += second[i].kind == DESERT_PROP_TREE_1 || second[i].kind == DESERT_PROP_TREE_2;
    assert(trees == 50);

    assert(desert_scenery_visible(-10, 30, 11, 20));
    assert(!desert_scenery_visible(-10, 30, 10, 20));
    assert(!desert_scenery_visible(960, 30, 20, 20));
    assert(!desert_scenery_visible(30, 544, 20, 20));
    assert(!desert_scenery_visible(30, -20, 20, 20));
    assert(!desert_scenery_visible(30, 30, 0, 20));
    assert(!desert_scenery_visible(NAN, 30, 20, 20));
}
