#ifndef COMBAT_DESERT_SURFACE_H
#define COMBAT_DESERT_SURFACE_H

#include <stdbool.h>

#define DESERT_WATER_PC_Y 6.0f

typedef struct { float x, y, z; } DesertSurfacePoint;

static inline unsigned desert_shore_polygon(const DesertSurfacePoint ground[3], float level, bool water,
                                             DesertSurfacePoint output[4])
{
    unsigned below = 0, above = 0;
    for (unsigned i = 0; i < 3; ++i) {
        below += ground[i].y < level;
        above += ground[i].y > level;
    }
    if ((water && !below) || (!water && !above && below))
        return 0;

    unsigned count = 0;
    for (unsigned i = 0; i < 3; ++i) {
        const DesertSurfacePoint a = ground[i], b = ground[(i + 1) % 3];
        const float dy = a.y - level, next_dy = b.y - level;
        if (water ? dy <= 0 : dy >= 0)
            output[count++] = (DesertSurfacePoint){a.x, water ? level : a.y, a.z};
        if ((dy < 0 && next_dy > 0) || (dy > 0 && next_dy < 0)) {
            const float t = dy / (dy - next_dy);
            output[count++] = (DesertSurfacePoint){a.x + t * (b.x - a.x), level, a.z + t * (b.z - a.z)};
        }
    }
    return count;
}

#endif
