#include "combat.h"
#include "shop.h"
#include "unlocks.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static ForestProgress progress, loaded;
static Combat game;

// Written by the preview's record writer before there was a shop: 600 silver, CL4NK and the Silver tome bought.
static const char PRE_SHOP_RECORD[] =
    "4d4652330900000002000000e110000011000000010000005802000001000000050000000207615f636c616e6b030000000305436c346e6b"
    "01000000050653696c76657201000000010472756e730000e04001056b696c6c7300088745aea04a55";
// An MFR2 save from a played emulator session: 159 silver.
static const char MFR2_RECORD[] = "4d465232ac00000003000000950f00000c000000570000009f000000940400005de9e83f";

static void reset(void)
{
    memset(&progress, 0, sizeof progress);
    progress.runs = 1;
    progress.best_level = 1;
}

static void complete(const char *quest)
{
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, quest, PROGRESS_QUEST_DONE));
}

static void complete_every_gate(void)
{
    static const char *const gates[] = {"a_refresh",    "a_skip",      "a_banish",  "a_weaponSlots", "a_weaponSlots2",
                                        "a_tomeSlots",  "a_tomeSlots2", "a_boombox", "a_toggler"};
    for (unsigned i = 0; i < sizeof gates / sizeof *gates; ++i)
        complete(gates[i]);
}

static const struct {
    const char *name, *gate, *stored;
    unsigned max, count;
    unsigned prices[20];
    bool refundable, pending;
} CATALOG[SHOP_ENTRY_COUNT] = {
    [SHOP_SILVER] = {"Silver Gain", NULL, "Silver", 20, 20,
                     {5, 11, 18, 25, 32, 40, 49, 59, 70, 82, 97, 113, 133, 156, 184, 217, 258, 307, 368, 442},
                     false, false},
    [SHOP_REFRESH] = {"Refresh", "a_refresh", "Refresh", 6, 6, {8, 15, 24, 33, 43, 55}, true, false},
    [SHOP_SKIP] = {"Skip", "a_skip", "Skip", 6, 6, {8, 15, 24, 33, 43, 55}, true, false},
    [SHOP_BANISH] = {"Banish", "a_banish", "Banish", 6, 6, {8, 15, 24, 33, 43, 55}, true, false},
    [SHOP_WEAPONS] = {"Weapon Slots", "a_weaponSlots", "Weapons", 2, 2, {25, 125}, true, false},
    [SHOP_TOMES] = {"Tome Slots", "a_tomeSlots", "Tomes", 2, 2, {35, 135}, true, false},
    [SHOP_BOOMBOX] = {"Boombox", "a_boombox", "Boombox", 1, 1, {5}, false, true},
    [SHOP_TOGGLER] = {"Toggler", "a_toggler", "Toggler", 1, 1, {50}, false, true},
};

static unsigned level_of(ShopEntry entry)
{
    return forest_progress_value(&progress, PROGRESS_SHOP, CATALOG[entry].stored);
}

static void every_entry_has_the_catalog_prices_and_rules(void)
{
    reset();
    complete_every_gate();
    for (unsigned entry = 0; entry < SHOP_ENTRY_COUNT; ++entry) {
        const ShopRow row = shop_row(&progress, (ShopEntry)entry);
        assert(!strcmp(row.name, CATALOG[entry].name));
        assert(row.max_level == CATALOG[entry].max && row.max_level == CATALOG[entry].count);
        assert(row.refundable == CATALOG[entry].refundable);
        assert((row.pending != NULL) == CATALOG[entry].pending);
        assert((row.gate != NULL) == (CATALOG[entry].gate != NULL));
        assert(row.level == 0 && row.state == SHOP_BUYABLE && row.price == CATALOG[entry].prices[0] && !row.refund);
        for (unsigned level = 0; level < CATALOG[entry].count; ++level)
            assert(shop_level_price((ShopEntry)entry, level) == CATALOG[entry].prices[level]);
    }
}

static void a_gate_locks_buying_and_refunding_until_its_quest_completes(void)
{
    for (unsigned entry = 0; entry < SHOP_ENTRY_COUNT; ++entry) {
        reset();
        progress.silver = 1000;
        const ShopRow row = shop_row(&progress, (ShopEntry)entry);
        if (!CATALOG[entry].gate) {
            assert(row.state == SHOP_BUYABLE);
            continue;
        }
        assert(row.state == SHOP_LOCKED && row.gate && row.requirement == row.gate && !row.refund);
        assert(!shop_buy(&progress, (ShopEntry)entry) && progress.silver == 1000 && !level_of((ShopEntry)entry));
        assert(forest_progress_set_value(&progress, PROGRESS_SHOP, CATALOG[entry].stored, 1));
        assert(!shop_refund(&progress, (ShopEntry)entry) && progress.silver == 1000 && level_of((ShopEntry)entry) == 1);
        complete(CATALOG[entry].gate);
        assert(shop_row(&progress, (ShopEntry)entry).state != SHOP_LOCKED);
    }
}

static void buying_charges_each_level_and_stops_at_the_maximum(void)
{
    for (unsigned entry = 0; entry < SHOP_ENTRY_COUNT; ++entry) {
        reset();
        complete_every_gate();
        for (unsigned level = 0; level < CATALOG[entry].max; ++level) {
            progress.silver = CATALOG[entry].prices[level] - 1;
            assert(!shop_buy(&progress, (ShopEntry)entry) && level_of((ShopEntry)entry) == level);
            progress.silver = CATALOG[entry].prices[level] + 2;
            assert(shop_buy(&progress, (ShopEntry)entry) && progress.silver == 2);
            assert(level_of((ShopEntry)entry) == level + 1);
        }
        progress.silver = 1000;
        const ShopRow row = shop_row(&progress, (ShopEntry)entry);
        assert(row.state == SHOP_MAXED && !row.price);
        assert(!shop_buy(&progress, (ShopEntry)entry) && progress.silver == 1000);
    }
}

// Refunds return what the last level cost, and the fixed entries refuse.
static void refunds_return_the_last_price_paid(void)
{
    for (unsigned entry = 0; entry < SHOP_ENTRY_COUNT; ++entry) {
        reset();
        complete_every_gate();
        progress.silver = 5000;
        assert(!shop_refund(&progress, (ShopEntry)entry) && progress.silver == 5000);
        for (unsigned level = 0; level < CATALOG[entry].max; ++level)
            assert(shop_buy(&progress, (ShopEntry)entry));
        if (!CATALOG[entry].refundable) {
            const unsigned silver = progress.silver;
            assert(!shop_row(&progress, (ShopEntry)entry).refund);
            assert(!shop_refund(&progress, (ShopEntry)entry) && progress.silver == silver);
            assert(level_of((ShopEntry)entry) == CATALOG[entry].max);
            continue;
        }
        for (unsigned level = CATALOG[entry].max; level; --level) {
            const unsigned silver = progress.silver;
            assert(shop_row(&progress, (ShopEntry)entry).refund == CATALOG[entry].prices[level - 1]);
            assert(shop_refund(&progress, (ShopEntry)entry));
            assert(progress.silver == silver + CATALOG[entry].prices[level - 1]);
            assert(level_of((ShopEntry)entry) == level - 1);
        }
        assert(progress.silver == 5000);
    }
}

static void a_stored_level_past_the_maximum_counts_as_the_maximum(void)
{
    reset();
    complete("a_refresh");
    assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Refresh", 1000));
    const ShopRow row = shop_row(&progress, SHOP_REFRESH);
    assert(row.level == 6 && row.state == SHOP_MAXED && row.refund == 55);
    assert(shop_refund(&progress, SHOP_REFRESH) && progress.silver == 55 && level_of(SHOP_REFRESH) == 5);
}

static void each_slot_quest_raises_the_slot_maximum_by_one(void)
{
    static const struct {
        ShopEntry entry;
        const char *first, *second;
    } cases[] = {{SHOP_WEAPONS, "a_weaponSlots", "a_weaponSlots2"}, {SHOP_TOMES, "a_tomeSlots", "a_tomeSlots2"}};
    for (unsigned i = 0; i < 2; ++i) {
        reset();
        progress.silver = 1000;
        complete(cases[i].first);
        assert(shop_row(&progress, cases[i].entry).cap == 1);
        assert(shop_buy(&progress, cases[i].entry));
        const ShopRow capped = shop_row(&progress, cases[i].entry);
        assert(capped.state == SHOP_MAXED && capped.max_level == 2 && capped.requirement);
        assert(capped.requirement != capped.gate);
        assert(!shop_buy(&progress, cases[i].entry) && level_of(cases[i].entry) == 1);
        complete(cases[i].second);
        assert(shop_row(&progress, cases[i].entry).cap == 2 && !shop_row(&progress, cases[i].entry).requirement);
        assert(shop_buy(&progress, cases[i].entry) && level_of(cases[i].entry) == 2);
    }
    assert(unlock_weapon_slots(&progress) == 2 && shop_tome_slots(&progress) == 4);
    reset();
    complete_every_gate();
    progress.silver = 1000;
    assert(unlock_weapon_slots(&progress) == 2 && shop_tome_slots(&progress) == 2);
    assert(shop_buy(&progress, SHOP_WEAPONS) && shop_buy(&progress, SHOP_TOMES));
    assert(unlock_weapon_slots(&progress) == 3 && shop_tome_slots(&progress) == 3);
}

static void charges_add_the_free_one_after_three_six_and_nine_deaths(void)
{
    static const struct {
        float runs;
        ShopCharges free;
    } cases[] = {{0, {0, 0, 0}}, {2, {0, 0, 0}}, {3, {0, 1, 0}}, {6, {1, 1, 0}}, {9, {1, 1, 1}}, {90, {1, 1, 1}}};
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; ++i) {
        reset();
        assert(forest_progress_set_stat(&progress, "runs", cases[i].runs));
        ShopCharges charges = shop_charges(&progress);
        assert(charges.refreshes == cases[i].free.refreshes && charges.skips == cases[i].free.skips &&
               charges.banishes == cases[i].free.banishes);
        assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Refresh", 2));
        assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Skip", 4));
        assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Banish", 60));
        charges = shop_charges(&progress);
        assert(charges.refreshes == 2 + cases[i].free.refreshes && charges.skips == 4 + cases[i].free.skips &&
               charges.banishes == 6 + cases[i].free.banishes);
    }
}

static void four_tome_slots_let_a_third_tome_be_offered(void)
{
    static const unsigned slots[] = {2, 4};
    for (unsigned i = 0; i < 2; ++i) {
        combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
        assert(game.upgrades.tome_slots == 2);
        game.upgrades.tome_slots = slots[i];
        game.upgrades.level[UPGRADE_TOME_DAMAGE] = game.upgrades.level[UPGRADE_TOME_AGILITY] = 1;
        UpgradeRng rng = {7};
        unsigned added = 0;
        for (unsigned roll = 0; roll < 200; ++roll) {
            UpgradeOffer offers[UPGRADE_OFFERS];
            const unsigned count = upgrades_roll(&game.upgrades, &rng, 1.0f, offers);
            for (unsigned n = 0; n < count; ++n)
                added += upgrade_is_tome(offers[n].id) && !game.upgrades.level[offers[n].id];
        }
        assert((added > 0) == (slots[i] == 4));
    }
}

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-4f;
}

static void start(ProgressMap map, unsigned tier)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, map, tier);
}

static void silver_rate_follows_the_shop_tier_and_final_swarm(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    assert(close_to(combat_silver_rate(&game), 1.0f));
    start(PROGRESS_MAP_FOREST, 1);
    assert(close_to(combat_silver_rate(&game), 1.1f));
    start(PROGRESS_MAP_DESERT, 2);
    assert(close_to(combat_silver_rate(&game), 1.2f));
    start(PROGRESS_MAP_GRAVEYARD, 0);
    assert(close_to(combat_silver_rate(&game), 1.2f));

    reset();
    assert(shop_silver_addition(&progress) == 0);
    assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Silver", 4));
    assert(close_to(shop_silver_addition(&progress), 0.1f));
    start(PROGRESS_MAP_FOREST, 1);
    game.upgrades.silver_addition = shop_silver_addition(&progress);
    assert(close_to(combat_silver_rate(&game), 1.1f * 1.1f));
    // The Silver tome shares the additive term.
    game.upgrades.level[UPGRADE_TOME_SILVER] = 1;
    game.upgrades.tome_total[UPGRADE_TOME_SILVER] = 0.12f;
    assert(close_to(combat_silver_rate(&game), 1.22f * 1.1f));

    static const struct {
        unsigned ticks;
        float multiplier;
    } swarm[] = {{0, 1}, {COMBAT_HZ - 1, 1}, {COMBAT_HZ, 1.03f}, {120 * COMBAT_HZ, 4.5f},
                 {240 * COMBAT_HZ, 8}, {600 * COMBAT_HZ, 8}};
    start(PROGRESS_MAP_FOREST, 0);
    game.final_swarm = true;
    for (unsigned i = 0; i < sizeof swarm / sizeof *swarm; ++i) {
        game.swarm_ticks = swarm[i].ticks;
        assert(close_to(combat_silver_rate(&game), swarm[i].multiplier));
    }
}

// A kill pays one silver once the deadline has passed and sets the next by the rate.
static void kill_one(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 1;
    game.enemies[0] = (CombatEnemy){.position = {game.player.x + 1.0f, game.player.z}, .hp = 1};
    game.weapons[0].cooldown = 0;
    const unsigned kills = game.kills;
    for (unsigned i = 0; i < COMBAT_HZ && game.kills == kills; ++i)
        combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.kills > kills);
}

static void a_kill_after_the_deadline_pays_one_silver(void)
{
    start(PROGRESS_MAP_FOREST, 1);
    kill_one();
    assert(game.silver == 1);
    assert(game.next_silver_tick == game.run_ticks + (unsigned)ceilf(60 * COMBAT_HZ / 1.1f));
    const unsigned deadline = game.next_silver_tick;
    kill_one();
    assert(game.silver == 1 && game.next_silver_tick == deadline);
    game.run_ticks = deadline;
    kill_one();
    assert(game.silver == 2);
}

static void put_hex(const char *path, const char *hex)
{
    FILE *file = fopen(path, "wb");
    assert(file);
    for (size_t i = 0; hex[i]; i += 2) {
        unsigned value;
        assert(sscanf(hex + i, "%2x", &value) == 1 && fputc((int)value, file) != EOF);
    }
    assert(fclose(file) == 0);
}

static void purchases_and_refunds_survive_a_reload(void)
{
    reset();
    complete("a_skip");
    progress.silver = 100;
    assert(shop_buy(&progress, SHOP_SKIP) && shop_buy(&progress, SHOP_SKIP) && shop_buy(&progress, SHOP_SILVER));
    assert(forest_progress_store_offline("shop", &progress) && forest_progress_load("shop", &loaded));
    assert(loaded.silver == 100 - 8 - 15 - 5);
    assert(shop_row(&loaded, SHOP_SKIP).level == 2 && shop_row(&loaded, SHOP_SILVER).level == 1);
    // The Silver shop upgrade and the Silver tome are separate entries.
    assert(!forest_progress_value(&loaded, PROGRESS_TOME, "Silver"));
    assert(shop_refund(&loaded, SHOP_SKIP) && shop_refund(&loaded, SHOP_SKIP));
    assert(forest_progress_store_offline("shop", &loaded) && forest_progress_load("shop", &progress));
    assert(progress.silver == 100 - 5 && !shop_row(&progress, SHOP_SKIP).level);
    assert(shop_row(&progress, SHOP_SILVER).level == 1);
}

static void a_save_from_before_the_shop_keeps_everything(void)
{
    put_hex("old3.0", PRE_SHOP_RECORD);
    assert(forest_progress_load("old", &progress));
    for (unsigned entry = 0; entry < SHOP_ENTRY_COUNT; ++entry)
        assert(!shop_row(&progress, (ShopEntry)entry).level);
    assert(shop_buy(&progress, SHOP_SILVER));
    assert(forest_progress_store_offline("old", &progress) && forest_progress_load("old", &loaded));
    assert(loaded.runs == 9 && loaded.clears == 2 && loaded.kills == 4321 && loaded.best_level == 17);
    assert(loaded.silver == 595 && (loaded.flags & FOREST_TIER_1_CLEAR));
    assert(forest_progress_value(&loaded, PROGRESS_QUEST, "a_clank") ==
           (PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED));
    assert(forest_progress_value(&loaded, PROGRESS_CHARACTER, "Cl4nk") == PROGRESS_OWNED);
    assert(forest_progress_value(&loaded, PROGRESS_TOME, "Silver") == PROGRESS_OWNED);
    assert(forest_progress_stat(&loaded, "runs") == 7 && forest_progress_stat(&loaded, "kills") == 4321);

    put_hex("mfr2.0", MFR2_RECORD);
    assert(forest_progress_load("mfr2", &progress) && progress.silver == 159);
    assert(shop_buy(&progress, SHOP_SILVER));
    assert(forest_progress_store_offline("mfr2", &progress) && forest_progress_load("mfr2", &loaded));
    assert(loaded.silver == 154 && loaded.runs == 172 && loaded.kills == 3989);
    assert(shop_row(&loaded, SHOP_SILVER).level == 1);
}

int main(void)
{
    every_entry_has_the_catalog_prices_and_rules();
    a_gate_locks_buying_and_refunding_until_its_quest_completes();
    buying_charges_each_level_and_stops_at_the_maximum();
    refunds_return_the_last_price_paid();
    a_stored_level_past_the_maximum_counts_as_the_maximum();
    each_slot_quest_raises_the_slot_maximum_by_one();
    charges_add_the_free_one_after_three_six_and_nine_deaths();
    four_tome_slots_let_a_third_tome_be_offered();
    silver_rate_follows_the_shop_tier_and_final_swarm();
    a_kill_after_the_deadline_pays_one_silver();
    purchases_and_refunds_survive_a_reload();
    a_save_from_before_the_shop_keeps_everything();
    return 0;
}
