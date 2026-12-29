#include "sprite_probe.h"

#include <stdio.h>
#include <string.h>

static const unsigned rungs[] = {0, 64, 128, 256, 384, 512, 768, 1024, 1536, 2048, 3072, 4096, 6144, 8192};
static const unsigned sizes[] = {32, 192};
enum { RUNGS = sizeof rungs / sizeof rungs[0], SIZES = sizeof sizes / sizeof sizes[0] };

static unsigned clamp(unsigned value, unsigned low, unsigned high)
{
    return value < low ? low : value > high ? high : value;
}

void probe_config_parse(const char *text, ProbeConfig *config)
{
    *config = (ProbeConfig){.vsync = true, .textured = true, .count = 230, .textures = PROBE_SWEEP_TEXTURES, .size = 32};
    for (const char *line = text; *line; line += strcspn(line, "\n"), line += *line == '\n') {
        char key[16], value[16];
        unsigned number = 0;
        if (sscanf(line, "%15[a-z_]=%15[a-z0-9]", key, value) != 2)
            continue;
        sscanf(value, "%u", &number);
        if (!strcmp(key, "mode"))
            config->burst = !strcmp(value, "burst");
        else if (!strcmp(key, "scene"))
            config->forest = !strcmp(value, "forest");
        else if (!strcmp(key, "vsync"))
            config->vsync = number != 0;
        else if (!strcmp(key, "textured"))
            config->textured = number != 0;
        else if (!strcmp(key, "count"))
            config->count = number;
        else if (!strcmp(key, "ring_kib"))
            config->ring_kib = number;
        else if (!strcmp(key, "start_frame"))
            config->start_frame = number;
        else if (!strcmp(key, "textures"))
            config->textures = clamp(number, 1, PROBE_TEXTURE_LIMIT);
        else if (!strcmp(key, "size"))
            config->size = clamp(number, 1, PROBE_SCREEN_HEIGHT);
    }
}

unsigned probe_capacity(size_t pool_free)
{
    return pool_free <= PROBE_POOL_RESERVE ? 0 : (unsigned)((pool_free - PROBE_POOL_RESERVE) / PROBE_SPRITE_POOL_BYTES);
}

unsigned probe_ladder_size(const ProbeLadder *ladder)
{
    return sizes[ladder->size_index];
}

unsigned probe_ladder_count(const ProbeLadder *ladder, unsigned capacity)
{
    return ladder->rung < RUNGS && rungs[ladder->rung] < capacity ? rungs[ladder->rung] : capacity;
}

void probe_ladder_advance(ProbeLadder *ladder, unsigned capacity, bool lost)
{
    ladder->lost_in_row = lost ? ladder->lost_in_row + 1 : 0;
    const bool full = probe_ladder_count(ladder, capacity) == capacity;
    ++ladder->rung;
    if (!full && ladder->lost_in_row < 2)
        return;
    ladder->rung = ladder->lost_in_row = 0;
    if (ladder->size_index + 1 < SIZES)
        ++ladder->size_index;
    else
        ladder->done = true;
}

bool probe_lost(const unsigned *interval_us, size_t n, bool vsync)
{
    // Under v-sync a missed vblank doubles the interval, so the limit sits halfway to the next one.
    const unsigned limit = vsync ? 25000 : 16667;
    size_t over = 0;
    for (size_t i = 0; i < n; ++i)
        over += interval_us[i] > limit;
    return !n || over * 20 > n;
}

void probe_place(unsigned index, unsigned size, float *x, float *y)
{
    // Coprime strides spread the sprites over the free area without a visible lattice.
    *x = (float)((index * 373u) % (PROBE_SCREEN_WIDTH - size + 1));
    *y = (float)((index * 211u) % (PROBE_SCREEN_HEIGHT - size + 1));
}

void probe_texture(unsigned char *rgba, unsigned index)
{
    const int half = PROBE_TEXTURE_SIDE / 2;
    for (int y = 0; y < PROBE_TEXTURE_SIDE; ++y) {
        for (int x = 0; x < PROBE_TEXTURE_SIDE; ++x) {
            const int dx = x - half, dy = y - half;
            unsigned char *texel = rgba + (size_t)(y * PROBE_TEXTURE_SIDE + x) * 4;
            // A round cutout with a pattern, so about a fifth of each quad is transparent.
            texel[0] = (unsigned char)(index * 37 + x);
            texel[1] = (unsigned char)(index * 91 + y);
            texel[2] = (unsigned char)(index * 151 + (((x ^ y) & 16) ? 128 : 0));
            texel[3] = dx * dx + dy * dy < half * half ? 255 : 0;
        }
    }
}
