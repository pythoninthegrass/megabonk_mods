#include "asset_loader.h"
#include "test_alloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expect(bool condition, const char *what)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        exit(1);
    }
}

typedef struct {
    unsigned count;
    char slots[ASSET_SPRITE_CAPACITY + 1][ASSET_SLOT_LEN];
    const char *only;
} Seen;

static bool wanted(const char *slot, void *context)
{
    const Seen *seen = context;
    return !seen->only || strcmp(slot, seen->only) == 0;
}

// The sprite handed over must be the only allocation alive: the file, the manifest and every earlier sprite are gone.
static void upload(const SpriteTexture *sprite, void *context)
{
    Seen *seen = context;
    expect(test_live_blocks == 1, "one sprite held at a time");
    expect(test_live_bytes == (size_t)sprite->width * sprite->height * 4, "only its pixels are held");
    expect(seen->count < ASSET_SPRITE_CAPACITY + 1, "no more sprites than the table holds");
    snprintf(seen->slots[seen->count++], ASSET_SLOT_LEN, "%s", sprite->slot);
}

int main(int argc, char **argv)
{
    expect(argc == 2, "usage: test_sprite_stream <planned set directory>");
    static Seen seen;
    const int loaded = asset_loader_stream(argv[1], wanted, upload, &seen);
    expect(loaded == 230 && seen.count == 230, "the whole planned set loads");
    expect(strcmp(seen.slots[0], "character.planned_00") == 0, "manifest order, first");
    expect(strcmp(seen.slots[229], "deco.tree") == 0, "manifest order, last");
    expect(test_live_blocks == 0, "nothing stays on the heap");

    memset(&seen, 0, sizeof seen);
    seen.only = "weapon.sword";
    test_peak_bytes = 0;
    expect(asset_loader_stream(argv[1], wanted, upload, &seen) == 1, "only wanted slots load");
    expect(strcmp(seen.slots[0], "weapon.sword") == 0 && test_live_blocks == 0, "the wanted slot");

    memset(&seen, 0, sizeof seen);
    expect(asset_loader_stream("missing-directory", wanted, upload, &seen) == 0, "no manifest, no sprites");
    printf("test_sprite_stream: ok\n");
    return 0;
}
