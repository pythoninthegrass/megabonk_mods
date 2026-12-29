// Memory the offline preview's sprites may use; the arithmetic is in docs/vita-offline.md.
#ifndef SPRITE_BUDGET_H
#define SPRITE_BUDGET_H

#include <stddef.h>

// _newlib_heap_size_user, and the most the rest of the preview holds there (measured in Vita3K).
#define COMBAT_HEAP_BYTES (8u * 1024 * 1024)
#define SPRITE_HEAP_BASELINE_BYTES 237568u

// The app's CDRAM, less libvita2d's three 2 MiB display buffers and its 512 by 512 font atlas.
#define SPRITE_CDRAM_BYTES (112u * 1024 * 1024)
#define SPRITE_CDRAM_FIXED_BYTES (3u * 2 * 1024 * 1024 + 256u * 1024)

// libvita2d gives each texture its own CDRAM block: rows aligned to 8 texels, sizes rounded to 256 KiB.
static inline size_t sprite_texture_bytes(unsigned width, unsigned height)
{
    const size_t bytes = (size_t)((width + 7) & ~7u) * 4 * height;
    return (bytes + 0x3ffff) & ~(size_t)0x3ffff;
}

#endif
