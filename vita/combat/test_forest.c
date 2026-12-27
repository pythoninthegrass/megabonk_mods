#include "forest.h"

#include <assert.h>
#include <math.h>

static uint32_t hash_tile(uint32_t hash, ForestTile tile)
{
    int fields[] = {tile.height, tile.ramp_x, tile.ramp_z, tile.passages};
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; ++i)
        hash = (hash ^ (uint8_t)fields[i]) * UINT32_C(16777619);
    return hash;
}

static void reference_layouts(void)
{
    static const struct { uint32_t seed; int start, first; uint32_t hash; } expected[] = {
        {0, 162, 177, UINT32_C(0xe0750d9e)},
        {42, 152, 167, UINT32_C(0xf2766503)},
        {424242, 109, 110, UINT32_C(0x7a17c163)},
        {2147483646, 52, 51, UINT32_C(0xdc4453f9)},
    };
    for (unsigned i = 0; i < sizeof expected / sizeof expected[0]; ++i) {
        ForestMap map;
        forest_generate(&map, expected[i].seed);
        assert(map.start == expected[i].start && map.first == expected[i].first);
        uint32_t hash = UINT32_C(2166136261);
        int16_t routes[FOREST_CELLS];
        forest_routes(&map, map.start, routes);
        for (int cell = 0; cell < FOREST_CELLS; ++cell) {
            hash = hash_tile(hash, map.tiles[cell]);
            int next = routes[cell];
            assert(next >= 0 && next < FOREST_CELLS);
            if (cell == map.start)
                continue;
            float x = forest_center_x(cell), z = forest_center_z(cell);
            float dx = forest_center_x(next) - x, dz = forest_center_z(next) - z;
            assert(fabsf(dx) + fabsf(dz) == FOREST_TILE_WIDTH);
            assert(forest_can_move(&map, x + dx * 0.49f, z + dz * 0.49f,
                                  x + dx * 0.51f, z + dz * 0.51f));
        }
        assert(hash == expected[i].hash);
    }
}

static void surfaces_and_bounds(void)
{
    ForestMap map = {0};
    const float half = FOREST_TILE_WIDTH * 0.5f;
    assert(forest_cell(half, half) == 0);
    assert(forest_cell(-1, half) == -1);
    assert(forest_cell(NAN, half) == -1);
    assert(!forest_can_move(&map, half, half, -1, half));
    map.tiles[FOREST_SIDE] = (ForestTile){.height = 1};
    assert(!forest_can_move(&map, FOREST_TILE_WIDTH - 0.1f, half, FOREST_TILE_WIDTH + 0.1f, half));
    map.tiles[0].ramp_x = 1;
    assert(forest_surface(&map, half, half) == FOREST_TILE_RISE * 0.5f);
    assert(forest_can_move(&map, FOREST_TILE_WIDTH - 0.1f, half, FOREST_TILE_WIDTH + 0.1f, half));
}

int main(void)
{
    reference_layouts();
    surfaces_and_bounds();
}
