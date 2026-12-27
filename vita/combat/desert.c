#include "consistent_random.h"
#include "desert.h"

#include <math.h>

#define OCTAVES 2
#define LACUNARITY 3.0f
#define HEIGHT_MULTIPLIER 11.0f
#define MESH_HEIGHT_SCALE 8.0f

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
}
