#include "forest_progress.h"

#include <stdio.h>
#include <string.h>

enum { SAVE_BYTES = 24, SAVE_PATH_BYTES = 1024 };

static uint32_t get_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

static void put_u32(uint8_t *bytes, uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        bytes[i] = (uint8_t)(value >> (8 * i));
}

static uint32_t checksum(const uint8_t bytes[SAVE_BYTES])
{
    uint32_t hash = UINT32_C(2166136261);
    for (unsigned i = 0; i < SAVE_BYTES - 4; ++i)
        hash = (hash ^ bytes[i]) * UINT32_C(16777619);
    return hash;
}

static bool slot_path(char path[SAVE_PATH_BYTES], const char *base, unsigned slot)
{
    int n = snprintf(path, SAVE_PATH_BYTES, "%s.%u", base, slot);
    return n > 0 && n < SAVE_PATH_BYTES;
}

static bool read_slot(const char *base, unsigned slot, ForestProgress *progress)
{
    char path[SAVE_PATH_BYTES];
    if (!slot_path(path, base, slot))
        return false;
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    uint8_t bytes[SAVE_BYTES];
    bool complete = fread(bytes, 1, sizeof bytes, file) == sizeof bytes && fgetc(file) == EOF && !ferror(file);
    if (fclose(file) || !complete || memcmp(bytes, "MFR1", 4) || get_u32(bytes + 20) != checksum(bytes))
        return false;
    ForestProgress loaded = {get_u32(bytes + 4), get_u32(bytes + 8), get_u32(bytes + 12), get_u32(bytes + 16)};
    if (!loaded.runs || loaded.clears > loaded.runs || !loaded.best_level)
        return false;
    *progress = loaded;
    return true;
}

static int newest_slot(const char *base, ForestProgress *progress)
{
    ForestProgress first, second;
    bool has_first = read_slot(base, 0, &first), has_second = read_slot(base, 1, &second);
    if (!has_first && !has_second)
        return -1;
    if (has_second && (!has_first || second.runs >= first.runs)) {
        *progress = second;
        return 1;
    }
    *progress = first;
    return 0;
}

void forest_progress_record(ForestProgress *progress, bool cleared, unsigned kills, unsigned level)
{
    if (progress->runs == UINT32_MAX)
        return;
    ++progress->runs;
    progress->clears += cleared;
    progress->kills = kills > UINT32_MAX - progress->kills ? UINT32_MAX : progress->kills + kills;
    if (level > progress->best_level)
        progress->best_level = level;
}

bool forest_progress_load(const char *base, ForestProgress *progress)
{
    return newest_slot(base, progress) >= 0;
}

bool forest_progress_store(const char *base, const ForestProgress *progress)
{
    ForestProgress saved;
    int newest = newest_slot(base, &saved);
    if (!progress->runs || !progress->best_level || progress->clears > progress->runs ||
        (newest >= 0 && progress->runs <= saved.runs))
        return false;
    char path[SAVE_PATH_BYTES];
    if (!slot_path(path, base, newest == 1 ? 0 : 1))
        return false;
    uint8_t bytes[SAVE_BYTES] = {'M', 'F', 'R', '1'};
    put_u32(bytes + 4, progress->runs);
    put_u32(bytes + 8, progress->clears);
    put_u32(bytes + 12, progress->kills);
    put_u32(bytes + 16, progress->best_level);
    put_u32(bytes + 20, checksum(bytes));
    FILE *file = fopen(path, "wb");
    if (!file)
        return false;
    bool complete = fwrite(bytes, 1, sizeof bytes, file) == sizeof bytes;
    return fclose(file) == 0 && complete;
}
