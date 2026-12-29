// Heap accounting for the sprite fixtures: compile the loader with -Dmalloc=test_malloc and friends.
#ifndef TEST_ALLOC_H
#define TEST_ALLOC_H

#include <stddef.h>

void *test_malloc(size_t size);
void *test_realloc(void *block, size_t size);
void test_free(void *block);

extern size_t test_live_bytes, test_peak_bytes;
extern unsigned test_live_blocks;

#endif
