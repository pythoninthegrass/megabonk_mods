#ifndef COMBAT_FOREST_H
#define COMBAT_FOREST_H

#ifdef COMBAT_OFFLINE
#define FOREST_APP_NAME "megabonk-vita-offline"
#else
#define FOREST_APP_NAME "megabonk-forest"
#endif

#include <stdbool.h>
#include <stdint.h>

enum { FOREST_SIDE = 15, FOREST_CELLS = FOREST_SIDE * FOREST_SIDE,
       FOREST_TILE_WIDTH = 8, FOREST_TILE_RISE = 4 };

typedef struct {
    int16_t height;
    int8_t ramp_x, ramp_z;
    uint8_t passages;
} ForestTile;

typedef struct {
    ForestTile tiles[FOREST_CELLS];
    int16_t start, first;
} ForestMap;

typedef enum { FOREST_STYLE_FOREST, FOREST_STYLE_DESERT } ForestStyle;

void forest_generate(ForestMap *map, uint32_t seed);
// Same maze as forest_generate; the desert style rolls more straight corridors into ramps.
void forest_generate_style(ForestMap *map, uint32_t seed, ForestStyle style);
int forest_cell(float x, float z);
int forest_neighbor(int cell, unsigned direction);
float forest_center_x(int cell);
float forest_center_z(int cell);
float forest_tile_surface(const ForestMap *map, int cell, float x, float z);
float forest_surface(const ForestMap *map, float x, float z);
bool forest_can_move(const ForestMap *map, float from_x, float from_z, float x, float z);
// The player rule: forest_can_move, or a step down to a surface below the feet.
bool forest_can_walk(const ForestMap *map, float from_x, float from_z, float x, float z, float feet);
void forest_routes(const ForestMap *map, int target, int16_t next[FOREST_CELLS]);

#endif
