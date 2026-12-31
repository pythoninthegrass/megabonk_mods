#ifndef TEST_OFFLINE_UTIL_H
#define TEST_OFFLINE_UTIL_H

#include "combat.h"

#include <assert.h>

static inline unsigned find_slot(const Combat *game, CombatEnemyKind kind)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp && game->enemies[i].kind == kind)
            return i;
    return COMBAT_CAPACITY;
}

// Clears every other enemy, leaves the one in slot at one hit point beside the player and ticks until it dies.
static inline void defeat_slot(Combat *game, unsigned slot)
{
    assert(slot < COMBAT_CAPACITY);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (i != slot)
            game->enemies[i].hp = 0;
    game->live = 1;
    game->enemies[slot].hp = 1;
    game->enemies[slot].position = (CombatVec){game->player.x + 1.0f, game->player.z};
    for (unsigned i = 0; i < game->weapon_count; ++i)
        game->weapons[i].cooldown = game->weapons[i].pending = 0;
    for (unsigned i = 0; i < COMBAT_HZ && game->enemies[slot].hp; ++i)
        combat_tick(game, (CombatInput){.aim = {1, 0}});
    assert(!game->enemies[slot].hp);
}

#endif
