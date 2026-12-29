// The sprite probe's portable logic; see docs/vita-offline.md.
#ifndef SPRITE_PROBE_H
#define SPRITE_PROBE_H

#include <stdbool.h>
#include <stddef.h>

enum {
    PROBE_SCREEN_WIDTH = 960,
    PROBE_SCREEN_HEIGHT = 544,
    PROBE_TEXTURE_SIDE = 256,
    PROBE_TEXTURE_BYTES = PROBE_TEXTURE_SIDE * PROBE_TEXTURE_SIDE * 4,
    PROBE_TEXTURE_LIMIT = 256,
    PROBE_SWEEP_TEXTURES = 8,
    // Measured: each textured quad moves libvita2d's pool on by this much.
    PROBE_SPRITE_POOL_BYTES = 96,
    // Left in the pool for the HUD drawn after the sprites.
    PROBE_POOL_RESERVE = 64 * 1024,
};

typedef struct {
    bool burst, vsync, textured, forest;
    unsigned count, start_frame, textures, size;
    // GXM VDM ring size; 0 keeps libvita2d's default.
    unsigned ring_kib;
} ProbeConfig;

typedef struct {
    unsigned size_index, rung, lost_in_row;
    bool done;
} ProbeLadder;

void probe_config_parse(const char *text, ProbeConfig *config);
unsigned probe_capacity(size_t pool_free);
unsigned probe_ladder_size(const ProbeLadder *ladder);
unsigned probe_ladder_count(const ProbeLadder *ladder, unsigned capacity);
void probe_ladder_advance(ProbeLadder *ladder, unsigned capacity, bool lost);
bool probe_lost(const unsigned *interval_us, size_t n, bool vsync);
void probe_place(unsigned index, unsigned size, float *x, float *y);
void probe_texture(unsigned char *rgba, unsigned index);

#endif
