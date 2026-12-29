#include "test_alloc.h"

#include <stdlib.h>

typedef union {
    size_t size;
    max_align_t align;
} Header;

size_t test_live_bytes, test_peak_bytes;
unsigned test_live_blocks;

static void track(size_t added, size_t removed)
{
    test_live_bytes += added - removed;
    if (test_live_bytes > test_peak_bytes)
        test_peak_bytes = test_live_bytes;
}

void *test_malloc(size_t size)
{
    return test_realloc(NULL, size);
}

void *test_realloc(void *block, size_t size)
{
    Header *old = block ? (Header *)block - 1 : NULL;
    const size_t old_size = old ? old->size : 0;
    Header *next = realloc(old, sizeof *next + size);
    if (!next)
        return NULL;
    test_live_blocks += !old;
    next->size = size;
    track(size, old_size);
    return next + 1;
}

void test_free(void *block)
{
    if (!block)
        return;
    Header *old = (Header *)block - 1;
    --test_live_blocks;
    track(0, old->size);
    free(old);
}
