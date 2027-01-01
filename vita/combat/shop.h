#ifndef COMBAT_SHOP_H
#define COMBAT_SHOP_H

#include "forest_progress.h"

// In the stock shop's order.
typedef enum {
    SHOP_SILVER, SHOP_REFRESH, SHOP_SKIP, SHOP_BANISH, SHOP_WEAPONS, SHOP_TOMES, SHOP_BOOMBOX, SHOP_TOGGLER,
    SHOP_ENTRY_COUNT
} ShopEntry;
typedef enum { SHOP_LOCKED, SHOP_BUYABLE, SHOP_MAXED } ShopState;

typedef struct {
    const char *name;
    // The quest that gates the entry, and the one the next purchase waits on; NULL for none.
    const char *gate, *requirement;
    // What the preview lacks for the upgrade to do anything; NULL once it works.
    const char *pending;
    // The cap is the maximum level the completed quests allow so far.
    unsigned level, cap, max_level;
    // Zero where there is nothing to buy or to get back.
    unsigned price, refund;
    bool refundable;
    ShopState state;
} ShopRow;

// What a run starts with for the level-up screen.
typedef struct {
    unsigned refreshes, skips, banishes;
} ShopCharges;

unsigned shop_level_price(ShopEntry entry, unsigned level);
ShopRow shop_row(const ForestProgress *progress, ShopEntry entry);
bool shop_buy(ForestProgress *progress, ShopEntry entry);
bool shop_refund(ForestProgress *progress, ShopEntry entry);
ShopCharges shop_charges(const ForestProgress *progress);
unsigned shop_tome_slots(const ForestProgress *progress);
// The share the Silver upgrade adds to the silver rate.
float shop_silver_addition(const ForestProgress *progress);

#endif
