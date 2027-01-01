#include "shop.h"

#include "content_data.h"
#include "unlocks.h"
#include "upgrades.h"

#include <math.h>
#include <string.h>

static const struct {
    const char *id, *name, *next_quest, *pending;
} ENTRIES[SHOP_ENTRY_COUNT] = {
    [SHOP_SILVER] = {"Silver", "Silver Gain", NULL, NULL},
    [SHOP_REFRESH] = {"Refresh", "Refresh", NULL, "Saved, but the level-up screen cannot use it yet"},
    [SHOP_SKIP] = {"Skip", "Skip", NULL, "Saved, but the level-up screen cannot use it yet"},
    [SHOP_BANISH] = {"Banish", "Banish", NULL, "Saved, but the level-up screen cannot use it yet"},
    [SHOP_WEAPONS] = {"Weapons", "Weapon Slots", "a_weaponSlots2", NULL},
    [SHOP_TOMES] = {"Tomes", "Tome Slots", "a_tomeSlots2", NULL},
    [SHOP_BOOMBOX] = {"Boombox", "Boombox", NULL, "Pending: the preview has no music to pick"},
    [SHOP_TOGGLER] = {"Toggler", "Toggler", NULL, "Pending: the preview cannot switch content off"},
};

static const ContentShopItem *item_for(ShopEntry entry)
{
    for (unsigned i = 0; i < CONTENT_SHOP_COUNT; ++i)
        if (!strcmp(CONTENT_SHOP[i].id, ENTRIES[entry].id))
            return &CONTENT_SHOP[i];
    return NULL;
}

static bool completed(const ForestProgress *progress, const char *quest)
{
    return forest_progress_value(progress, PROGRESS_QUEST, quest) & PROGRESS_QUEST_DONE;
}

// A stored level past the maximum counts as the maximum.
static unsigned owned_level(const ForestProgress *progress, ShopEntry entry)
{
    const uint32_t level = forest_progress_value(progress, PROGRESS_SHOP, ENTRIES[entry].id);
    const unsigned max = (unsigned)item_for(entry)->max_level;
    return level < max ? level : max;
}

unsigned shop_level_price(ShopEntry entry, unsigned level)
{
    const ContentShopItem *item = item_for(entry);
    if (!level)
        return (unsigned)item->price;
    // Rounded half to even, as the stock game rounds, before the linear step.
    const float grown = powf(item->exponential_multiplier, (float)level) * (float)item->price;
    return (unsigned)rint((double)grown) + level * (unsigned)item->linear_increase;
}

ShopRow shop_row(const ForestProgress *progress, ShopEntry entry)
{
    const ContentShopItem *item = item_for(entry);
    const char *next = ENTRIES[entry].next_quest;
    ShopRow row = {.name = ENTRIES[entry].name, .pending = ENTRIES[entry].pending,
                   .gate = item->quest ? quest_description(item->quest) : NULL,
                   .level = owned_level(progress, entry), .max_level = (unsigned)item->max_level,
                   .refundable = item->can_refund};
    // Each of the two slot quests allows one more level.
    row.cap = next ? (unsigned)completed(progress, item->quest) + completed(progress, next) : row.max_level;
    if (!item->enabled || (item->quest && !completed(progress, item->quest))) {
        row.state = SHOP_LOCKED;
        row.requirement = row.gate;
        return row;
    }
    if (row.level >= row.cap) {
        row.state = SHOP_MAXED;
        row.requirement = row.cap < row.max_level ? quest_description(next) : NULL;
    } else {
        row.state = SHOP_BUYABLE;
        row.price = shop_level_price(entry, row.level);
    }
    if (row.refundable && row.level)
        row.refund = shop_level_price(entry, row.level - 1);
    return row;
}

bool shop_buy(ForestProgress *progress, ShopEntry entry)
{
    const ShopRow row = shop_row(progress, entry);
    if (row.state != SHOP_BUYABLE || progress->silver < row.price ||
        !forest_progress_set_value(progress, PROGRESS_SHOP, ENTRIES[entry].id, row.level + 1))
        return false;
    progress->silver -= row.price;
    return true;
}

bool shop_refund(ForestProgress *progress, ShopEntry entry)
{
    const ShopRow row = shop_row(progress, entry);
    if (!row.refund || !forest_progress_set_value(progress, PROGRESS_SHOP, ENTRIES[entry].id, row.level - 1))
        return false;
    forest_progress_add_silver(progress, row.refund);
    return true;
}

// PlayerInventory adds one free use of each after 3, 6 and 9 deaths.
ShopCharges shop_charges(const ForestProgress *progress)
{
    const float deaths = forest_progress_stat(progress, "runs");
    return (ShopCharges){.refreshes = owned_level(progress, SHOP_REFRESH) + (deaths >= 6),
                         .skips = owned_level(progress, SHOP_SKIP) + (deaths >= 3),
                         .banishes = owned_level(progress, SHOP_BANISH) + (deaths >= 9)};
}

unsigned shop_tome_slots(const ForestProgress *progress)
{
    return UPGRADE_TOME_BASE_SLOTS + owned_level(progress, SHOP_TOMES);
}

float shop_silver_addition(const ForestProgress *progress)
{
    return (float)owned_level(progress, SHOP_SILVER) * item_for(SHOP_SILVER)->value / 100;
}
