#ifndef SPRITE_ASSETS_H
#define SPRITE_ASSETS_H

#include <stdbool.h>
#include <stddef.h>

bool sprite_png_decode_rgba(const void *data, size_t size, unsigned *width, unsigned *height, unsigned char **pixels);

// Mirrors the vertex() projection in render.c for the 960x544 screen.
void sprite_project(float px, float py, float pz, float center_x, float center_z, float zoom, float camera_height,
    float *sx, float *sy);

#endif