// PC contact cadence in 60 Hz ticks: 0.3 s an enemy (18), a 0.05 s shared window (3), and the 0.18 s contact block (11).
#include "test_offline_util.h"

enum { HEALTH = 100000, LOG = 64 };

typedef struct {
    unsigned tick[LOG], count;
} Hits;

static Combat *start(void)
{
    static Combat game;
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.health = game.max_health = HEALTH;
    game.weapons[0].cooldown = 100000;
    for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
        game.enemies[slot].hp = 0;
    game.live = 0;
    return &game;
}

static void place(Combat *game, unsigned slot)
{
    game->enemies[slot] = (CombatEnemy){game->player, 100000, COMBAT_ENEMY_NORMAL};
    ++game->live;
}

// Only the enemies a fixture placed take part, and they stay on the player.
static void step(Combat *game, unsigned placed)
{
    for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot) {
        if (slot >= placed)
            game->enemies[slot].hp = 0;
        else if (game->enemies[slot].hp)
            game->enemies[slot].position = game->player;
    }
    game->weapons[0].cooldown = 100000;
    combat_tick(game, (CombatInput){0});
}

// The ticks, counted from 1, on which the player lost health.
static Hits run(Combat *game, unsigned placed, unsigned ticks)
{
    Hits hits = {0};
    for (unsigned tick = 1; tick <= ticks; ++tick) {
        const unsigned before = game->health;
        step(game, placed);
        if (game->health < before) {
            assert(hits.count < LOG);
            hits.tick[hits.count++] = tick;
        }
    }
    return hits;
}

static void expect(Hits hits, const unsigned *ticks, unsigned count)
{
    assert(hits.count == count);
    for (unsigned i = 0; i < count; ++i)
        assert(hits.tick[i] == ticks[i]);
}

static void one_enemy_hits_every_18_ticks(void)
{
    Combat *game = start();
    place(game, 0);
    static const unsigned ticks[] = {1, 19, 37, 55};
    expect(run(game, 1, 60), ticks, 4);
}

// The two refused in the first step wait out their own cooldowns too.
static void enemies_touching_together_share_one_hit_per_cooldown(void)
{
    Combat *game = start();
    for (unsigned slot = 0; slot < 3; ++slot)
        place(game, slot);
    static const unsigned ticks[] = {1, 19, 37, 55};
    expect(run(game, 3, 60), ticks, 4);
}

// A contact the block hides costs nothing, so enemies out of step hit every 11 ticks.
static void a_late_arrival_hits_when_the_block_ends(void)
{
    Combat *game = start();
    place(game, 0);
    assert(run(game, 1, 4).count == 1);
    place(game, 1);
    static const unsigned ticks[] = {8, 19, 30, 41};
    expect(run(game, 2, 42), ticks, 4);
}

static void leaving_and_touching_again_does_not_reset_the_cooldown(void)
{
    Combat *game = start();
    place(game, 0);
    assert(run(game, 1, 1).count == 1);
    game->enemies[0].hp = 0;
    assert(run(game, 1, 11).count == 0);
    place(game, 0);
    static const unsigned ticks[] = {7};
    expect(run(game, 1, 10), ticks, 1);
}

// A slot reused for another enemy keeps the cooldown, as the pinned build's pooled GameObject does.
static void a_reused_slot_keeps_the_cooldown(void)
{
    Combat *game = start();
    place(game, 0);
    assert(run(game, 1, 1).count == 1);
    place(game, 0);
    game->enemies[0].kind = COMBAT_ENEMY_GOBLIN_STRONG;
    static const unsigned ticks[] = {18};
    expect(run(game, 1, 20), ticks, 1);
}

// Refused while more than 0.1 s of the 0.15 s window remains: the hit's tick and the next two.
static void the_shared_window_opens_on_the_third_tick(void)
{
    for (unsigned wait = 1; wait <= 3; ++wait) {
        Combat *game = start();
        place(game, 0);
        assert(run(game, 1, 1).count == 1);
        for (unsigned tick = 1; tick < wait; ++tick)
            step(game, 0);
        game->contact_block = 0;
        place(game, 1);
        game->enemies[0].hp = 0;
        const unsigned before = game->health;
        step(game, 2);
        assert((game->health < before) == (wait == 3));
    }
}

static void a_refused_hit_consumes_no_roll_and_does_nothing(void)
{
    Combat *game = start();
    place(game, 0);
    step(game, 1);
    const uint32_t roll = game->defense_rng.state;
    const unsigned health = game->health, ready = game->shield_ready_tick, hurt = game->hurt_tick;
    game->contact_block = 0;
    place(game, 1);
    step(game, 2);
    assert(game->defense_rng.state == roll && game->health == health);
    assert(game->shield_ready_tick == ready && game->hurt_tick == hurt);
    assert(game->contact_ready[1] == game->run_ticks + 18);
}

static void an_evaded_hit_opens_no_window_and_no_block(void)
{
    Combat *game = start();
    game->upgrades.item_addition[STAT_EVASION] = 1000000;
    place(game, 0);
    step(game, 1);
    assert(game->health == HEALTH && !game->hit_cooldown && !game->contact_block);
    assert(game->contact_ready[0] == game->run_ticks + 18);
}

static void a_shield_absorbed_hit_opens_both(void)
{
    Combat *game = start();
    game->shield = game->max_shield = 500;
    place(game, 0);
    step(game, 1);
    assert(game->health == HEALTH && game->shield < 500);
    assert(game->hit_cooldown && game->contact_block);
}

static void the_lethal_hit_ends_the_run(void)
{
    Combat *game = start();
    game->health = 1;
    place(game, 0);
    place(game, 1);
    step(game, 2);
    assert(!game->health && game->phase == COMBAT_DEFEAT);
    const uint32_t roll = game->defense_rng.state;
    step(game, 2);
    assert(game->defense_rng.state == roll);
}

static void the_timers_hold_while_a_menu_is_open(void)
{
    Combat *game = start();
    place(game, 0);
    step(game, 1);
    const unsigned window = game->hit_cooldown, block = game->contact_block, ticks = game->run_ticks;
    game->phase = COMBAT_UPGRADE;
    assert(run(game, 1, 30).count == 0);
    assert(game->hit_cooldown == window && game->contact_block == block && game->run_ticks == ticks);
}

static void the_benchmark_takes_no_contact_damage(void)
{
    Combat *game = start();
    assert(combat_benchmark(game, 100, false));
    const unsigned health = game->health;
    for (unsigned i = 0; i < 100; ++i)
        game->enemies[i].position = game->player;
    combat_tick(game, (CombatInput){0});
    assert(game->health == health && !game->contact_block);
}

int main(void)
{
    one_enemy_hits_every_18_ticks();
    enemies_touching_together_share_one_hit_per_cooldown();
    a_late_arrival_hits_when_the_block_ends();
    leaving_and_touching_again_does_not_reset_the_cooldown();
    a_reused_slot_keeps_the_cooldown();
    the_shared_window_opens_on_the_third_tick();
    a_refused_hit_consumes_no_roll_and_does_nothing();
    an_evaded_hit_opens_no_window_and_no_block();
    a_shield_absorbed_hit_opens_both();
    the_lethal_hit_ends_the_run();
    the_timers_hold_while_a_menu_is_open();
    the_benchmark_takes_no_contact_damage();
}
