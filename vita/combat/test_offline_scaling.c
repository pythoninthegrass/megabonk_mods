#include "combat_internal.h"
#include "content_tables.h"
#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static Combat game;

static void start(ProgressMap map, unsigned tier)
{
    combat_start_slice(&game, 7, &COMBAT_SIR_OOFIE, map, tier);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void at_minute(float minutes)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    game.run_ticks = (unsigned)(minutes * 60 * COMBAT_HZ);
}

static unsigned spawned_hp(CombatEnemyKind kind, unsigned flags)
{
    assert(combat_spawn(&game, kind, flags));
    return game.enemies[find_slot(&game, kind)].hp;
}

static bool near(float actual, float expected)
{
    return fabsf(actual - expected) <= 0.0005f * fmaxf(1, expected);
}

static HarnessEnemy read_back(CombatEnemyKind kind)
{
    return combat_harness_enemy(&game, find_slot(&game, kind));
}

static void test_ordinary_enemies_start_below_their_table_and_grow_by_the_minute(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    // 7 x 0.8 is 5.6, which takes six whole points of damage.
    assert(spawned_hp(COMBAT_ENEMY_NORMAL, SPAWN_ORDINARY) == 6);
    assert(near(read_back(COMBAT_ENEMY_NORMAL).damage, 15 * 0.75f));
    assert(near(read_back(COMBAT_ENEMY_NORMAL).speed, 5 * 0.85f));
    assert(spawned_hp(COMBAT_ENEMY_GOBLIN_TANK, SPAWN_ORDINARY) == 32);

    at_minute(5);
    assert(spawned_hp(COMBAT_ENEMY_GOBLIN_TANK, SPAWN_ORDINARY) == 48);
    assert(near(read_back(COMBAT_ENEMY_GOBLIN_TANK).damage, 30 * 0.75f * 1.14f));
    assert(near(read_back(COMBAT_ENEMY_GOBLIN_TANK).speed, 5 * 0.85f * 1.125f));

    // Health is fixed at the spawn; damage and speed follow the run clock.
    const unsigned slot = find_slot(&game, COMBAT_ENEMY_GOBLIN_TANK);
    game.run_ticks = 10 * 60 * COMBAT_HZ;
    assert(game.enemies[slot].hp == 48);
    assert(near(read_back(COMBAT_ENEMY_GOBLIN_TANK).damage, 30 * 0.75f * 1.28f));
    assert(near(read_back(COMBAT_ENEMY_GOBLIN_TANK).speed, 5 * 0.85f * 1.25f));
}

static void test_the_clock_is_the_run_and_not_the_stage(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    // A boss kill jumps the stage clock ahead.
    game.ticks = 9 * 60 * COMBAT_HZ;
    assert(spawned_hp(COMBAT_ENEMY_GOBLIN_TANK, SPAWN_ORDINARY) == 32);
}

static void test_elites_take_ten_times_the_health_and_hit_half_again_as_hard(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    assert(spawned_hp(COMBAT_ENEMY_NORMAL, SPAWN_ORDINARY | SPAWN_ELITE) == 56);
    assert(near(read_back(COMBAT_ENEMY_NORMAL).damage, 15 * 0.75f * 1.5f));
    assert(near(read_back(COMBAT_ENEMY_NORMAL).speed, 5 * 0.85f));
    at_minute(5);
    assert(spawned_hp(COMBAT_ENEMY_GOBLIN_TANK, SPAWN_ELITE) == 480);
    assert(near(read_back(COMBAT_ENEMY_GOBLIN_TANK).damage, 30 * 0.75f * 1.14f * 1.5f));
}

static void test_swarm_enemies_are_tougher_and_faster(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    at_minute(5);
    // 40 x 0.8 x 1.5 x 1.3 is 62.4.
    assert(spawned_hp(COMBAT_ENEMY_GOBLIN_TANK, SPAWN_SWARM) == 63);
    assert(near(read_back(COMBAT_ENEMY_GOBLIN_TANK).damage, 30 * 0.75f * 1.14f));
    assert(near(read_back(COMBAT_ENEMY_GOBLIN_TANK).speed, 5 * 0.85f * 1.125f * 1.2f));
}

static void tick_through(unsigned second)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    game.health = game.max_health;
    game.hit_cooldown = COMBAT_HZ;
    for (unsigned i = 0; i < game.weapon_count; ++i)
        game.weapons[i].cooldown = COMBAT_HZ;
    game.ticks = game.run_ticks = second * COMBAT_HZ - 1;
    combat_tick(&game, (CombatInput){0});
}

static unsigned miniboss_hp(unsigned second)
{
    tick_through(second);
    unsigned slot = find_slot(&game, COMBAT_ENEMY_MINIBOSS_GOLEM);
    if (slot == COMBAT_CAPACITY)
        slot = find_slot(&game, COMBAT_ENEMY_MINIBOSS_PIG);
    assert(slot < COMBAT_CAPACITY);
    return game.enemies[slot].hp;
}

static bool within(unsigned actual, float expected)
{
    return fabsf(actual - expected) <= 1.5f;
}

static void test_timeline_minibosses_grow_by_event(void)
{
    static const unsigned SECONDS[] = {CONTENT_STAGE_Forest_1_MINIBOSS_SECONDS};
    start(PROGRESS_MAP_FOREST, 0);
    assert(within(miniboss_hp(SECONDS[0]), 250 * 0.8f * 1.3f * 3));
    assert(within(miniboss_hp(SECONDS[1]), 250 * 0.8f * 1.8f * 9));

    start(PROGRESS_MAP_FOREST, 0);
    game.boss_curses = 2;
    assert(within(miniboss_hp(SECONDS[0]), 250 * 0.8f * 1.3f * 3 * 1.32f));
}

static void test_timed_swarm_spawns_take_the_swarm_factors(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    tick_through(CONTENT_STAGE_Forest_1_SWARM_Goblin_SECONDS);
    unsigned slot = COMBAT_CAPACITY;
    for (unsigned i = 0; i < 2 * COMBAT_HZ && slot == COMBAT_CAPACITY; ++i) {
        game.health = game.max_health;
        game.hit_cooldown = COMBAT_HZ;
        for (unsigned j = 0; j < game.weapon_count; ++j)
            game.weapons[j].cooldown = COMBAT_HZ;
        combat_tick(&game, (CombatInput){0});
        for (unsigned j = 0; j < COMBAT_CAPACITY; ++j)
            if (game.enemies[j].hp && !(game.spawn_flags[j] & SPAWN_ELITE))
                slot = j;
    }
    assert(slot < COMBAT_CAPACITY && game.spawn_flags[slot] == SPAWN_SWARM);
    // 7 x 0.8 x 1.4 x 1.3 is 10.2.
    assert(game.enemies[slot].hp == 11);
}

static unsigned summon_boss(void)
{
    game.player = game.spawner;
    assert(combat_interact(&game));
    return find_slot(&game, COMBAT_ENEMY_BOSS);
}

static void test_the_stage_boss_scales_and_walks_at_its_own_speed(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    unsigned slot = summon_boss();
    assert(game.enemies[slot].hp == 7200);
    assert(near(read_back(COMBAT_ENEMY_BOSS).damage, 40 * 0.75f));
    assert(near(read_back(COMBAT_ENEMY_BOSS).speed, 7 * 0.85f));

    start(PROGRESS_MAP_FOREST, 0);
    at_minute(10);
    slot = summon_boss();
    assert(game.enemies[slot].hp == 14400);
    assert(near(read_back(COMBAT_ENEMY_BOSS).damage, 40 * 0.75f * 1.28f));
    assert(near(read_back(COMBAT_ENEMY_BOSS).speed, 7 * 0.85f * 1.25f));

    // Each curse adds a boss and 16% health to all of them.
    start(PROGRESS_MAP_FOREST, 0);
    game.boss_curses = 1;
    summon_boss();
    unsigned bosses = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game.enemies[i].hp)
            continue;
        ++bosses;
        assert(within(game.enemies[i].hp, 7200 * 1.16f));
    }
    assert(bosses == 2);
}

static void test_the_final_swarm_grows_exponentially_up_to_a_speed_cap(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    at_minute(11);
    game.final_swarm = true;
    game.swarm_ticks = 60 * COMBAT_HZ;
    // 1 + 1.1 + (4 - 1), then the swarm's 1.3.
    assert(within(spawned_hp(COMBAT_ENEMY_GREATER_GHOST, SPAWN_SWARM), 20 * 0.8f * 5.1f * 1.3f));
    assert(near(read_back(COMBAT_ENEMY_GREATER_GHOST).damage, 13 * 0.75f * (1 + 0.308f + 1)));
    assert(near(read_back(COMBAT_ENEMY_GREATER_GHOST).speed, 7 * 0.85f * (1 + 0.275f + 1.5f) * 1.2f));

    game.swarm_ticks = 10 * 60 * COMBAT_HZ;
    assert(near(read_back(COMBAT_ENEMY_GREATER_GHOST).speed, 90 * 1.2f));
    game.swarm_ticks = 14 * 60 * COMBAT_HZ;
    assert(near(read_back(COMBAT_ENEMY_GREATER_GHOST).speed, 102 * 1.2f));

    // Health stays a valid count however long the swarm lasts.
    at_minute(60);
    game.swarm_ticks = 50 * 60 * COMBAT_HZ;
    assert(spawned_hp(COMBAT_ENEMY_GHOST_RED, SPAWN_SWARM | SPAWN_ELITE) > 4000000000u);
}

static void test_the_swarm_that_ends_a_run_is_scaled(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    game.final_swarm = true;
    game.swarm_ticks = COMBAT_HZ / 2 - 1;
    tick_through(600);
    const unsigned slot = find_slot(&game, COMBAT_ENEMY_GHOST);
    assert(slot < COMBAT_CAPACITY && game.spawn_flags[slot] == SPAWN_SWARM);
    assert(within(game.enemies[slot].hp, 10 * 0.8f * 2 * 1.3f));
}

static void test_contact_costs_the_scaled_damage(void)
{
    start(PROGRESS_MAP_FOREST, 0);
    at_minute(10);
    const unsigned slot = (unsigned)combat_harness_spawn_enemy(&game, COMBAT_ENEMY_GOBLIN_TANK, game.player);
    assert(slot < COMBAT_CAPACITY && game.enemies[slot].hp == 64);
    const float armor = upgrades_stat(&game.upgrades, game.character, STAT_ARMOR);
    const float expected = game.max_health - (1 - armor) * 30 * 0.75f * 1.28f;
    game.defense_rng.state = 1;
    for (unsigned i = 0; i < 3 * COMBAT_HZ && game.health == game.max_health; ++i) {
        for (unsigned j = 0; j < game.weapon_count; ++j)
            game.weapons[j].cooldown = COMBAT_HZ;
        combat_tick(&game, (CombatInput){0});
    }
    assert(fabsf(game.health - expected) <= 1.0f);
}

static void unscaled(ProgressMap map, unsigned tier, CombatEnemyKind kind, unsigned hp, float damage)
{
    start(map, tier);
    at_minute(9);
    assert(spawned_hp(kind, SPAWN_SWARM | SPAWN_ELITE) == hp);
    assert(read_back(kind).damage == damage);
}

static void test_other_tiers_and_maps_keep_their_table_stats(void)
{
    for (unsigned tier = 1; tier < 3; ++tier) {
        unscaled(PROGRESS_MAP_FOREST, tier, COMBAT_ENEMY_NORMAL, 7, 15);
        assert(near(read_back(COMBAT_ENEMY_NORMAL).speed, 5));
    }
    start(PROGRESS_MAP_FOREST, 1);
    game.boss_curses = 1;
    at_minute(9);
    const unsigned boss = summon_boss();
    assert(game.enemies[boss].hp == CONTENT_ENEMY_Ent1_HP);
    assert(read_back(COMBAT_ENEMY_BOSS).damage == CONTENT_ENEMY_Ent1_DAMAGE);
    assert(near(read_back(COMBAT_ENEMY_BOSS).speed, 0.042f * COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT));
    unscaled(PROGRESS_MAP_DESERT, 0, COMBAT_ENEMY_MUMMY, CONTENT_ENEMY_Mummy_HP, CONTENT_ENEMY_Mummy_DAMAGE);
    unscaled(PROGRESS_MAP_GRAVEYARD, 0, COMBAT_ENEMY_GHOST, CONTENT_ENEMY_Ghost_HP, CONTENT_ENEMY_Ghost_DAMAGE);
}

int main(void)
{
    test_ordinary_enemies_start_below_their_table_and_grow_by_the_minute();
    test_the_clock_is_the_run_and_not_the_stage();
    test_elites_take_ten_times_the_health_and_hit_half_again_as_hard();
    test_swarm_enemies_are_tougher_and_faster();
    test_timeline_minibosses_grow_by_event();
    test_timed_swarm_spawns_take_the_swarm_factors();
    test_the_stage_boss_scales_and_walks_at_its_own_speed();
    test_the_final_swarm_grows_exponentially_up_to_a_speed_cap();
    test_the_swarm_that_ends_a_run_is_scaled();
    test_contact_costs_the_scaled_damage();
    test_other_tiers_and_maps_keep_their_table_stats();
    return 0;
}
