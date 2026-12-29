// Fails when an art directory would fall back to graybox or exceed the preview's heap or texture budget.
#include "asset_loader.h"
#include "sprite_budget.h"
#include "test_alloc.h"

#include <stdio.h>
#include <stdlib.h>

enum { COUNT_LIMIT = 4 * ASSET_SPRITE_CAPACITY };

static size_t texture_bytes;

static bool wanted(const char *slot, void *context)
{
    (void)slot;
    (void)context;
    return true;
}

static void upload(const SpriteTexture *sprite, void *context)
{
    (void)context;
    texture_bytes += sprite_texture_bytes(sprite->width, sprite->height);
}

static int manifest_entries(const char *directory)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%s", directory, ASSET_MANIFEST_NAME);
    static char json[1 << 20];
    static AssetEntry entries[COUNT_LIMIT];
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    const size_t size = fread(json, 1, sizeof json, file);
    fclose(file);
    return asset_parse_manifest(json, size, entries, COUNT_LIMIT);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: test_sprite_budget <art directory>\n");
        return 2;
    }
    const int entries = manifest_entries(argv[1]);
    const int loaded = asset_loader_stream(argv[1], wanted, upload, NULL);
    const size_t heap_budget = COMBAT_HEAP_BYTES - SPRITE_HEAP_BASELINE_BYTES;
    const size_t texture_budget = SPRITE_CDRAM_BYTES - SPRITE_CDRAM_FIXED_BYTES;
    printf("entries=%d loaded=%d heap_peak=%zu heap_budget=%zu texture=%zu texture_budget=%zu\n", entries, loaded,
           test_peak_bytes, heap_budget, texture_bytes, texture_budget);
    int failed = 0;
    if (entries > ASSET_SPRITE_CAPACITY)
        failed = printf("FAIL: capacity: %d entries, the table holds %d\n", entries, ASSET_SPRITE_CAPACITY);
    if (loaded <= 0 || loaded < entries)
        failed = printf("FAIL: fallback: %d of %d entries loaded\n", loaded, entries);
    if (test_peak_bytes > heap_budget)
        failed = printf("FAIL: heap budget\n");
    if (texture_bytes > texture_budget)
        failed = printf("FAIL: texture budget\n");
    return failed ? 1 : 0;
}
