#include "consistent_random.h"
#include "desert.h"

#include <math.h>
#include <string.h>

#define OCTAVES 2
#define LACUNARITY 3.0f
#define HEIGHT_MULTIPLIER 11.0f
#define MESH_HEIGHT_SCALE 8.0f
#define MESH_WIDTH_SCALE 4.0f
#define PC_UNITS_PER_WORLD 2.9f
#define CENTER ((DESERT_SIDE - 1) / 2)
#define MAX_SLOPE_DEGREES 45.0f
#define BOSS_NEAR 30.0f
#define BOSS_FAR 60.0f
#define BOSS_SLOPE_DEGREES 15.0f

typedef struct {
    float scale, noise_scale, persistence;
} DesertStage;

static const DesertStage stages[DESERT_STAGES] = {{1.0f, 100, 0.4f}, {1.1f, 100, 0.4f}, {1.2f, 40, 0.5f}};

// Ken Perlin's reference permutation.
static const uint8_t permutation[256] = {
    151, 160, 137, 91, 90, 15, 131, 13, 201, 95, 96, 53, 194, 233, 7, 225, 140, 36, 103, 30, 69, 142, 8, 99, 37, 240,
    21, 10, 23, 190, 6, 148, 247, 120, 234, 75, 0, 26, 197, 62, 94, 252, 219, 203, 117, 35, 11, 32, 57, 177, 33, 88,
    237, 149, 56, 87, 174, 20, 125, 136, 171, 168, 68, 175, 74, 165, 71, 134, 139, 48, 27, 166, 77, 146, 158, 231, 83,
    111, 229, 122, 60, 211, 133, 230, 220, 105, 92, 41, 55, 46, 245, 40, 244, 102, 143, 54, 65, 25, 63, 161, 1, 216,
    80, 73, 209, 76, 132, 187, 208, 89, 18, 169, 200, 196, 135, 130, 116, 188, 159, 86, 164, 100, 109, 198, 173, 186,
    3, 64, 52, 217, 226, 250, 124, 123, 5, 202, 38, 147, 118, 126, 255, 82, 85, 212, 207, 206, 59, 227, 47, 16, 58,
    17, 182, 189, 28, 42, 223, 183, 170, 213, 119, 248, 152, 2, 44, 154, 163, 70, 221, 153, 101, 155, 167, 43, 172, 9,
    129, 22, 39, 253, 19, 98, 108, 110, 79, 113, 224, 232, 178, 185, 112, 104, 218, 246, 97, 228, 251, 34, 242, 193,
    238, 210, 144, 12, 191, 179, 162, 241, 81, 51, 145, 235, 249, 14, 239, 107, 49, 192, 214, 31, 181, 199, 106, 157,
    184, 84, 204, 176, 115, 121, 50, 45, 127, 4, 150, 254, 138, 236, 205, 93, 222, 114, 67, 29, 24, 72, 243, 141, 128,
    195, 78, 66, 215, 61, 156, 180};

static unsigned hash(unsigned index)
{
    return permutation[index & 255];
}

static float fade(float t)
{
    return ((t * 6.0f - 15.0f) * t + 10.0f) * (t * t * t);
}

static float gradient(unsigned value, float x, float y)
{
    const unsigned h = value & 15;
    float u = h < 8 ? x : y;
    float v = h < 4 ? y : h == 12 || h == 14 ? x : 0;
    return (h & 1 ? -u : u) + (h & 2 ? -v : v);
}

static float mix(float from, float to, float amount)
{
    return (to - from) * amount + from;
}

float desert_perlin(float x, float y)
{
    x = fabsf(x);
    y = fabsf(y);
    const int cell_x = (int)x, cell_y = (int)y;
    const float fx = fminf(x - (float)cell_x, 1.0f), fy = fminf(y - (float)cell_y, 1.0f);
    const unsigned a = hash((unsigned)cell_x & 255) + ((unsigned)cell_y & 255);
    const unsigned b = hash(((unsigned)cell_x & 255) + 1) + ((unsigned)cell_y & 255);
    const float u = fade(fx), v = fade(fy);
    const float near = mix(gradient(hash(hash(a)), fx, fy), gradient(hash(hash(b)), fx - 1, fy), u);
    const float far = mix(gradient(hash(hash(a + 1)), fx, fy - 1), gradient(hash(hash(b + 1)), fx - 1, fy - 1), u);
    return (mix(near, far, v) + 0.69f) / 1.483f;
}

// TerrainDesert.heightCurve: time, value and tangent per key, unweighted, clamped outside.
static const float curve[][3] = {{0.001260f, 0.000966f, 1.8899f}, {0.07179f, 0.10134f, 0.11407f},
                                 {0.33453f, 0.11087f, 0.11798f}, {0.83125f, 0.57267f, -0.005949f}};

float desert_curve(float noise)
{
    const unsigned keys = sizeof curve / sizeof curve[0];
    if (noise <= curve[0][0])
        return curve[0][1];
    for (unsigned i = 1; i < keys; ++i) {
        if (noise > curve[i][0])
            continue;
        const float *from = curve[i - 1], *to = curve[i];
        const float span = to[0] - from[0], t = (noise - from[0]) / span;
        const float t2 = t * t, t3 = t2 * t;
        return (2 * t3 - 3 * t2 + 1) * from[1] + (t3 - 2 * t2 + t) * from[2] * span +
               (t3 - t2) * to[2] * span + (-2 * t3 + 3 * t2) * to[1];
    }
    return curve[keys - 1][1];
}

// Random.Next(-100000, 100000), as the float the generator stores it in.
static float octave_offset(ConsistentRandom *rng)
{
    return (float)((int)(consistent_random_sample(rng) * 200000.0) - 100000);
}

void desert_noise(float noise[DESERT_VERTICES], uint32_t seed, unsigned stage)
{
    const DesertStage *settings = &stages[stage];
    ConsistentRandom rng;
    consistent_random_seed(&rng, seed);
    float offset_x[OCTAVES], offset_y[OCTAVES];
    for (unsigned octave = 0; octave < OCTAVES; ++octave) {
        offset_x[octave] = octave_offset(&rng);
        offset_y[octave] = octave_offset(&rng);
    }

    const float half = DESERT_SIDE * 0.5f;
    float low = INFINITY, high = -INFINITY;
    for (unsigned row = 0; row < DESERT_SIDE; ++row) {
        for (unsigned column = 0; column < DESERT_SIDE; ++column) {
            float amplitude = 1, frequency = 1, height = 0;
            for (unsigned octave = 0; octave < OCTAVES; ++octave) {
                const float x = ((float)column - half) / settings->noise_scale * frequency + offset_x[octave];
                const float y = ((float)row - half) / settings->noise_scale * frequency + offset_y[octave];
                const float perlin = desert_perlin(x, y);
                height += (perlin + perlin - 1) * amplitude;
                amplitude *= settings->persistence;
                frequency *= LACUNARITY;
            }
            noise[column + row * DESERT_SIDE] = height;
            low = fminf(low, height);
            high = fmaxf(high, height);
        }
    }
    for (unsigned i = 0; i < DESERT_VERTICES; ++i)
        noise[i] = high == low ? 0 : fminf(fmaxf((noise[i] - low) / (high - low), 0), 1);
}

void desert_generate(DesertMap *map, uint32_t seed, unsigned stage)
{
    map->scale = stages[stage].scale;
    desert_noise(map->height, seed, stage);
    for (unsigned i = 0; i < DESERT_VERTICES; ++i)
        map->height[i] = desert_curve(map->height[i]) * HEIGHT_MULTIPLIER * (MESH_HEIGHT_SCALE * map->scale);
    desert_flood(map);
}

static float spacing(const DesertMap *map)
{
    return MESH_WIDTH_SCALE * map->scale / PC_UNITS_PER_WORLD;
}

float desert_column_x(const DesertMap *map, int column)
{
    return (float)(column - CENTER) * spacing(map);
}

float desert_row_z(const DesertMap *map, int row)
{
    return (float)(row - CENTER) * spacing(map);
}

float desert_half_extent(const DesertMap *map)
{
    return desert_column_x(map, DESERT_SIDE - 1);
}

bool desert_inside(const DesertMap *map, float x, float z)
{
    const float edge = desert_half_extent(map);
    return fabsf(x) <= edge && fabsf(z) <= edge;
}

typedef struct {
    float base, along_x, along_z, fx, fz;
} Triangle;

// The triangle under a point, as a base height and its rise across one cell, in PC units.
static Triangle triangle_at(const DesertMap *map, float x, float z)
{
    const float limit = DESERT_SIDE - 1;
    const float u = fminf(fmaxf(x / spacing(map) + CENTER, 0), limit);
    const float v = fminf(fmaxf(z / spacing(map) + CENTER, 0), limit);
    const int column = (int)fminf(u, limit - 1), row = (int)fminf(v, limit - 1);
    const float *corner = &map->height[column + row * DESERT_SIDE];
    const float h00 = corner[0], h10 = corner[1], h01 = corner[DESERT_SIDE], h11 = corner[DESERT_SIDE + 1];
    const float fx = u - (float)column, fz = v - (float)row;
    if (fz > fx)
        return (Triangle){h00, h11 - h01, h01 - h00, fx, fz};
    return (Triangle){h00, h10 - h00, h11 - h10, fx, fz};
}

float desert_surface(const DesertMap *map, float x, float z)
{
    const Triangle t = triangle_at(map, x, z);
    return (t.base + t.along_x * t.fx + t.along_z * t.fz) / PC_UNITS_PER_WORLD;
}

float desert_slope_degrees(const DesertMap *map, float x, float z)
{
    const Triangle t = triangle_at(map, x, z);
    const float run = spacing(map) * PC_UNITS_PER_WORLD;
    return atanf(sqrtf(t.along_x * t.along_x + t.along_z * t.along_z) / run) * (180.0f / 3.14159265f);
}

bool desert_can_walk(const DesertMap *map, float x, float z, float feet)
{
    return !desert_inside(map, x, z) || desert_surface(map, x, z) <= feet + 0.0001f ||
           desert_slope_degrees(map, x, z) <= MAX_SLOPE_DEGREES;
}

float desert_clear_fraction(const DesertMap *map, const float from[3], const float to[3], float radius)
{
    enum { SAMPLES = 48 };
    for (int i = 1; i <= SAMPLES; ++i) {
        const float t = (float)i / SAMPLES;
        const float x = from[0] + (to[0] - from[0]) * t, z = from[2] + (to[2] - from[2]) * t;
        const float y = from[1] + (to[1] - from[1]) * t;
        if (desert_inside(map, x, z) && y - radius < desert_surface(map, x, z))
            return (float)(i - 1) / SAMPLES;
    }
    return 1;
}

// Grid neighbors joined by a mesh edge, including the mesh's diagonal.
static const int EDGES[][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}};
enum { EDGE_COUNT = sizeof EDGES / sizeof EDGES[0] };

// The vertex across one mesh edge, or -1 off the grid; rise is the climb a 45 degree edge would have.
static int across(const DesertMap *map, int at, unsigned edge, float *rise)
{
    const int column = at % DESERT_SIDE + EDGES[edge][0], row = at / DESERT_SIDE + EDGES[edge][1];
    if (column < 0 || column >= DESERT_SIDE || row < 0 || row >= DESERT_SIDE)
        return -1;
    const float run = spacing(map) * PC_UNITS_PER_WORLD;
    *rise = EDGES[edge][0] && EDGES[edge][1] ? run * 1.41421356f : run;
    return column + row * DESERT_SIDE;
}

// Marks every vertex joined to the start by edges walkable both ways, and returns how many.
static int flood_level(DesertMap *map, int start, uint8_t mark)
{
    static int queue[DESERT_VERTICES];
    int head = 0, tail = 0;
    queue[tail++] = start;
    map->reachable[start] = mark;
    while (head < tail) {
        const int at = queue[head++];
        for (unsigned edge = 0; edge < EDGE_COUNT; ++edge) {
            float rise;
            const int next = across(map, at, edge, &rise);
            if (next < 0 || map->reachable[next] || fabsf(map->height[next] - map->height[at]) > rise)
                continue;
            map->reachable[next] = mark;
            queue[tail++] = next;
        }
    }
    return tail;
}

void desert_flood(DesertMap *map)
{
    // Walk out from the center, downhill included, to the first ground that opens onto most of the map.
    static int queue[DESERT_VERTICES];
    static uint8_t seen[DESERT_VERTICES];
    memset(seen, 0, sizeof seen);
    memset(map->reachable, 0, sizeof map->reachable);
    int head = 0, tail = 0;
    uint8_t mark = 0, open = 0;
    queue[tail++] = CENTER + CENTER * DESERT_SIDE;
    seen[queue[0]] = 1;
    while (head < tail && !open) {
        const int at = queue[head++];
        if (!map->reachable[at]) {
            mark = mark < UINT8_MAX - 1 ? mark + 1 : mark;
            if (flood_level(map, at, mark) > DESERT_VERTICES / 2)
                open = mark;
        }
        for (unsigned edge = 0; edge < EDGE_COUNT; ++edge) {
            float rise;
            const int next = across(map, at, edge, &rise);
            if (next < 0 || seen[next] || map->height[next] - map->height[at] > rise)
                continue;
            seen[next] = 1;
            queue[tail++] = next;
        }
    }
    // With no open ground at all, keep the pocket around the center.
    if (!open) {
        memset(map->reachable, 0, sizeof map->reachable);
        flood_level(map, CENTER + CENTER * DESERT_SIDE, open = 1);
    }
    for (int i = 0; i < DESERT_VERTICES; ++i)
        map->reachable[i] = map->reachable[i] == open;
}

bool desert_reachable(const DesertMap *map, float x, float z)
{
    if (!desert_inside(map, x, z))
        return false;
    const int column = (int)lroundf(x / spacing(map)) + CENTER, row = (int)lroundf(z / spacing(map)) + CENTER;
    return map->reachable[column + row * DESERT_SIDE];
}

static bool group_reachable(const DesertMap *map, const float (*offsets)[2], unsigned count, float x, float z)
{
    for (unsigned i = 0; i < count; ++i)
        if (!desert_reachable(map, x + offsets[i][0], z + offsets[i][1]))
            return false;
    return true;
}

void desert_place(const DesertMap *map, const float (*offsets)[2], unsigned count, float anchor[2])
{
    if (group_reachable(map, offsets, count, anchor[0], anchor[1]))
        return;
    float best = INFINITY, x = anchor[0], z = anchor[1];
    for (int row = 0; row < DESERT_SIDE; ++row) {
        const float dz = desert_row_z(map, row) - anchor[1];
        for (int column = 0; column < DESERT_SIDE; ++column) {
            const float dx = desert_column_x(map, column) - anchor[0];
            const float distance = dx * dx + dz * dz;
            if (distance < best &&
                group_reachable(map, offsets, count, desert_column_x(map, column), desert_row_z(map, row))) {
                best = distance;
                x = desert_column_x(map, column);
                z = desert_row_z(map, row);
            }
        }
    }
    anchor[0] = x;
    anchor[1] = z;
}

static bool boss_candidate(const DesertMap *map, int column, int row)
{
    const float x = desert_column_x(map, column), z = desert_row_z(map, row);
    const float distance = sqrtf(x * x + z * z);
    return distance >= BOSS_NEAR && distance <= BOSS_FAR && map->reachable[column + row * DESERT_SIDE] &&
           desert_slope_degrees(map, x, z) <= BOSS_SLOPE_DEGREES;
}

void desert_boss_spot(const DesertMap *map, uint32_t seed, float spot[2])
{
    unsigned count = 0;
    for (int row = 0; row < DESERT_SIDE; ++row)
        for (int column = 0; column < DESERT_SIDE; ++column)
            count += boss_candidate(map, column, row);
    ConsistentRandom rng;
    consistent_random_seed(&rng, seed);
    unsigned pick = (unsigned)(consistent_random_sample(&rng) * count);
    for (int row = 0; row < DESERT_SIDE; ++row)
        for (int column = 0; column < DESERT_SIDE; ++column)
            if (boss_candidate(map, column, row) && !pick--) {
                spot[0] = desert_column_x(map, column);
                spot[1] = desert_row_z(map, row);
                return;
            }
    // No level ground in the band: stand it at the center of a reachable patch.
    static const float here[][2] = {{0, 0}};
    spot[0] = BOSS_NEAR;
    spot[1] = 0;
    desert_place(map, here, 1, spot);
}
