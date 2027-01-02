// Pots and the Luck Tome's quest drop in the pinned build.
#include "combat_internal.h"

#include <math.h>

// RandomObjectPlacer.randomObjects: 40 small pots and 15 big ones, before the map's multiplier.
static const unsigned SMALL_POTS = 40, BIG_POTS = 15;
static const float XP_ODDS = 0.45f, GOLD_ODDS = 0.9f, HEALTH_SHARE = 0.33f, LUCK_PER_POT = 0.005f;
// a_luckTome's targetValueFloat, 0.01 percent a kill.
static const float LUCK_DROP_CHANCE = 0.0001f;
// The health orb's 1.57 s flight (impulse 15, gravity 19.62) and the pickup's 0.2 s delay.
static const unsigned HEALTH_READY_TICKS = (unsigned)(1.77f * COMBAT_HZ);
// Pickup.OnTriggerStay takes a health pickup within 4 PC units, whatever the pickup range.
static const float HEALTH_PICKUP_RADIUS = 4;

void pots_place(Combat *game)
{
    // Graveyard's own spawn list has no ordinary pots.
    if (game->pots_placed || game->final_boss || game->map == PROGRESS_MAP_GRAVEYARD)
        return;
    game->pots_placed = true;
    for (unsigned i = 0; i < SMALL_POTS + BIG_POTS; ++i) {
        CombatVec at;
        if (combat_open_spot(game, &game->pot_rng, &at))
            game->pots[game->pot_count++] = (CombatPot){.position = at, .big = i >= SMALL_POTS};
    }
}

int combat_nearby_pot(const Combat *game)
{
    if (game->phase != COMBAT_PLAY)
        return -1;
    for (unsigned i = 0; i < game->pot_count; ++i)
        if (!game->pots[i].broken && combat_in_press_reach(game, game->pots[i].position))
            return (int)i;
    return -1;
}

static void pay(Combat *game, CombatPot *pot)
{
    const bool big = pot->big;
    const float roll = upgrades_rng_unit(&game->pot_rng);
    if (roll <= XP_ODDS) {
        const long base = lrintf(combat_xp_to_next(game) * 0.075f);
        const long total = (base + 3) * (big ? 2 : 1);
        const long orbs = total < 10 ? total : 10;
        for (long i = 0; i < orbs; ++i)
            combat_drop_orb(game, pot->position, (unsigned)lrintf((float)total / orbs));
    } else if (roll <= GOLD_ODDS) {
        // GetPotMoney: three tenths of the next chest's price.
        const float price = loot_chest_price(game->chests_bought,
            upgrades_stat(&game->upgrades, game->character, STAT_CHEST_PRICE));
        const long money = lrintf(fminf(price * 0.3f, 1000) * (big ? 2 : 1));
        game->gold += money * upgrades_stat(&game->upgrades, game->character, STAT_GOLD);
    } else {
        pot->health_at = game->ticks + HEALTH_READY_TICKS;
    }
}

bool pots_press(Combat *game)
{
    const int at = combat_nearby_pot(game);
    if (at < 0)
        return false;
    CombatPot *pot = &game->pots[at];
    pot->broken = true;
    ++game->pots_broken;
    game->quest_events |= QUEST_EVENT_POT_BROKEN;
    // The stage counts from 0, and a final arena has no pots.
    game->upgrades.shrine_flat[STAT_LUCK] += LUCK_PER_POT * (0.5f * game->stage + 0.5f) * (pot->big ? 1.5f : 1);
    pay(game, pot);
    return true;
}

// PlayerHealth.OnPickup heals a third of maximum health, truncated.
void pots_collect_health(Combat *game)
{
    for (unsigned i = 0; i < game->pot_count; ++i) {
        CombatPot *pot = &game->pots[i];
        if (pot->health_at && game->ticks >= pot->health_at &&
            combat_within_reach(game, pot->position, HEALTH_PICKUP_RADIUS)) {
            pot->health_at = 0;
            combat_heal(game, (unsigned)(game->max_health * HEALTH_SHARE));
        }
    }
}

void pots_killed(Combat *game, CombatVec at)
{
    if (game->luck_tome_done || game->luck_drop_spawned || upgrades_rng_unit(&game->pot_rng) > LUCK_DROP_CHANCE)
        return;
    game->luck_drop_spawned = game->luck_drop_active = true;
    game->luck_drop = at;
}

bool combat_near_luck_drop(const Combat *game)
{
    return game->phase == COMBAT_PLAY && game->luck_drop_active && combat_in_press_reach(game, game->luck_drop);
}

bool pots_take_luck_drop(Combat *game)
{
    if (!combat_near_luck_drop(game))
        return false;
    game->luck_drop_active = false;
    game->quest_events |= QUEST_EVENT_LUCK_PICKUP;
    return true;
}
