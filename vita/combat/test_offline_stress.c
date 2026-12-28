// A full field against every triggered item, many copies each: the worst tick the on-hit chains can cost.
#include "combat_internal.h"

#include <math.h>
#include <stdio.h>
#include <time.h>

static Combat game;

static void refill(void)
{
    game.live = COMBAT_CAPACITY;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        const float angle = i * 2.399963f, distance = 0.5f + i * 0.015f;
        if (!game.enemies[i].hp)
            game.enemies[i] = (CombatEnemy){
                {game.player.x + cosf(angle) * distance, game.player.z + sinf(angle) * distance}, 4000000000u,
                COMBAT_ENEMY_NORMAL};
    }
}

static double now(void)
{
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

int main(void)
{
    enum { TICKS = 60 * COMBAT_HZ, COPIES = 20 };
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    for (unsigned item = 0; item < ITEM_COUNT; ++item)
        if (loot_item_applied(item))
            for (unsigned copy = 0; copy < COPIES; ++copy)
                combat_grant_item(&game, item);
    double total = 0, worst = 0;
    for (unsigned i = 0; i < TICKS; ++i) {
        refill();
        game.health = game.max_health;
        game.phase = COMBAT_PLAY;
        const double start = now();
        combat_tick(&game, (CombatInput){.aim = {1, 0}});
        const double spent = now() - start;
        total += spent;
        worst = spent > worst ? spent : worst;
    }
    printf("stress: %u enemies, %u ticks, mean %.3f ms, worst %.3f ms, %u kills\n", (unsigned)COMBAT_CAPACITY,
           (unsigned)TICKS, total / TICKS, worst, game.kills);
    return 0;
}
