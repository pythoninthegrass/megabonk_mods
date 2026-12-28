#include "loot.h"

#include <math.h>

#define LOOT_ITEM_ROW(key, name, rarity, max_amount) {name, rarity, max_amount},
static const ItemInfo ITEMS[ITEM_COUNT] = {CONTENT_ITEM_POOL(LOOT_ITEM_ROW)};

const ItemInfo *loot_item(unsigned item)
{
    return &ITEMS[item];
}

// Items with an effect in the preview; chests offer no others.
static const bool APPLIED[ITEM_COUNT] = {
    [ITEM_Backpack] = true, [ITEM_BeefyRing] = true, [ITEM_Beer] = true, [ITEM_Clover] = true,
    [ITEM_CreditCardGreen] = true, [ITEM_CreditCardRed] = true, [ITEM_Feathers] = true,
    [ITEM_GiantFork] = true, [ITEM_GymSauce] = true, [ITEM_Medkit] = true, [ITEM_Oats] = true,
    [ITEM_Scarf] = true, [ITEM_SlipperyRing] = true, [ITEM_SpikyShield] = true, [ITEM_TimeBracelet] = true,
    [ITEM_Campfire] = true, [ITEM_CowardsCloak] = true, [ITEM_ElectricPlug] = true, [ITEM_GoldenShield] = true,
    [ITEM_Mirror] = true, [ITEM_PhantomShroud] = true, [ITEM_ZaWarudo] = true,
    [ITEM_Borgar] = true, [ITEM_GoldenGlove] = true,
    [ITEM_Bonker] = true, [ITEM_GloveBlood] = true, [ITEM_GlovePower] = true, [ITEM_OverpoweredLamp] = true,
    [ITEM_SpicyMeatball] = true,
    [ITEM_GloveLightning] = true, [ITEM_IceCube] = true, [ITEM_MoldyCheese] = true, [ITEM_UnstableTransfusion] = true,
    [ITEM_Beacon] = true, [ITEM_Wrench] = true,
};

bool loot_item_applied(unsigned item)
{
    return APPLIED[item];
}

// Each item's OnInitOrAmountChanged, and the refresh of the conditional ones.
void loot_apply(UpgradeState *state, const unsigned held[ITEM_COUNT], const LootState *loot)
{
    float *flat = state->item_flat, *addition = state->item_addition;
    for (unsigned stat = 0; stat < STAT_COUNT; ++stat)
        flat[stat] = addition[stat] = state->item_multiplier[stat] = 0;
    flat[STAT_PROJECTILES] = held[ITEM_Backpack];
    flat[STAT_MAX_HEALTH] = 25.0f * held[ITEM_Oats] + 10.0f * held[ITEM_BeefyRing];
    addition[STAT_MAX_HEALTH] = -0.05f * held[ITEM_Beer];
    flat[STAT_DAMAGE] = 0.1f * held[ITEM_GymSauce];
    addition[STAT_DAMAGE] = 0.2f * held[ITEM_Beer] + 0.002f * held[ITEM_BeefyRing] * loot->max_health +
                            (loot->airborne ? 0.5f * held[ITEM_Scarf] : 0) + loot->card_damage;
    flat[STAT_LUCK] = 0.1f * held[ITEM_Clover] + loot->card_luck;
    flat[STAT_HEALTH_REGEN] = 45.0f * held[ITEM_Medkit];
    flat[STAT_EVASION] = 0.15f * held[ITEM_SlipperyRing];
    flat[STAT_XP] = 0.08f * held[ITEM_TimeBracelet];
    flat[STAT_ARMOR] = 0.1f * held[ITEM_SpikyShield];
    flat[STAT_THORNS] = 200.0f * held[ITEM_SpikyShield] * loot->armor;
    flat[STAT_CRIT_CHANCE] = 0.15f * held[ITEM_GiantFork];
    flat[STAT_CHEST_PRICE] = 0.1f * held[ITEM_CreditCardGreen];
    addition[STAT_JUMP_HEIGHT] = 0.15f * held[ITEM_Feathers];
    flat[STAT_EXTRA_JUMPS] = held[ITEM_Feathers];

    flat[STAT_MOVE_SPEED] = 0.05f * held[ITEM_CowardsCloak];
    state->item_multiplier[STAT_MOVE_SPEED] = 0.3f * loot->cloak_stacks;
    flat[STAT_EVASION] += 0.05f * held[ITEM_PhantomShroud];
    if (loot->shroud_stacks) {
        addition[STAT_MOVE_SPEED] = 0.15f * (held[ITEM_PhantomShroud] - 1) + 0.5f;
        addition[STAT_DAMAGE] += 0.5f * loot->shroud_stacks;
        addition[STAT_ATTACK_SPEED] = 0.25f * loot->shroud_stacks;
    }
    if (loot->camp)
        flat[STAT_HEALTH_REGEN] += 1100.0f * held[ITEM_Campfire];
}

// The cards' OnChestWindowOpen: each window adds to what they have banked.
void loot_open_chest(LootState *loot, const unsigned held[ITEM_COUNT])
{
    loot->card_luck += 0.02f * held[ITEM_CreditCardGreen];
    loot->card_damage += 0.025f * held[ITEM_CreditCardRed];
}

void loot_megacrit(const unsigned held[ITEM_COUNT], float *chance, float *multiplier)
{
    *chance = 0.14f * held[ITEM_GiantFork];
    *multiplier = held[ITEM_GiantFork] ? 4 + 0.15f * (held[ITEM_GiantFork] - 1) : 1;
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

unsigned loot_roll_item_except(const unsigned held[ITEM_COUNT], UpgradeRng *rng, float luck, unsigned excluded)
{
    float weights[ITEM_RARITIES];
    loot_rarity_weights(luck, weights);
    const float roll = upgrades_rng_unit(rng);
    unsigned rarity = 0;
    for (float sum = weights[0]; rarity + 1 < ITEM_RARITIES && sum < roll; sum += weights[++rarity]) {}

    unsigned available[ITEM_COUNT];
    unsigned count = 0;
    for (unsigned item = 0; item < ITEM_COUNT; ++item)
        if (item != excluded && APPLIED[item] && ITEMS[item].rarity == (ItemRarity)rarity && (!ITEMS[item].max_amount || held[item] < ITEMS[item].max_amount))
            available[count++] = item;
    return count ? available[upgrades_rng_below(rng, count)] : ITEM_COUNT;
}

unsigned loot_roll_item(const unsigned held[ITEM_COUNT], UpgradeRng *rng, float luck)
{
    return loot_roll_item_except(held, rng, luck, ITEM_COUNT);
}
