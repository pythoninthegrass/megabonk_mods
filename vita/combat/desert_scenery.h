#ifndef COMBAT_DESERT_SCENERY_H
#define COMBAT_DESERT_SCENERY_H

#include "camera.h"
#include "desert.h"

typedef enum {
    DESERT_PROP_BUSH, DESERT_PROP_CACTUS_1, DESERT_PROP_CACTUS_2,
    DESERT_PROP_TREE_1, DESERT_PROP_TREE_2, DESERT_PROP_KINDS,
} DesertPropKind;

enum { DESERT_PROP_BUSHES = 300, DESERT_PROP_CACTI = 120, DESERT_PROP_TREES_MAX = 50,
       DESERT_PROP_CAPACITY = DESERT_PROP_BUSHES + DESERT_PROP_CACTI + DESERT_PROP_TREES_MAX };
typedef struct { float x, z, scale; DesertPropKind kind; } DesertProp;

unsigned desert_scenery_place(const DesertMap *map, uint32_t seed, unsigned stage,
    DesertProp props[DESERT_PROP_CAPACITY]);
bool desert_scenery_visible(float x, float y, float width, float height);

#endif
