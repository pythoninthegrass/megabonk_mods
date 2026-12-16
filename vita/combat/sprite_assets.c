#include "sprite_assets.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

bool sprite_png_decode_rgba(const void *data, size_t size, unsigned *width, unsigned *height, unsigned char **pixels)
{
    int w = 0, h = 0, channels = 0;
    unsigned char *rgba = stbi_load_from_memory(data, (int)size, &w, &h, &channels, 4);
    if (!rgba)
        return false;
    *width = (unsigned)w;
    *height = (unsigned)h;
    *pixels = rgba;
    return true;
}

void sprite_project(float px, float py, float pz, float center_x, float center_z, float zoom, float camera_height,
    float *sx, float *sy)
{
    const float y = py - camera_height;
    *sx = 480.0f + (px - center_x) * zoom;
    *sy = 272.0f + (0.68f * (pz - center_z) - 0.73f * y) * zoom;
}