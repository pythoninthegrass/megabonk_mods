#include "loot.h"

#include <math.h>

#define LOOT_ITEM_ROW(key, name, rarity, max_amount) {name, rarity, max_amount},
static const ItemInfo ITEMS[ITEM_COUNT] = {CONTENT_ITEM_POOL(LOOT_ITEM_ROW)};

const ItemInfo *loot_item(unsigned item)
{
    return &ITEMS[item];
}

// MoneyUtility.GetChestPrice, including the two last steps counting from 30 instead of 40 and 50.
int loot_chest_price(unsigned bought, float multiplier)
{
    static const struct { int past, from, step; } STEPS[] = {
        {10, 10, 300}, {20, 20, 550}, {30, 30, 1200}, {40, 30, 2400}, {50, 30, 4500},
    };
    int extra = (int)bought * 35;
    for (unsigned i = 0; i < sizeof STEPS / sizeof *STEPS; ++i)
        if ((int)bought > STEPS[i].past)
            extra += ((int)bought - STEPS[i].from) * STEPS[i].step;
    return (int)lrintf(multiplier * (30.0f * powf(1.22f, (float)bought) + (float)extra));
}

// Rarity.GetItemRarity and CalculateRarityWeights.
void loot_rarity_weights(float luck, float weights[ITEM_RARITIES])
{
    static const float BASE[ITEM_RARITIES] = {70, 15, 6, 1.5f};
    const float shift = logf(luck + 1) * 1.5f;
    float total = 0;
    for (unsigned i = 0; i < ITEM_RARITIES; ++i) {
        weights[i] = BASE[i] * powf(1.5f, (float)(ITEM_RARITIES - 1 - i) * -shift);
        total += weights[i];
    }
    for (unsigned i = 0; i < ITEM_RARITIES; ++i)
        weights[i] /= total;
}

unsigned loot_roll_item(const unsigned held[ITEM_COUNT], UpgradeRng *rng, float luck)
{
    float weights[ITEM_RARITIES];
    loot_rarity_weights(luck, weights);
    const float roll = upgrades_rng_unit(rng);
    unsigned rarity = 0;
    for (float sum = weights[0]; rarity + 1 < ITEM_RARITIES && sum < roll; sum += weights[++rarity]) {}

    unsigned available[ITEM_COUNT];
    unsigned count = 0;
    for (unsigned item = 0; item < ITEM_COUNT; ++item)
        if (ITEMS[item].rarity == (ItemRarity)rarity && (!ITEMS[item].max_amount || held[item] < ITEMS[item].max_amount))
            available[count++] = item;
    return available[upgrades_rng_below(rng, count)];
}
