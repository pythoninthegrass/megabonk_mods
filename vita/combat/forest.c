#include "forest.h"

#include <math.h>

#define FOREST_EXTENT (FOREST_SIDE * FOREST_TILE_WIDTH)

typedef struct {
    int32_t values[56];
    unsigned head, tail;
} MazeRandom;

typedef struct {
    int16_t parent, child, sibling, height;
    int8_t slope;
} MazeNode;

typedef struct {
    int x, z;
} Direction;

static const Direction directions[] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};

static int32_t wrapped_subtract(int32_t left, int32_t right)
{
    int64_t difference = (int64_t)left - right;
    if (difference < INT32_MIN)
        difference += INT64_C(1) << 32;
    else if (difference > INT32_MAX)
        difference -= INT64_C(1) << 32;
    return (int32_t)difference;
}

static void random_seed(MazeRandom *rng, uint32_t seed)
{
    int32_t last = 161803398 - (int32_t)(seed & INT32_MAX), next = 1;
    rng->values[55] = last;
    for (unsigned i = 1; i < 55; ++i) {
        unsigned slot = 21 * i % 55;
        rng->values[slot] = next;
        next = wrapped_subtract(last, next);
        if (next < 0)
            next += INT32_MAX;
        last = rng->values[slot];
    }
    for (unsigned pass = 0; pass < 4; ++pass) {
        for (unsigned slot = 1; slot <= 55; ++slot) {
            int32_t value = wrapped_subtract(rng->values[slot], rng->values[1 + (slot + 30) % 55]);
            rng->values[slot] = value < 0 ? value + INT32_MAX : value;
        }
    }
    rng->head = 0;
    rng->tail = 21;
}

static double random_sample(MazeRandom *rng)
{
    rng->head = rng->head % 55 + 1;
    rng->tail = rng->tail % 55 + 1;
    int32_t value = wrapped_subtract(rng->values[rng->head], rng->values[rng->tail]);
    if (value == INT32_MAX)
        --value;
    if (value < 0)
        value += INT32_MAX;
    rng->values[rng->head] = value;
    return value * (1.0 / INT32_MAX);
}

int forest_neighbor(int cell, unsigned direction)
{
    int x = cell / FOREST_SIDE + directions[direction].x;
    int z = cell % FOREST_SIDE + directions[direction].z;
    if (x < 0 || x >= FOREST_SIDE || z < 0 || z >= FOREST_SIDE)
        return -1;
    return x * FOREST_SIDE + z;
}

static void carve(ForestMap *map, MazeNode nodes[FOREST_CELLS], uint32_t seed)
{
    MazeRandom rng;
    random_seed(&rng, seed);
    unsigned x = (unsigned)(random_sample(&rng) * FOREST_SIDE);
    unsigned z = (unsigned)(random_sample(&rng) * FOREST_SIDE);
    int cell = map->start = x * FOREST_SIDE + z;
    nodes[cell].parent = -1;
    while (cell >= 0) {
        unsigned choices[4], count = 0;
        for (unsigned i = 0; i < 4; ++i) {
            int next = forest_neighbor(cell, i);
            if (next >= 0 && nodes[next].parent == -2)
                choices[count++] = i;
        }
        if (!count) {
            cell = nodes[cell].parent;
            continue;
        }
        for (unsigned i = count - 1; i > 0; --i) {
            unsigned j = (unsigned)(random_sample(&rng) * (i + 1));
            unsigned value = choices[i];
            choices[i] = choices[j];
            choices[j] = value;
        }
        unsigned direction = choices[0];
        int next = forest_neighbor(cell, direction);
        map->tiles[cell].passages |= 1u << direction;
        map->tiles[next].passages |= 1u << ((direction + 2) % 4);
        nodes[next].parent = (int16_t)cell;
        int16_t *child = &nodes[cell].child;
        while (*child >= 0)
            child = &nodes[*child].sibling;
        *child = (int16_t)next;
        cell = next;
    }
    map->first = nodes[map->start].child;
}

static void terraces(ForestMap *map, MazeNode nodes[FOREST_CELLS], uint32_t seed, float ramp_chance)
{
    MazeRandom rng;
    random_seed(&rng, seed);
    int16_t pending[FOREST_CELLS];
    unsigned head = 0, tail = 0;
    int cell = map->start, height = 0;
    while (cell >= 0) {
        MazeNode *node = &nodes[cell];
        int next = node->child;
        ForestTile *tile = &map->tiles[cell];
        tile->height = (int16_t)height;
        int slope = 0;
        if (next >= 0 && nodes[next].sibling < 0 && node->parent >= 0 &&
            next - cell == cell - node->parent && random_sample(&rng) < ramp_chance) {
            slope = node->slope;
            if (!slope) {
                // Forest tier 1 uses zero flat-map bias; the reference still draws for the comparison.
                (void)random_sample(&rng);
                slope = height < 0 ? 1 : -1;
            }
            height += slope;
            if (slope < 0)
                tile->height = (int16_t)height;
            tile->ramp_x = (int8_t)(slope * (next / FOREST_SIDE - cell / FOREST_SIDE));
            tile->ramp_z = (int8_t)(slope * (next % FOREST_SIDE - cell % FOREST_SIDE));
        }
        node->height = (int16_t)height;
        for (int child = node->child; child >= 0; child = nodes[child].sibling) {
            nodes[child].slope = (int8_t)slope;
            if (child != node->child)
                pending[tail++] = (int16_t)child;
        }
        if (next < 0 && head < tail) {
            next = pending[head++];
            height = nodes[nodes[next].parent].height;
        }
        cell = next;
    }
}

void forest_generate(ForestMap *map, uint32_t seed)
{
    forest_generate_style(map, seed, FOREST_STYLE_FOREST);
}

void forest_generate_style(ForestMap *map, uint32_t seed, ForestStyle style)
{
    *map = (ForestMap){0};
    MazeNode nodes[FOREST_CELLS];
    for (int cell = 0; cell < FOREST_CELLS; ++cell)
        nodes[cell] = (MazeNode){.parent = -2, .child = -1, .sibling = -1};
    carve(map, nodes, seed);
    terraces(map, nodes, seed, style == FOREST_STYLE_DESERT ? 0.97f : 0.8f);
}

int forest_cell(float x, float z)
{
    if (!(x >= 0 && z >= 0 && x < FOREST_EXTENT && z < FOREST_EXTENT))
        return -1;
    return ((int)x / FOREST_TILE_WIDTH) * FOREST_SIDE + (int)z / FOREST_TILE_WIDTH;
}

float forest_center_x(int cell)
{
    return (cell / FOREST_SIDE + 0.5f) * FOREST_TILE_WIDTH;
}

float forest_center_z(int cell)
{
    return (cell % FOREST_SIDE + 0.5f) * FOREST_TILE_WIDTH;
}

float forest_tile_surface(const ForestMap *map, int cell, float x, float z)
{
    const ForestTile *tile = &map->tiles[cell];
    float height = tile->height;
    if (tile->ramp_x || tile->ramp_z)
        height += 0.5f + ((x - forest_center_x(cell)) * tile->ramp_x +
                         (z - forest_center_z(cell)) * tile->ramp_z) / FOREST_TILE_WIDTH;
    return height * FOREST_TILE_RISE;
}

float forest_surface(const ForestMap *map, float x, float z)
{
    int cell = forest_cell(x, z);
    return cell < 0 ? 0 : forest_tile_surface(map, cell, x, z);
}

// Surfaces on both sides of the shared edge between two adjacent cells; false when the cells are not adjacent.
static bool edge_surfaces(const ForestMap *map, int from, int to, float x, float z, float *near, float *far)
{
    if (from % FOREST_SIDE == to % FOREST_SIDE && (to - from == FOREST_SIDE || from - to == FOREST_SIDE))
        x = 0.5f * (forest_center_x(from) + forest_center_x(to));
    else if (from / FOREST_SIDE == to / FOREST_SIDE && (to - from == 1 || from - to == 1))
        z = 0.5f * (forest_center_z(from) + forest_center_z(to));
    else
        return false;
    *near = forest_tile_surface(map, from, x, z);
    *far = forest_tile_surface(map, to, x, z);
    return true;
}

bool forest_can_move(const ForestMap *map, float from_x, float from_z, float x, float z)
{
    int from = forest_cell(from_x, from_z), to = forest_cell(x, z);
    if (from < 0 || to < 0)
        return false;
    if (from == to)
        return true;
    float near, far;
    return edge_surfaces(map, from, to, x, z, &near, &far) && fabsf(near - far) < 0.01f;
}

bool forest_can_walk(const ForestMap *map, float from_x, float from_z, float x, float z, float feet)
{
    int from = forest_cell(from_x, from_z), to = forest_cell(x, z);
    if (from < 0 || to < 0)
        return false;
    if (from == to)
        return true;
    float near, far;
    return edge_surfaces(map, from, to, x, z, &near, &far) && (fabsf(near - far) < 0.01f || far < feet - 0.01f);
}

void forest_routes(const ForestMap *map, int target, int16_t next[FOREST_CELLS])
{
    for (int cell = 0; cell < FOREST_CELLS; ++cell)
        next[cell] = -1;
    if (target < 0 || target >= FOREST_CELLS)
        return;
    int16_t pending[FOREST_CELLS];
    unsigned head = 0, tail = 0;
    pending[tail++] = (int16_t)target;
    next[target] = (int16_t)target;
    while (head < tail) {
        int cell = pending[head++];
        for (unsigned direction = 0; direction < 4; ++direction) {
            if (!(map->tiles[cell].passages & (1u << direction)))
                continue;
            int near = forest_neighbor(cell, direction);
            if (near < 0 || next[near] >= 0)
                continue;
            next[near] = (int16_t)cell;
            pending[tail++] = (int16_t)near;
        }
    }
}
