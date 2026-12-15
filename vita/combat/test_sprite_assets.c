#include "sprite_assets.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const unsigned char known_png[] = {
    137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 73, 72, 68, 82, 0, 0, 0, 2, 0, 0, 0, 2, 8,
    6, 0, 0, 0, 114, 182, 13, 36, 0, 0, 0, 20, 73, 68, 65, 84, 120, 156, 99, 248, 207, 192, 240, 31, 8,
    27, 24, 128, 52, 24, 0, 0, 68, 210, 9, 120, 182, 135, 35, 75, 0, 0, 0, 0, 73, 69, 78, 68, 174, 66,
    96, 130,
};

static void expect(bool condition, const char *what)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        exit(1);
    }
}

static void test_decode_known_rgba_png(void)
{
    unsigned width = 0, height = 0;
    unsigned char *pixels = NULL;
    expect(sprite_png_decode_rgba(known_png, sizeof known_png, &width, &height, &pixels), "decode 2x2 png");
    expect(width == 2 && height == 2, "decoded dimensions");
    const unsigned char expected[16] = {
        255, 0, 0, 255, 0, 255, 0, 128, 0, 0, 255, 255, 255, 255, 255, 255,
    };
    expect(memcmp(pixels, expected, sizeof expected) == 0, "decoded pixel bytes");
    free(pixels);
}

static void test_decode_rejects_garbage(void)
{
    unsigned char garbage[64];
    for (unsigned i = 0; i < sizeof garbage; ++i)
        garbage[i] = (unsigned char)(i * 7 + 1);
    unsigned width = 0, height = 0;
    unsigned char *pixels = NULL;
    expect(!sprite_png_decode_rgba(garbage, sizeof garbage, &width, &height, &pixels), "reject garbage");
    expect(pixels == NULL, "no allocation on failure");
}

static void test_decode_truncated_png(void)
{
    unsigned width = 0, height = 0;
    unsigned char *pixels = NULL;
    expect(!sprite_png_decode_rgba(known_png, 10, &width, &height, &pixels), "reject truncated png");
    expect(pixels == NULL, "no allocation on truncated failure");
}

static void test_projection_matches_scene_formula(void)
{
    float sx = 0, sy = 0;
    sprite_project(2, 1, 3, 0, 0, 23, 0, &sx, &sy);
    expect(fabsf(sx - 526.0f) < 1e-3f, "project x at zoom 23");
    expect(fabsf(sy - (272.0f + (0.68f * 3.0f - 0.73f * 1.0f) * 23.0f)) < 1e-2f, "project y at zoom 23");
    sprite_project(-1, 0, -2, 5, 7, 10.5f, 1.25f, &sx, &sy);
    expect(fabsf(sx - 417.0f) < 1e-3f, "project x with camera offset");
    expect(fabsf(sy - (272.0f + (0.68f * -9.0f - 0.73f * -1.25f) * 10.5f)) < 1e-2f, "project y with camera offset");
}

int main(void)
{
    test_decode_known_rgba_png();
    test_decode_rejects_garbage();
    test_decode_truncated_png();
    test_projection_matches_scene_formula();
    printf("test_sprite_assets: ok\n");
    return 0;
}