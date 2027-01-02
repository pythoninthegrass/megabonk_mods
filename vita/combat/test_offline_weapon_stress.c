// A full field against four weapons: the stock upgrade counts, then eight extra projectiles each, forty, then two hundred.
#include "combat.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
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

static void run(const WeaponKind weapons[UPGRADE_WEAPON_SLOTS], float extra_projectiles)
{
    enum { TICKS = 60 * COMBAT_HZ };
    memset(&game, 0, sizeof game);
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.upgrades.weapon_slots = 4;
    game.upgrades.level[upgrade_for_weapon(COMBAT_SIR_OOFIE.weapon.kind)] = 0;
    for (unsigned i = 0; i < UPGRADE_WEAPON_SLOTS; ++i) {
        game.upgrades.level[upgrade_for_weapon(weapons[i])] = 1;
        game.upgrades.weapon_flat[weapons[i]][STAT_PROJECTILES] = extra_projectiles;
    }
    double total = 0, worst = 0;
    unsigned most = 0, full = 0;
    for (unsigned i = 0; i < TICKS; ++i) {
        refill();
        game.health = game.max_health;
        game.phase = COMBAT_PLAY;
        const double start = now();
        combat_tick(&game, (CombatInput){.aim = {1, 0}});
        const double spent = now() - start;
        total += spent;
        worst = spent > worst ? spent : worst;
        unsigned flying = 0;
        for (unsigned s = 0; s < COMBAT_SHOT_CAPACITY; ++s)
            flying += game.shots[s].ticks_left != 0;
        most = flying > most ? flying : most;
        full += flying == COMBAT_SHOT_CAPACITY;
    }
    assert(game.weapon_count == 4 && most > 0);
    printf("weapon stress: 4 weapons, +%.0f projectiles, %u enemies, %u ticks, mean %.3f ms, worst %.3f ms, "
           "most %u shots, full on %u ticks\n",
           extra_projectiles, (unsigned)COMBAT_CAPACITY, (unsigned)TICKS, total / TICKS, worst, most, full);
}

int main(void)
{
    static const WeaponKind sets[][UPGRADE_WEAPON_SLOTS] = {
        {WEAPON_DAGGER, WEAPON_SWORD, WEAPON_FIRESTAFF, WEAPON_REVOLVER},
        {WEAPON_AXE, WEAPON_BONE, WEAPON_BOW, WEAPON_SHOTGUN},
    };
    for (unsigned i = 0; i < 2; ++i) {
        run(sets[i], 0);
        run(sets[i], 8);
        run(sets[i], 40);
        run(sets[i], 200);
    }
}
