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

static unsigned ramp_tiles(const ForestMap *map)
{
    unsigned count = 0;
    for (int cell = 0; cell < FOREST_CELLS; ++cell)
        count += map->tiles[cell].ramp_x || map->tiles[cell].ramp_z;
    return count;
}

static void the_forest_style_is_the_default_generator(void)
{
    for (uint32_t seed = 1; seed <= 20; ++seed) {
        ForestMap plain, styled;
        forest_generate(&plain, seed);
        forest_generate_style(&styled, seed, FOREST_STYLE_FOREST);
        for (int cell = 0; cell < FOREST_CELLS; ++cell)
            assert(plain.tiles[cell].height == styled.tiles[cell].height &&
                   plain.tiles[cell].ramp_x == styled.tiles[cell].ramp_x &&
                   plain.tiles[cell].ramp_z == styled.tiles[cell].ramp_z);
    }
}

static void the_desert_style_keeps_the_maze_and_rolls_more_ramps(void)
{
    unsigned forest_ramps = 0, desert_ramps = 0;
    for (uint32_t seed = 1; seed <= 200; ++seed) {
        ForestMap forest, desert;
        forest_generate(&forest, seed);
        forest_generate_style(&desert, seed, FOREST_STYLE_DESERT);
        assert(forest.start == desert.start && forest.first == desert.first);
        int16_t routes[FOREST_CELLS];
        forest_routes(&desert, desert.start, routes);
        for (int cell = 0; cell < FOREST_CELLS; ++cell) {
            assert(forest.tiles[cell].passages == desert.tiles[cell].passages);
            int next = routes[cell];
            assert(next >= 0 && next < FOREST_CELLS);
            if (cell == desert.start)
                continue;
            float x = forest_center_x(cell), z = forest_center_z(cell);
            float dx = forest_center_x(next) - x, dz = forest_center_z(next) - z;
            assert(forest_can_move(&desert, x + dx * 0.49f, z + dz * 0.49f, x + dx * 0.51f, z + dz * 0.51f));
        }
        forest_ramps += ramp_tiles(&forest);
        desert_ramps += ramp_tiles(&desert);
    }
    assert(desert_ramps > forest_ramps + forest_ramps / 10);
}

int main(void)
{
    reference_layouts();
    surfaces_and_bounds();
    the_forest_style_is_the_default_generator();
    the_desert_style_keeps_the_maze_and_rolls_more_ramps();
}
