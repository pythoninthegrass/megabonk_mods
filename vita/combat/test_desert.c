#include "desert.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#define FLAT (0.69f / 1.483f)

static float noise[DESERT_VERTICES], other[DESERT_VERTICES];
static DesertMap map;

static void perlin_is_flat_on_the_lattice_and_mirrors_and_repeats(void)
{
    assert(desert_perlin(0, 0) == FLAT && desert_perlin(7, 31) == FLAT);
    assert(desert_perlin(-3.25f, 9.5f) == desert_perlin(3.25f, 9.5f));
    assert(desert_perlin(3.25f, -9.5f) == desert_perlin(3.25f, 9.5f));
    assert(desert_perlin(3.25f, 9.5f) == desert_perlin(259.25f, 265.5f));
    assert(desert_perlin(3.25f, 9.5f) != FLAT);
}

static void curve_passes_through_its_keys_and_clamps_outside_them(void)
{
    static const float keys[][2] = {{0.001260f, 0.000966f}, {0.07179f, 0.10134f},
                                    {0.33453f, 0.11087f}, {0.83125f, 0.57267f}};
    for (unsigned i = 0; i < 4; ++i)
        assert(fabsf(desert_curve(keys[i][0]) - keys[i][1]) < 0.00001f);
    assert(desert_curve(0) == desert_curve(keys[0][0]));
    assert(desert_curve(1) == desert_curve(keys[3][0]));
}

static void noise_spans_zero_to_one_and_follows_the_seed_and_stage(void)
{
    desert_noise(noise, 424242, 0);
    float low = 1, high = 0;
    for (unsigned i = 0; i < DESERT_VERTICES; ++i) {
        low = fminf(low, noise[i]);
        high = fmaxf(high, noise[i]);
    }
    assert(low == 0 && high == 1);
    desert_noise(other, 424242, 1);
    assert(!memcmp(noise, other, sizeof noise));
    desert_noise(other, 424242, 2);
    assert(memcmp(noise, other, sizeof noise));
    desert_noise(other, 424243, 0);
    assert(memcmp(noise, other, sizeof noise));
}

static void heights_apply_the_curve_and_the_stage_scale(void)
{
    static const float scales[] = {1.0f, 1.1f, 1.2f};
    for (unsigned stage = 0; stage < DESERT_STAGES; ++stage) {
        desert_noise(noise, 7, stage);
        desert_generate(&map, 7, stage);
        assert(map.scale == scales[stage]);
        for (unsigned i = 0; i < DESERT_VERTICES; i += 97)
            assert(map.height[i] == desert_curve(noise[i]) * 11.0f * (8.0f * scales[stage]));
    }
}

int main(void)
{
    perlin_is_flat_on_the_lattice_and_mirrors_and_repeats();
    curve_passes_through_its_keys_and_clamps_outside_them();
    noise_spans_zero_to_one_and_follows_the_seed_and_stage();
    heights_apply_the_curve_and_the_stage_scale();
    return 0;
}
