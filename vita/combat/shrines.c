// Charge shrines: ChargeShrine, its RandomStats reward and Beacon's healing zone in the pinned build.
#include "combat_internal.h"

#include <math.h>

// GetRandomStatValue over the upgradable shrine stats, less those the preview has no system for.
static const UpgradeModifier POOL[] = {
    {STAT_MAX_HEALTH, MODIFY_FLAT, 15}, {STAT_HEALTH_REGEN, MODIFY_FLAT, 20}, {STAT_SHIELD, MODIFY_FLAT, 5},
    {STAT_THORNS, MODIFY_FLAT, 5}, {STAT_ARMOR, MODIFY_FLAT, 0.05f}, {STAT_EVASION, MODIFY_FLAT, 0.05f},
    {STAT_SIZE, MODIFY_ADDITION, 0.08f}, {STAT_DURATION, MODIFY_ADDITION, 0.08f},
    {STAT_PROJECTILE_SPEED, MODIFY_ADDITION, 0.1f}, {STAT_DAMAGE, MODIFY_ADDITION, 0.12f},
    {STAT_ATTACK_SPEED, MODIFY_ADDITION, 0.06f}, {STAT_PROJECTILES, MODIFY_FLAT, 1},
    {STAT_LIFESTEAL, MODIFY_FLAT, 0.06f}, {STAT_CRIT_CHANCE, MODIFY_FLAT, 0.05f},
    {STAT_CRIT_DAMAGE, MODIFY_ADDITION, 0.1f}, {STAT_KNOCKBACK, MODIFY_ADDITION, 0.1f},
    {STAT_MOVE_SPEED, MODIFY_ADDITION, 0.08f}, {STAT_JUMP_HEIGHT, MODIFY_ADDITION, 0.1f},
    {STAT_PICKUP_RANGE, MODIFY_ADDITION, 0.2f}, {STAT_LUCK, MODIFY_FLAT, 0.05f},
    {STAT_GOLD, MODIFY_ADDITION, 0.075f}, {STAT_XP, MODIFY_ADDITION, 0.075f}, {STAT_EXTRA_JUMPS, MODIFY_FLAT, 1},
};
enum { POOL_SIZE = sizeof POOL / sizeof *POOL };

// The zone is the prefab's sphere of radius 0.5 at scale 25.
static const float ZONE_RADIUS = 12.5f;
static const float CHARGE_SECONDS = 5, FASTEST_SECONDS = 0.2f;

static unsigned charge_ticks(const Combat *game)
{
    const float seconds = CHARGE_SECONDS - game->items[ITEM_Wrench] * 0.04f * CHARGE_SECONDS;
    return (unsigned)lrintf(fmaxf(FASTEST_SECONDS, seconds) * COMBAT_HZ);
}

static void offer_rewards(Combat *game, const CombatShrine *shrine)
{
    const float luck = upgrades_stat(&game->upgrades, game->character, STAT_LUCK);
    const float wrenches = 1 + 0.075f * game->items[ITEM_Wrench];
    unsigned left[POOL_SIZE];
    for (unsigned i = 0; i < POOL_SIZE; ++i)
        left[i] = i;
    for (unsigned i = 0; i < SHRINE_OFFERS; ++i) {
        const unsigned drawn = upgrades_rng_below(&game->shrine_rng, POOL_SIZE - i);
        const UpgradeModifier *stat = &POOL[left[drawn]];
        left[drawn] = left[POOL_SIZE - 1 - i];
        UpgradeRarity rarity = upgrades_pick_rarity(luck, upgrades_rng_unit(&game->shrine_rng));
        if (shrine->golden)
            rarity = RARITY_LEGENDARY;
        const float value = roundf(stat->value * upgrades_rarity_multiplier(rarity) * 1000) / 1000;
        game->shrine_offers[i] = (CombatShrineOffer){stat->stat, stat->type, rarity, value * wrenches};
    }
    game->offer_count = SHRINE_OFFERS;
    game->phase = COMBAT_SHRINE;
}

void shrines_choose(Combat *game, unsigned choice)
{
    const CombatShrineOffer *offer = &game->shrine_offers[choice];
    float *total = offer->type == MODIFY_FLAT ? game->upgrades.shrine_flat : game->upgrades.shrine_addition;
    total[offer->stat] += offer->value;
}

static void charge(Combat *game, CombatShrine *shrine)
{
    const bool inside = combat_within_reach(game, shrine->position, ZONE_RADIUS);
    if (inside && !shrine->charging)
        shrine->charge_ticks = charge_ticks(game);
    shrine->charging = inside;
    if (inside)
        shrine->progress += 1.0f / shrine->charge_ticks;
    else if (shrine->progress > 0)
        shrine->progress = fmaxf(0, shrine->progress - 4.0f / shrine->charge_ticks);
    // The tolerance is the rounding of a whole charge's steps.
    if (shrine->progress >= 0.9999f) {
        shrine->progress = 1;
        shrine->completed = true;
        shrine->reward_wait = COMBAT_HZ / 2;
        shrine->heals = game->items[ITEM_Beacon] > 0;
        shrine->heal_wait = 0;
    }
}

// HealingZone: every half second, Beacon's share of maximum health to a player in reach.
static void heal(Combat *game, CombatShrine *shrine)
{
    if (shrine->heal_wait && --shrine->heal_wait)
        return;
    shrine->heal_wait = COMBAT_HZ / 2;
    const unsigned beacons = game->items[ITEM_Beacon];
    if (combat_within_reach(game, shrine->position, 8 + 2.0f * beacons))
        combat_heal(game, beacons * 0.025f * game->max_health);
}

void shrines_tick(Combat *game)
{
    if (game->phase != COMBAT_PLAY || game->crypt.area != CRYPT_OUTDOOR)
        return;
    for (unsigned i = 0; i < game->shrine_count; ++i) {
        CombatShrine *shrine = &game->shrines[i];
        if (!shrine->completed) {
            charge(game, shrine);
            continue;
        }
        if (shrine->heals)
            heal(game, shrine);
        if (shrine->rewarded || game->phase != COMBAT_PLAY || (shrine->reward_wait && --shrine->reward_wait))
            continue;
        shrine->rewarded = true;
        offer_rewards(game, shrine);
    }
}
