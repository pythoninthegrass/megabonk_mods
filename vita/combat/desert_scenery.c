#include "desert_scenery.h"
#include "consistent_random.h"
#include "desert_surface.h"

unsigned desert_scenery_place(const DesertMap *map, uint32_t seed, unsigned stage,
    DesertProp props[DESERT_PROP_CAPACITY])
{
    ConsistentRandom rng;
    consistent_random_seed(&rng, seed ^ (0x51c0b55du + 0x9e3779b9u * stage));
    const float extent = desert_half_extent(map) * 0.96f;
    const struct {
        DesertPropKind first;
        unsigned variants, count;
        float min_scale, max_scale;
    } families[] = {
        {DESERT_PROP_BUSH, 1, DESERT_PROP_BUSHES, 0.75f, 1.5f},
        {DESERT_PROP_CACTUS_1, 2, DESERT_PROP_CACTI, 0.8f, 4.0f},
        {DESERT_PROP_TREE_1, 2, stage == 2 ? DESERT_PROP_TREES_MAX : 15, 0.5f, 2.5f},
    };
    unsigned count = 0;
    for (unsigned family = 0; family < sizeof families / sizeof families[0]; ++family) {
        const float min_scale = families[family].min_scale;
        const float scale_range = families[family].max_scale - min_scale;
        for (unsigned i = 0; i < families[family].count; ++i) {
            for (unsigned attempt = 0; attempt < 64; ++attempt) {
                const float x = extent * (2 * consistent_random_sample(&rng) - 1);
                const float z = extent * (2 * consistent_random_sample(&rng) - 1);
                if (x * x + z * z < 9 || !desert_inside(map, x, z) ||
                    desert_surface(map, x, z) < DESERT_WATER_PC_Y / CAMERA_PC_UNITS_PER_WORLD)
                    continue;
                const unsigned variant = families[family].variants * consistent_random_sample(&rng);
                const float scale = min_scale + scale_range * consistent_random_sample(&rng);
                props[count++] = (DesertProp){x, z, scale, families[family].first + variant};
                break;
            }
        }
    }
    return count;
}

bool desert_scenery_visible(float x, float y, float width, float height)
{
    return width > 0 && height > 0 && x < CAMERA_WIDTH && y < CAMERA_HEIGHT &&
        x + width > 0 && y + height > 0;
}
