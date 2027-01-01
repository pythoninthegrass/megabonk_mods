// Builds without COMBAT_OFFLINE keep one contact hit a second for the whole player.
#include "combat.h"

#include <assert.h>

int main(void)
{
    static Combat game;
#ifdef COMBAT_FOREST_RUN
    combat_start_forest(&game, 495261);
#else
    combat_start(&game);
#endif
    for (unsigned tick = 1; tick <= 3 * COMBAT_HZ; ++tick) {
        for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
            game.enemies[slot].hp = 0;
        for (unsigned slot = 0; slot < 3; ++slot)
            game.enemies[slot] = (CombatEnemy){game.player, 100000, COMBAT_ENEMY_NORMAL};
        game.live = 3;
        game.cooldown = 100000;
#ifdef COMBAT_FOREST_RUN
        game.weapons[0].cooldown = 100000;
#endif
        combat_tick(&game, (CombatInput){0});
        assert(game.health == 6 - (tick + COMBAT_HZ - 1) / COMBAT_HZ);
    }
}
