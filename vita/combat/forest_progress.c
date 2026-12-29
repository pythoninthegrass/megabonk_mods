#include "forest_progress.h"

#include <stdio.h>
#include <string.h>

enum { SAVE_BYTES = 24, SAVE_PATH_BYTES = 1024 };
#ifdef COMBAT_OFFLINE
enum { OFFLINE_SAVE_BYTES = 36, MAX_SAVE_BYTES = OFFLINE_SAVE_BYTES };
// MFR3: the MFR2 scalars, an entry count, then entries of kind, name length, name and value, then the checksum.
enum { RECORD_HEADER_BYTES = 36, ENTRY_FIXED_BYTES = 6 };
enum { RECORD_MAX_BYTES = RECORD_HEADER_BYTES + PROGRESS_ENTRY_MAX * (ENTRY_FIXED_BYTES + PROGRESS_NAME_MAX) + 4 };
// The entry table is too large for the Vita stack.
#define SCRATCH static
#else
enum { MAX_SAVE_BYTES = SAVE_BYTES };
#define SCRATCH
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
    SCRATCH ForestProgress loaded;
    memset(&loaded, 0, sizeof loaded);
    loaded.runs = get_u32(bytes + 4);
    loaded.clears = get_u32(bytes + 8);
    loaded.kills = get_u32(bytes + 12);
    loaded.best_level = get_u32(bytes + 16);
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
    SCRATCH ForestProgress first, second;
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

#ifdef COMBAT_OFFLINE
static uint8_t record[RECORD_MAX_BYTES];

// The entry bit behind each unlock.
static const struct {
    uint32_t unlock, bit;
    ProgressKind kind;
    const char *name;
} UNLOCKS[] = {
    {UNLOCK_CL4NK_QUEST, PROGRESS_QUEST_DONE, PROGRESS_QUEST, "a_clank"},
    {UNLOCK_CL4NK_CLAIMED, PROGRESS_QUEST_CLAIMED, PROGRESS_QUEST, "a_clank"},
    {UNLOCK_CL4NK_OWNED, PROGRESS_OWNED, PROGRESS_CHARACTER, "Cl4nk"},
    {UNLOCK_DESERT, PROGRESS_QUEST_DONE, PROGRESS_QUEST, "a_desert"},
    {UNLOCK_GRAVEYARD, PROGRESS_QUEST_DONE, PROGRESS_QUEST, "a_graveyard"},
};
enum { UNLOCK_COUNT = sizeof UNLOCKS / sizeof *UNLOCKS };

static void note_unlocks(ForestProgress *progress, uint8_t kind, const char *name, uint32_t value)
{
    for (unsigned i = 0; i < UNLOCK_COUNT; ++i) {
        if (UNLOCKS[i].kind != kind || strcmp(UNLOCKS[i].name, name))
            continue;
        if (value & UNLOCKS[i].bit)
            progress->unlocks |= UNLOCKS[i].unlock;
        else
            progress->unlocks &= ~UNLOCKS[i].unlock;
    }
}

// Moves a flag-only unlock into its entry; a full table leaves the flag for a later load.
static void convert_unlock_flags(ForestProgress *progress)
{
    for (unsigned i = 0; i < UNLOCK_COUNT; ++i) {
        const uint32_t value = forest_progress_value(progress, UNLOCKS[i].kind, UNLOCKS[i].name);
        if ((progress->flags & UNLOCKS[i].unlock) &&
            forest_progress_set_value(progress, UNLOCKS[i].kind, UNLOCKS[i].name, value | UNLOCKS[i].bit))
            progress->flags &= ~UNLOCKS[i].unlock;
    }
}

static bool record_path(char path[SAVE_PATH_BYTES], const char *base, unsigned slot)
{
    int n = snprintf(path, SAVE_PATH_BYTES, "%s3.%u", base, slot);
    return n > 0 && n < SAVE_PATH_BYTES;
}

// Returns false for a malformed record; fills progress only when it is given.
static bool parse_record(unsigned size, ForestProgress *progress)
{
    if (size < RECORD_HEADER_BYTES + 4 || size > RECORD_MAX_BYTES || memcmp(record, "MFR3", 4) != 0 ||
        get_u32(record + size - 4) != checksum(record, size))
        return false;
    const uint32_t runs = get_u32(record + 4), clears = get_u32(record + 8), best = get_u32(record + 16);
    const unsigned count = record[32] | record[33] << 8;
    if (!get_u32(record + 28) || clears > runs || (runs && !best) || count > PROGRESS_ENTRY_MAX || record[34] ||
        record[35])
        return false;
    if (progress) {
        memset(progress, 0, sizeof *progress);
        progress->runs = runs;
        progress->clears = clears;
        progress->kills = get_u32(record + 12);
        progress->best_level = best;
        progress->flags = get_u32(record + 20);
        progress->silver = get_u32(record + 24);
        progress->entry_count = count;
    }
    unsigned at = RECORD_HEADER_BYTES;
    const unsigned end = size - 4;
    for (unsigned i = 0; i < count; ++i) {
        if (end - at < ENTRY_FIXED_BYTES)
            return false;
        const unsigned length = record[at + 1];
        if (!length || length > PROGRESS_NAME_MAX || end - at < ENTRY_FIXED_BYTES + length ||
            memchr(record + at + 2, 0, length))
            return false;
        if (progress) {
            progress->entries[i].kind = record[at];
            memcpy(progress->entries[i].name, record + at + 2, length);
            progress->entries[i].value = get_u32(record + at + 2 + length);
            note_unlocks(progress, record[at], progress->entries[i].name, progress->entries[i].value);
        }
        at += ENTRY_FIXED_BYTES + length;
    }
    return at == end;
}

// Reads a slot into the record buffer and returns its size, or 0 when there is nothing to use.
static unsigned read_record(const char *base, unsigned slot, bool *newer)
{
    char path[SAVE_PATH_BYTES];
    if (!record_path(path, base, slot))
        return 0;
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    const unsigned size = (unsigned)fread(record, 1, sizeof record, file);
    const bool complete = fgetc(file) == EOF && !ferror(file);
    if (newer && size >= 4 && memcmp(record, "MFR", 3) == 0 && record[3] > '3' && record[3] <= '9')
        *newer = true;
    if (fclose(file) || !complete)
        return 0;
    return parse_record(size, NULL) ? size : 0;
}

// The slot holding the latest valid record, or -1.
static int newest_record(const char *base, uint32_t *sequence, bool *newer)
{
    int newest = -1;
    for (unsigned slot = 0; slot < 2; ++slot)
        if (read_record(base, slot, newer) && (newest < 0 || get_u32(record + 28) >= *sequence)) {
            newest = (int)slot;
            *sequence = get_u32(record + 28);
        }
    return newest;
}

static bool load_record(const char *base, ForestProgress *progress)
{
    uint32_t sequence = 0;
    const int newest = newest_record(base, &sequence, NULL);
    if (newest < 0)
        return false;
    const unsigned size = read_record(base, (unsigned)newest, NULL);
    return size && parse_record(size, progress);
}
#endif

bool forest_progress_load(const char *base, ForestProgress *progress)
{
    uint32_t sequence;
#ifdef COMBAT_OFFLINE
    if (!load_record(base, progress) && newest_slot(base, progress, &sequence) < 0)
        return false;
    convert_unlock_flags(progress);
    return true;
#else
    return newest_slot(base, progress, &sequence) >= 0;
#endif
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
    (void)sequence;
    put_u32(bytes + size - 4, checksum(bytes, size));
    FILE *file = fopen(path, "wb");
    if (!file)
        return false;
    bool complete = fwrite(bytes, 1, size, file) == size;
    return fclose(file) == 0 && complete;
}

bool forest_progress_store(const char *base, const ForestProgress *progress)
{
    SCRATCH ForestProgress saved;
    uint32_t sequence;
    int newest = newest_slot(base, &saved, &sequence);
    if (!progress->runs || !progress->best_level || progress->clears > progress->runs ||
        (newest >= 0 && progress->runs <= saved.runs))
        return false;
    return write_slot(base, newest, progress, SAVE_BYTES, progress->runs);
}

#ifdef COMBAT_OFFLINE
static unsigned encode_record(const ForestProgress *progress, uint32_t sequence)
{
    memcpy(record, "MFR3", 4);
    put_u32(record + 4, progress->runs);
    put_u32(record + 8, progress->clears);
    put_u32(record + 12, progress->kills);
    put_u32(record + 16, progress->best_level);
    put_u32(record + 20, progress->flags);
    put_u32(record + 24, progress->silver);
    put_u32(record + 28, sequence);
    put_u32(record + 32, progress->entry_count);
    unsigned at = RECORD_HEADER_BYTES;
    for (unsigned i = 0; i < progress->entry_count; ++i) {
        const ProgressEntry *entry = &progress->entries[i];
        const unsigned length = (unsigned)strlen(entry->name);
        record[at] = entry->kind;
        record[at + 1] = (uint8_t)length;
        memcpy(record + at + 2, entry->name, length);
        put_u32(record + at + 2 + length, entry->value);
        at += ENTRY_FIXED_BYTES + length;
    }
    put_u32(record + at, checksum(record, at + 4));
    return at + 4;
}

// Only the MFR3 slots are written, so an MFR2 build keeps its own save.
bool forest_progress_store_offline(const char *base, const ForestProgress *progress)
{
    if (progress->clears > progress->runs || (progress->runs && !progress->best_level) ||
        progress->entry_count > PROGRESS_ENTRY_MAX)
        return false;
    uint32_t sequence = 0;
    bool newer = false;
    const int newest = newest_record(base, &sequence, &newer);
    // A later format in either slot belongs to a later build.
    if (newer)
        return false;
    if (newest < 0) {
        SCRATCH ForestProgress old;
        // Leaves the sequence at 0 when there is no old record either.
        newest_slot(base, &old, &sequence);
    }
    char path[SAVE_PATH_BYTES];
    if (sequence == UINT32_MAX || !record_path(path, base, newest == 1 ? 0 : 1))
        return false;
    const unsigned size = encode_record(progress, sequence + 1);
    FILE *file = fopen(path, "wb");
    if (!file)
        return false;
    bool complete = fwrite(record, 1, size, file) == size;
    return fclose(file) == 0 && complete;
}

static int find_entry(const ForestProgress *progress, ProgressKind kind, const char *name)
{
    for (unsigned i = 0; i < progress->entry_count; ++i)
        if (progress->entries[i].kind == kind && !strcmp(progress->entries[i].name, name))
            return (int)i;
    return -1;
}

uint32_t forest_progress_value(const ForestProgress *progress, ProgressKind kind, const char *name)
{
    const int at = find_entry(progress, kind, name);
    return at < 0 ? 0 : progress->entries[at].value;
}

bool forest_progress_set_value(ForestProgress *progress, ProgressKind kind, const char *name, uint32_t value)
{
    const size_t length = strlen(name);
    if (!length || length > PROGRESS_NAME_MAX)
        return false;
    const int at = find_entry(progress, kind, name);
    if (at >= 0) {
        if (value)
            progress->entries[at].value = value;
        else
            progress->entries[at] = progress->entries[--progress->entry_count];
    } else if (value) {
        if (progress->entry_count >= PROGRESS_ENTRY_MAX)
            return false;
        ProgressEntry *entry = &progress->entries[progress->entry_count++];
        entry->kind = (uint8_t)kind;
        memcpy(entry->name, name, length + 1);
        entry->value = value;
    }
    note_unlocks(progress, (uint8_t)kind, name, value);
    return true;
}

// Stat counters are floats, as the game's MyStat.value is.
float forest_progress_stat(const ForestProgress *progress, const char *name)
{
    const uint32_t bits = forest_progress_value(progress, PROGRESS_STAT, name);
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

bool forest_progress_set_stat(ForestProgress *progress, const char *name, float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return forest_progress_set_value(progress, PROGRESS_STAT, name, bits);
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
        if (!(progress->unlocks & UNLOCK_DESERT) || tier > 2)
            return false;
        return tier == 0 || (progress->flags & forest_progress_clear_flag(PROGRESS_MAP_DESERT, tier - 1));
    case PROGRESS_MAP_GRAVEYARD: return tier == 0 && (progress->unlocks & UNLOCK_GRAVEYARD);
    }
    return false;
}

void forest_progress_add_silver(ForestProgress *progress, unsigned silver)
{
    progress->silver += silver > UINT32_MAX - progress->silver ? UINT32_MAX - progress->silver : silver;
}

bool forest_progress_claim_cl4nk(ForestProgress *progress)
{
    if (!(progress->unlocks & UNLOCK_CL4NK_QUEST) || (progress->unlocks & UNLOCK_CL4NK_CLAIMED) ||
        !forest_progress_set_value(progress, PROGRESS_QUEST, "a_clank",
                                   PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED))
        return false;
    forest_progress_add_silver(progress, 2);
    return true;
}

bool forest_progress_buy_cl4nk(ForestProgress *progress)
{
    if (!(progress->unlocks & UNLOCK_CL4NK_QUEST) || (progress->unlocks & UNLOCK_CL4NK_OWNED) ||
        progress->silver < FOREST_CL4NK_PRICE ||
        !forest_progress_set_value(progress, PROGRESS_CHARACTER, "Cl4nk",
                                   forest_progress_value(progress, PROGRESS_CHARACTER, "Cl4nk") | PROGRESS_OWNED))
        return false;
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
