#include "forest_progress.h"

#include <stdio.h>
#include <string.h>

enum { SAVE_BYTES = 24, SAVE_PATH_BYTES = 1024 };
#ifdef COMBAT_OFFLINE
enum { OFFLINE_SAVE_BYTES = 36, MAX_SAVE_BYTES = OFFLINE_SAVE_BYTES };
#else
enum { MAX_SAVE_BYTES = SAVE_BYTES };
#endif

static uint32_t get_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

static void put_u32(uint8_t *bytes, uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        bytes[i] = (uint8_t)(value >> (8 * i));
}

static uint32_t checksum(const uint8_t *bytes, unsigned size)
{
    uint32_t hash = UINT32_C(2166136261);
    for (unsigned i = 0; i < size - 4; ++i)
        hash = (hash ^ bytes[i]) * UINT32_C(16777619);
    return hash;
}

static bool slot_path(char path[SAVE_PATH_BYTES], const char *base, unsigned slot)
{
    int n = snprintf(path, SAVE_PATH_BYTES, "%s.%u", base, slot);
    return n > 0 && n < SAVE_PATH_BYTES;
}

static bool read_slot(const char *base, unsigned slot, ForestProgress *progress, uint32_t *sequence)
{
    char path[SAVE_PATH_BYTES];
    if (!slot_path(path, base, slot))
        return false;
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    uint8_t bytes[MAX_SAVE_BYTES];
    unsigned size = (unsigned)fread(bytes, 1, sizeof bytes, file);
    bool complete = fgetc(file) == EOF && !ferror(file);
    if (fclose(file) || !complete)
        return false;
    bool legacy = size == SAVE_BYTES && memcmp(bytes, "MFR1", 4) == 0;
#ifdef COMBAT_OFFLINE
    bool offline = size == OFFLINE_SAVE_BYTES && memcmp(bytes, "MFR2", 4) == 0;
#else
    bool offline = false;
#endif
    if ((!legacy && !offline) || get_u32(bytes + size - 4) != checksum(bytes, size))
        return false;
    ForestProgress loaded = {.runs = get_u32(bytes + 4), .clears = get_u32(bytes + 8),
                             .kills = get_u32(bytes + 12), .best_level = get_u32(bytes + 16)};
    *sequence = loaded.runs;
#ifdef COMBAT_OFFLINE
    if (offline) {
        loaded.flags = get_u32(bytes + 20);
        loaded.silver = get_u32(bytes + 24);
        *sequence = get_u32(bytes + 28);
    }
#endif
    if (!*sequence || (legacy && !loaded.runs) || loaded.clears > loaded.runs ||
        (loaded.runs && !loaded.best_level))
        return false;
    *progress = loaded;
    return true;
}

static int newest_slot(const char *base, ForestProgress *progress, uint32_t *sequence)
{
    ForestProgress first, second;
    uint32_t first_sequence, second_sequence;
    bool has_first = read_slot(base, 0, &first, &first_sequence);
    bool has_second = read_slot(base, 1, &second, &second_sequence);
    if (!has_first && !has_second)
        return -1;
    if (has_second && (!has_first || second_sequence >= first_sequence)) {
        *progress = second;
        *sequence = second_sequence;
        return 1;
    }
    *progress = first;
    *sequence = first_sequence;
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
    uint32_t sequence;
    return newest_slot(base, progress, &sequence) >= 0;
}

static bool write_slot(const char *base, int newest, const ForestProgress *progress, unsigned size, uint32_t sequence)
{
    char path[SAVE_PATH_BYTES];
    if (!slot_path(path, base, newest == 1 ? 0 : 1))
        return false;
    uint8_t bytes[MAX_SAVE_BYTES] = {'M', 'F', 'R', '1'};
    put_u32(bytes + 4, progress->runs);
    put_u32(bytes + 8, progress->clears);
    put_u32(bytes + 12, progress->kills);
    put_u32(bytes + 16, progress->best_level);
#ifdef COMBAT_OFFLINE
    if (size == OFFLINE_SAVE_BYTES) {
        bytes[3] = '2';
        put_u32(bytes + 20, progress->flags);
        put_u32(bytes + 24, progress->silver);
        put_u32(bytes + 28, sequence);
    }
#else
    (void)sequence;
#endif
    put_u32(bytes + size - 4, checksum(bytes, size));
    FILE *file = fopen(path, "wb");
    if (!file)
        return false;
    bool complete = fwrite(bytes, 1, size, file) == size;
    return fclose(file) == 0 && complete;
}

bool forest_progress_store(const char *base, const ForestProgress *progress)
{
    ForestProgress saved;
    uint32_t sequence;
    int newest = newest_slot(base, &saved, &sequence);
    if (!progress->runs || !progress->best_level || progress->clears > progress->runs ||
        (newest >= 0 && progress->runs <= saved.runs))
        return false;
    return write_slot(base, newest, progress, SAVE_BYTES, progress->runs);
}

#ifdef COMBAT_OFFLINE
bool forest_progress_store_offline(const char *base, const ForestProgress *progress)
{
    ForestProgress saved;
    uint32_t sequence = 0;
    int newest = newest_slot(base, &saved, &sequence);
    if (sequence == UINT32_MAX || progress->clears > progress->runs || (progress->runs && !progress->best_level))
        return false;
    return write_slot(base, newest, progress, OFFLINE_SAVE_BYTES, sequence + 1);
}

bool forest_progress_tier_unlocked(const ForestProgress *progress, unsigned tier)
{
    switch (tier) {
    case 0: return true;
    case 1: return (progress->flags & FOREST_TIER_1_CLEAR) != 0;
    case 2: return (progress->flags & FOREST_TIER_2_CLEAR) != 0;
    default: return false;
    }
}

uint32_t forest_progress_clear_flag(ProgressMap map, unsigned tier)
{
    static const uint32_t forest[] = {FOREST_TIER_1_CLEAR, FOREST_TIER_2_CLEAR, FOREST_TIER_3_CLEAR};
    static const uint32_t desert[] = {DESERT_TIER_1_CLEAR, DESERT_TIER_2_CLEAR, DESERT_TIER_3_CLEAR};
    switch (map) {
    case PROGRESS_MAP_FOREST: return tier < 3 ? forest[tier] : 0;
    case PROGRESS_MAP_DESERT: return tier < 3 ? desert[tier] : 0;
    case PROGRESS_MAP_GRAVEYARD: return tier == 0 ? GRAVEYARD_CLEAR : 0;
    }
    return 0;
}

uint32_t forest_progress_run_clear_flag(ProgressMap map, unsigned tier, unsigned stage, bool boss_defeated)
{
    return boss_defeated && stage == tier ? forest_progress_clear_flag(map, tier) : 0;
}

bool forest_progress_slice_unlocked(const ForestProgress *progress, ProgressMap map, unsigned tier)
{
    switch (map) {
    case PROGRESS_MAP_FOREST: return forest_progress_tier_unlocked(progress, tier);
    case PROGRESS_MAP_DESERT:
        if (!(progress->flags & FOREST_DESERT_QUEST) || tier > 2)
            return false;
        return tier == 0 || (progress->flags & forest_progress_clear_flag(PROGRESS_MAP_DESERT, tier - 1));
    case PROGRESS_MAP_GRAVEYARD: return tier == 0 && (progress->flags & GRAVEYARD_QUEST);
    }
    return false;
}

bool forest_progress_desert_quest_met(bool is_cl4nk, ProgressMap map, unsigned tier, unsigned stage)
{
    return is_cl4nk && map == PROGRESS_MAP_FOREST && tier == 1 && stage == 1;
}

bool forest_progress_graveyard_quest_met(ProgressMap map, unsigned tier, bool grave_boss_defeated)
{
    return map == PROGRESS_MAP_DESERT && tier == 1 && grave_boss_defeated;
}

void forest_progress_add_silver(ForestProgress *progress, unsigned silver)
{
    progress->silver += silver > UINT32_MAX - progress->silver ? UINT32_MAX - progress->silver : silver;
}

bool forest_progress_claim_cl4nk(ForestProgress *progress)
{
    if (!(progress->flags & FOREST_CL4NK_QUEST) || (progress->flags & FOREST_CL4NK_CLAIMED))
        return false;
    progress->flags |= FOREST_CL4NK_CLAIMED;
    forest_progress_add_silver(progress, 2);
    return true;
}

bool forest_progress_buy_cl4nk(ForestProgress *progress)
{
    if (!(progress->flags & FOREST_CL4NK_QUEST) || (progress->flags & FOREST_CL4NK_OWNED) ||
        progress->silver < FOREST_CL4NK_PRICE)
        return false;
    progress->flags |= FOREST_CL4NK_OWNED;
    progress->silver -= FOREST_CL4NK_PRICE;
    return true;
}
#endif

#ifdef COMBAT_OFFLINE
const MapPalette *map_palette(ProgressMap map)
{
    static const MapPalette forest = {0xff506844, 0xff4c6240, 0xff454932, 0xff343529};
    static const MapPalette desert = {0xff78b4d2, 0xff6fa9c8, 0xff3f6c96, 0xff9bcbe6};
    return map == PROGRESS_MAP_DESERT ? &desert : &forest;
}
#endif
