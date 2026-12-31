#include "combat.h"

#include <assert.h>
#include <string.h>

static void reset(Combat *game)
{
    combat_start_forest(game, 42);
    memset(&game->forest, 0, sizeof game->forest);
    memset(game->enemies, 0, sizeof game->enemies);
    game->live = 0;
    game->player = (CombatVec){4, 4};
    game->aim = (CombatVec){-1, 0};
    game->boss_defeated = true;
}

static void target(Combat *game, unsigned slot, unsigned identity, float x, unsigned hp)
{
    game->enemies[slot] = (CombatEnemy){.position = {x, 4}, .hp = hp};
    game->forest_enemy_id[slot] = identity;
    ++game->live;
}

static void tick(Combat *game, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        combat_tick(game, (CombatInput){0});
}

static unsigned flying(const Combat *game)
{
    unsigned count = 0;
    for (unsigned i = 0; i < COMBAT_SHOT_CAPACITY; ++i)
        count += game->shots[i].ticks_left != 0;
    return count;
}

static void homing_and_bounce(void)
{
    static Combat game;
    reset(&game);
    target(&game, 0, 1, 5.5f, 40);
    target(&game, 1, 2, 7.0f, 40);
    target(&game, 2, 3, 9.5f, 40);
    tick(&game, 1);
    assert(flying(&game) == 1 && game.enemies[0].hp == 40);
    tick(&game, 28);
    assert(game.enemies[0].hp == 31 && game.enemies[1].hp == 31);
    assert(game.enemies[2].hp == 40 && !flying(&game));
}

static void lost_target_is_not_a_reused_slot(void)
{
    static Combat game;
    reset(&game);
    target(&game, 0, 1, 5.5f, 40);
    target(&game, 1, 2, 7.0f, 40);
    tick(&game, 1);
    assert(flying(&game) == 1);
    game.forest_enemy_id[0] = 3;
    game.enemies[1].hp = 1;
    tick(&game, 28);
    assert(game.enemies[1].hp == 0 && game.kills == 1);
    /* The in-flight projectile may bounce to slot zero after hitting slot one. */
    reset(&game);
    target(&game, 0, 1, 5.5f, 40);
    tick(&game, 1);
    game.enemies[0].hp = 0;
    tick(&game, 1);
    assert(!flying(&game));
}

static void upgrades_and_pause(void)
{
    static Combat game;
    reset(&game);
    game.upgrades.weapon_flat[WEAPON_DAGGER][STAT_DAMAGE] = 2;
    game.upgrades.weapon_flat[WEAPON_DAGGER][STAT_PROJECTILE_BOUNCES] = 2;
    target(&game, 0, 1, 5.5f, 70);
    target(&game, 1, 2, 6.9f, 70);
    tick(&game, 1);
    assert(flying(&game) == 1);
    game.phase = COMBAT_UPGRADE;
    CombatShot shot = game.shots[0];
    tick(&game, 20);
    assert(game.shots[0].ticks_left == shot.ticks_left && game.shots[0].position.x == shot.position.x);
    game.phase = COMBAT_PLAY;
    tick(&game, 60);
    assert(game.enemies[0].hp == 48 && game.enemies[1].hp == 48 && !flying(&game));
}

static void no_target_outside_range(void)
{
    static Combat game;
    reset(&game);
    target(&game, 0, 1, 16, 40);
    tick(&game, 2);
    assert(!flying(&game) && game.enemies[0].hp == 40);
}

int main(void)
{
    homing_and_bounce();
    lost_target_is_not_a_reused_slot();
    upgrades_and_pause();
    no_target_outside_range();
}
