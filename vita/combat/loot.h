#ifndef COMBAT_LOOT_H
#define COMBAT_LOOT_H

#include "content_tables.h"
#include "upgrades.h"

typedef enum { ITEM_COMMON, ITEM_RARE, ITEM_EPIC, ITEM_LEGENDARY, ITEM_RARITIES } ItemRarity;

#define LOOT_COUNT_ITEM(key, name, rarity, max_amount) +1
enum { ITEM_COUNT = 0 CONTENT_ITEM_POOL(LOOT_COUNT_ITEM) };

typedef struct {
    const char *name;
    ItemRarity rarity;
    unsigned max_amount;
} ItemInfo;

const ItemInfo *loot_item(unsigned item);
int loot_chest_price(unsigned bought, float multiplier);
void loot_rarity_weights(float luck, float weights[ITEM_RARITIES]);
unsigned loot_roll_item(const unsigned held[ITEM_COUNT], UpgradeRng *rng, float luck);

#endif
