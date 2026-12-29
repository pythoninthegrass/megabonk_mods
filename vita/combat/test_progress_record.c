#include "forest_progress.h"
#include "content_data.h"

#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>

enum { FILE_MAX = 40000, UNLOCKED_BYTES = 64, FULL_BYTES = 37928 };

// Written by the MFR1 and MFR2 writers this format replaces; the last two come from a played emulator save.
static const char MFR1_NEWEST[] = "4d46523102000000010000001a0000000600000044e210aa";
static const char MFR1_OLDER[] = "4d46523101000000000000000700000003000000dedf4e80";
static const char MFR2_ALL_FLAGS[] = "4d465232280000000900000040e201001f000000ff1f00004101000001000000a2cb11ef";
static const char MFR2_NEWEST[] = "4d465232ac00000003000000950f00000c000000570000009f000000940400005de9e83f";
static const char MFR2_OLDER[] = "4d465232ab000000020000005a0f00000c000000170000009e000000930400006a30e19a";

static ForestProgress progress, loaded;

static const char *slot(const char *base, const char *suffix)
{
    static char path[4][512];
    static unsigned next;
    char *out = path[next++ % 4];
    snprintf(out, sizeof path[0], "%s%s", base, suffix);
    return out;
}

static void put_file(const char *path, const void *bytes, size_t size)
{
    FILE *file = fopen(path, "wb");
    assert(file && fwrite(bytes, 1, size, file) == size && fclose(file) == 0);
}

static size_t get_file(const char *path, uint8_t *bytes)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    size_t size = fread(bytes, 1, FILE_MAX, file);
    assert(fclose(file) == 0);
    return size;
}

static void put_hex(const char *path, const char *hex)
{
    uint8_t bytes[64];
    size_t size = strlen(hex) / 2;
    for (size_t i = 0; i < size; ++i) {
        unsigned value;
        assert(sscanf(hex + 2 * i, "%2x", &value) == 1);
        bytes[i] = (uint8_t)value;
    }
    put_file(path, bytes, size);
}

static bool file_is_hex(const char *path, const char *hex)
{
    static uint8_t bytes[FILE_MAX];
    size_t size = get_file(path, bytes);
    if (size != strlen(hex) / 2)
        return false;
    for (size_t i = 0; i < size; ++i) {
        unsigned value;
        if (sscanf(hex + 2 * i, "%2x", &value) != 1 || bytes[i] != value)
            return false;
    }
    return true;
}

static void seal(uint8_t *bytes, size_t size)
{
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0; i < size - 4; ++i)
        hash = (hash ^ bytes[i]) * UINT32_C(16777619);
    for (unsigned i = 0; i < 4; ++i)
        bytes[size - 4 + i] = (uint8_t)(hash >> (8 * i));
}

static void scalars_are(const ForestProgress *p, uint32_t runs, uint32_t clears, uint32_t kills, uint32_t best,
                        uint32_t flags, uint32_t silver)
{
    assert(p->runs == runs && p->clears == clears && p->kills == kills && p->best_level == best);
    assert(p->flags == flags && p->silver == silver);
}

static const ForestProgress *load(const char *base)
{
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load(base, &loaded));
    return &loaded;
}

static void mfr1_records_migrate_without_loss(const char *base)
{
    put_hex(slot(base, ".0"), MFR1_NEWEST);
    put_hex(slot(base, ".1"), MFR1_OLDER);
    scalars_are(load(base), 2, 1, 26, 6, 0, 0);
    assert(loaded.entry_count == 0);
    assert(forest_progress_store_offline(base, &loaded));
    scalars_are(load(base), 2, 1, 26, 6, 0, 0);
}

static void mfr2_records_migrate_and_the_old_files_are_left_alone(const char *base)
{
    put_hex(slot(base, ".0"), MFR2_NEWEST);
    put_hex(slot(base, ".1"), MFR2_OLDER);
    progress = *load(base);
    // The unlock flags move into entries as the record loads.
    scalars_are(&progress, 172, 3, 3989, 12, 0x43, 159);
    assert(progress.entry_count == 2 && progress.unlocks == (UNLOCK_CL4NK_QUEST | UNLOCK_CL4NK_OWNED));
    for (unsigned i = 0; i < 3; ++i) {
        ++progress.silver;
        assert(forest_progress_store_offline(base, &progress));
        scalars_are(load(base), 172, 3, 3989, 12, 0x43, 160 + i);
    }
    static uint8_t bytes[FILE_MAX];
    assert(get_file(slot(base, "3.0"), bytes) == UNLOCKED_BYTES && memcmp(bytes, "MFR3", 4) == 0);
    assert(get_file(slot(base, "3.1"), bytes) == UNLOCKED_BYTES && memcmp(bytes, "MFR3", 4) == 0);
    assert(file_is_hex(slot(base, ".0"), MFR2_NEWEST) && file_is_hex(slot(base, ".1"), MFR2_OLDER));
}

static void every_flag_bit_keeps_its_position(const char *base)
{
    put_hex(slot(base, ".1"), MFR2_ALL_FLAGS);
    scalars_are(load(base), 40, 9, 123456, 31, 0x17c3, 321);
    assert(loaded.entry_count == 4 && loaded.unlocks == 0x083c);
    assert(forest_progress_store_offline(base, &loaded));
    scalars_are(load(base), 40, 9, 123456, 31, 0x17c3, 321);
}

typedef void (*Visit)(ProgressKind kind, const char *name, uint32_t value);

#define EACH(table, kind, value)                                                                                       \
    for (unsigned i = 0; i < table##_COUNT; ++i)                                                                       \
    visit(kind, table[i].id, value)

static void each_catalog_entry(Visit visit)
{
    EACH(CONTENT_QUESTS, PROGRESS_QUEST, PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED);
    EACH(CONTENT_CHARACTERS, PROGRESS_CHARACTER, PROGRESS_OWNED);
    EACH(CONTENT_WEAPONS, PROGRESS_WEAPON, PROGRESS_OWNED | PROGRESS_OFF);
    EACH(CONTENT_TOMES, PROGRESS_TOME, PROGRESS_OFF);
    EACH(CONTENT_ITEMS, PROGRESS_ITEM, PROGRESS_OWNED);
    EACH(CONTENT_SHOP, PROGRESS_SHOP, 1 + i);
    for (unsigned i = 0; i < CONTENT_QUESTS_COUNT; ++i)
        if (*CONTENT_QUESTS[i].stat) {
            // Several quests share a stat, so every row writes the value of the first one that names it.
            unsigned first = 0;
            while (strcmp(CONTENT_QUESTS[first].stat, CONTENT_QUESTS[i].stat))
                ++first;
            const float shared = 500000.0f + first;
            uint32_t bits;
            memcpy(&bits, &shared, sizeof bits);
            visit(PROGRESS_STAT, CONTENT_QUESTS[i].stat, bits);
        }
}

static void set_entry(ProgressKind kind, const char *name, uint32_t value)
{
    assert(forest_progress_set_value(&progress, kind, name, value));
}

static void check_entry(ProgressKind kind, const char *name, uint32_t value)
{
    assert(forest_progress_value(&loaded, kind, name) == value);
}

static void the_full_catalog_round_trips_across_a_relaunch(const char *base, bool write)
{
    if (write) {
        progress = (ForestProgress){.runs = 7, .clears = 2, .kills = 90, .best_level = 11, .flags = 5, .silver = 40};
        each_catalog_entry(set_entry);
        assert(forest_progress_set_stat(&progress, "goldEarned", 2.5f));
        assert(progress.entry_count > 500 && progress.entry_count < PROGRESS_ENTRY_MAX);
        assert(forest_progress_store_offline(base, &progress));
        return;
    }
    load(base);
    scalars_are(&loaded, 7, 2, 90, 11, 1, 40);
    assert(forest_progress_stat(&loaded, "goldEarned") == 2.5f);
    assert(forest_progress_set_stat(&loaded, "goldEarned", 0));
    each_catalog_entry(check_entry);
}

static void entries_are_keyed_by_kind_and_name_and_zero_removes_them(void)
{
    memset(&progress, 0, sizeof progress);
    assert(forest_progress_value(&progress, PROGRESS_TOME, "Silver") == 0);
    assert(forest_progress_set_value(&progress, PROGRESS_TOME, "Silver", PROGRESS_OFF));
    assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Silver", 4));
    assert(forest_progress_value(&progress, PROGRESS_TOME, "Silver") == PROGRESS_OFF);
    assert(forest_progress_value(&progress, PROGRESS_SHOP, "Silver") == 4);
    assert(forest_progress_set_value(&progress, PROGRESS_TOME, "Silver", 0));
    assert(progress.entry_count == 1 && forest_progress_value(&progress, PROGRESS_SHOP, "Silver") == 4);
    assert(forest_progress_set_value(&progress, PROGRESS_ITEM, "Absent", 0) && progress.entry_count == 1);
}

static void name_and_capacity_limits_hold_at_the_largest_record(const char *base)
{
    memset(&progress, 0, sizeof progress);
    progress.runs = progress.best_level = 1;
    char name[PROGRESS_NAME_MAX + 2];
    memset(name, 'n', sizeof name);
    name[PROGRESS_NAME_MAX + 1] = '\0';
    assert(!forest_progress_set_value(&progress, PROGRESS_ITEM, name, 1));
    assert(!forest_progress_set_value(&progress, PROGRESS_ITEM, "", 1));
    name[PROGRESS_NAME_MAX] = '\0';
    for (unsigned i = 0; i < PROGRESS_ENTRY_MAX; ++i) {
        char digits[5];
        snprintf(digits, sizeof digits, "%04u", i);
        memcpy(name, digits, 4);
        assert(forest_progress_set_value(&progress, PROGRESS_ITEM, name, 1 + i));
    }
    assert(!forest_progress_set_value(&progress, PROGRESS_ITEM, "one more", 1));
    assert(forest_progress_set_value(&progress, PROGRESS_ITEM, name, 77) && progress.entry_count == PROGRESS_ENTRY_MAX);
    assert(forest_progress_store_offline(base, &progress));
    static uint8_t bytes[FILE_MAX];
    assert(get_file(slot(base, "3.1"), bytes) == FULL_BYTES);
    assert(load(base)->entry_count == PROGRESS_ENTRY_MAX);
    assert(forest_progress_value(&loaded, PROGRESS_ITEM, name) == 77);
}

static void entries_this_build_does_not_know_are_rewritten(const char *base)
{
    memset(&progress, 0, sizeof progress);
    assert(forest_progress_set_value(&progress, (ProgressKind)200, "FutureThing", 9));
    assert(forest_progress_set_value(&progress, PROGRESS_ITEM, "RemovedItem", PROGRESS_OWNED));
    assert(forest_progress_store_offline(base, &progress));
    progress = *load(base);
    ++progress.silver;
    assert(forest_progress_store_offline(base, &progress));
    load(base);
    assert(forest_progress_value(&loaded, (ProgressKind)200, "FutureThing") == 9);
    assert(forest_progress_value(&loaded, PROGRESS_ITEM, "RemovedItem") == PROGRESS_OWNED);
}

// Leaves silver 1 in slot 3.1 and silver 2 with one entry in the newer slot 3.0.
static size_t two_saves(const char *base, uint8_t *newest)
{
    memset(&progress, 0, sizeof progress);
    progress.silver = 1;
    assert(forest_progress_store_offline(base, &progress));
    progress.silver = 2;
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_clank", PROGRESS_QUEST_DONE));
    assert(forest_progress_store_offline(base, &progress));
    return get_file(slot(base, "3.0"), newest);
}

static void a_truncated_or_corrupt_slot_falls_back(const char *base)
{
    static uint8_t newest[FILE_MAX], bad[FILE_MAX];
    const size_t size = two_saves(base, newest);
    assert(load(base)->silver == 2);
    for (size_t length = 0; length < size; ++length) {
        put_file(slot(base, "3.0"), newest, length);
        assert(load(base)->silver == 1 && loaded.entry_count == 0);
    }
    for (size_t i = 0; i < size; ++i) {
        memcpy(bad, newest, size);
        bad[i] ^= 0x20;
        put_file(slot(base, "3.0"), bad, size);
        assert(load(base)->silver == 1);
    }
    memcpy(bad, newest, size);
    bad[size] = 0;
    put_file(slot(base, "3.0"), bad, size + 1);
    assert(load(base)->silver == 1);
}

// A valid checksum does not make a malformed entry table readable.
static void a_malformed_entry_table_is_rejected(const char *base)
{
    static uint8_t newest[FILE_MAX], bad[FILE_MAX];
    const size_t size = two_saves(base, newest);
    const struct {
        size_t offset;
        uint8_t value;
    } damage[] = {{32, 2}, {32, 0}, {33, 0xff}, {34, 1}, {37, 0}, {37, 200}, {37, 6}, {38, 0}};
    for (size_t i = 0; i < sizeof damage / sizeof *damage; ++i) {
        memcpy(bad, newest, size);
        bad[damage[i].offset] = damage[i].value;
        seal(bad, size);
        put_file(slot(base, "3.0"), bad, size);
        assert(load(base)->silver == 1);
    }
}

static void a_write_interrupted_partway_keeps_the_previous_save(const char *base)
{
    static uint8_t newest[FILE_MAX];
    two_saves(base, newest);
    progress.silver = 3;
    struct rlimit old, limit;
    assert(getrlimit(RLIMIT_FSIZE, &old) == 0);
    limit = old;
    limit.rlim_cur = 20;
    signal(SIGXFSZ, SIG_IGN);
    assert(setrlimit(RLIMIT_FSIZE, &limit) == 0);
    const bool stored = forest_progress_store_offline(base, &progress);
    assert(setrlimit(RLIMIT_FSIZE, &old) == 0);
    assert(!stored);
    assert(get_file(slot(base, "3.1"), newest) == 20);
    assert(load(base)->silver == 2);
    assert(forest_progress_store_offline(base, &progress));
    assert(load(base)->silver == 3);
}

static void unreadable_new_slots_fall_back_to_the_old_record(const char *base)
{
    put_hex(slot(base, ".0"), MFR2_NEWEST);
    put_file(slot(base, "3.0"), "MFR3", 4);
    put_file(slot(base, "3.1"), "", 0);
    scalars_are(load(base), 172, 3, 3989, 12, 0x43, 159);
}

static void a_newer_format_is_never_overwritten(const char *base)
{
    static uint8_t newest[FILE_MAX], after[FILE_MAX];
    two_saves(base, newest);
    static const char future[] = "MFR4 and whatever a later build puts here";
    for (unsigned newer = 0; newer < 2; ++newer) {
        const char *path = slot(base, newer ? "3.0" : "3.1");
        put_file(path, future, sizeof future);
        assert(load(base)->silver == (newer ? 1 : 2));
        assert(!forest_progress_store_offline(base, &loaded));
        assert(get_file(path, after) == sizeof future && !memcmp(after, future, sizeof future));
        assert(remove(path) == 0);
        two_saves(base, newest);
    }
}

static void invalid_totals_are_not_saved(const char *base)
{
    memset(&progress, 0, sizeof progress);
    progress.clears = 1;
    assert(!forest_progress_store_offline(base, &progress));
    progress.runs = 1;
    assert(!forest_progress_store_offline(base, &progress));
    assert(!forest_progress_load(base, &loaded));
}

int main(int argc, char **argv)
{
    assert(argc >= 3);
    const char *only = argc > 3 ? argv[3] : NULL;
    const char *dir = argv[1];
    static char base[256];
    snprintf(base, sizeof base, "%s/relaunch", dir);
    if (!strcmp(argv[2], "read")) {
        the_full_catalog_round_trips_across_a_relaunch(base, false);
        return 0;
    }
    if (!only || !strcmp(only, "full_catalog"))
        the_full_catalog_round_trips_across_a_relaunch(base, true);
    if (!only || !strcmp(only, "keys"))
        entries_are_keyed_by_kind_and_name_and_zero_removes_them();
#define CASE(test)                                                                                                     \
    if (!only || !strcmp(only, #test)) {                                                                               \
        snprintf(base, sizeof base, "%s/" #test, dir);                                                                 \
        test(base);                                                                                                    \
    }
    CASE(mfr1_records_migrate_without_loss);
    CASE(mfr2_records_migrate_and_the_old_files_are_left_alone);
    CASE(every_flag_bit_keeps_its_position);
    CASE(name_and_capacity_limits_hold_at_the_largest_record);
    CASE(entries_this_build_does_not_know_are_rewritten);
    CASE(a_truncated_or_corrupt_slot_falls_back);
    CASE(a_malformed_entry_table_is_rejected);
    CASE(a_write_interrupted_partway_keeps_the_previous_save);
    CASE(unreadable_new_slots_fall_back_to_the_old_record);
    CASE(a_newer_format_is_never_overwritten);
    CASE(invalid_totals_are_not_saved);
    puts("progress record ok");
    return 0;
}
