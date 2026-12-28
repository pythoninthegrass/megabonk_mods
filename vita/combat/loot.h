#ifndef COMBAT_LOOT_H
#define COMBAT_LOOT_H

#include "content_tables.h"
#include "upgrades.h"

typedef enum { ITEM_COMMON, ITEM_RARE, ITEM_EPIC, ITEM_LEGENDARY, ITEM_RARITIES } ItemRarity;

#define LOOT_ITEM_ID(key, name, rarity, max_amount) ITEM_##key,
enum { CONTENT_ITEM_POOL(LOOT_ITEM_ID) ITEM_COUNT };

typedef struct {
    const char *name;
    ItemRarity rarity;
    unsigned max_amount;
} ItemInfo;

// What the conditional items follow: the chests opened since a card, the last samples and the feet.
typedef struct {
    float card_damage, card_luck, max_health, armor;
    bool airborne;
    // Triggered items: stacks, flags, and times as run ticks.
    unsigned cloak_stacks, cloak_until, shroud_stacks, shroud_until;
    unsigned camp_ready, shield_gold, shield_ready, mirror_used, immune_until, frozen_until;
    float camp_anchor_x, camp_anchor_z;
    bool shroud_strike, camp;
    unsigned bonks, explosions, power_ready, blood_ready, stun_ready;
    float meatball_radius;
} LootState;

const ItemInfo *loot_item(unsigned item);
bool loot_item_applied(unsigned item);
void loot_apply(UpgradeState *state, const unsigned held[ITEM_COUNT], const LootState *loot);
void loot_open_chest(LootState *loot, const unsigned held[ITEM_COUNT]);
void loot_megacrit(const unsigned held[ITEM_COUNT], float *chance, float *multiplier);
int loot_chest_price(unsigned bought, float multiplier);
void loot_rarity_weights(float luck, float weights[ITEM_RARITIES]);
unsigned loot_roll_item(const unsigned held[ITEM_COUNT], UpgradeRng *rng, float luck);
// Never rolls excluded; returns ITEM_COUNT when the rolled rarity has nothing else.
unsigned loot_roll_item_except(const unsigned held[ITEM_COUNT], UpgradeRng *rng, float luck, unsigned excluded);

#endif
