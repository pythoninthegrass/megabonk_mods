#include "content_tables.h"
#include "test_offline_util.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static Combat game;

static void start(ProgressMap map, uint32_t seed)
{
    combat_start_slice(&game, seed, &COMBAT_SIR_OOFIE, map, 0);
    if (map == PROGRESS_MAP_GRAVEYARD) {
        game.player = game.spawner;
        assert(combat_exit(&game));
    }
}

static void tick(void)
{
    game.health = game.max_health;
    game.hit_cooldown = COMBAT_HZ;
    for (unsigned i = 0; i < game.weapon_count; ++i)
        game.weapons[i].cooldown = COMBAT_HZ;
    assert(game.phase == COMBAT_PLAY);
    combat_tick(&game, (CombatInput){0});
}

static void clear(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

// Plays from just before a stage second to the end of it, on an empty field.
static void at_second(unsigned second)
{
    clear();
    game.ticks = second * COMBAT_HZ - 1;
    tick();
}

static bool close_to(float actual, float expected)
{
    return fabsf(actual - expected) < 0.001f;
}

static unsigned count_kind(CombatEnemyKind kind)
{
    unsigned count = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        count += game.enemies[i].hp && game.enemies[i].kind == kind;
    return count;
}

static unsigned kind_bit(CombatEnemyKind kind)
{
    return 1u << kind;
}

static const struct {
    CombatEnemyKind kind;
    float cost, after, speed;
    unsigned hp;
} FOREST[] = {
#define ROW(kind, id) {COMBAT_ENEMY_##kind, CONTENT_ENEMY_##id##_CREDIT_COST, CONTENT_ENEMY_##id##_SPAWN_AFTER, \
    CONTENT_ENEMY_##id##_SPEED, CONTENT_ENEMY_##id##_HP}
    ROW(NORMAL, Goblin), ROW(GOBLIN_STRONG, GoblinStrong), ROW(SLIME, Slime), ROW(BEE, Bee),
    ROW(BOOMER_SPIDER, BoomerSpider), ROW(GHOUL, Ghoul), ROW(SKELETON, Skeleton),
    ROW(SKELETON_ARMORED, ArmoredSkeleton), ROW(GOLEM, Golem), ROW(GOBLIN_TANK, GoblinTank),
    ROW(MINIBOSS_GOLEM, MinibossGolem), ROW(MINIBOSS_PIG, MinibossPig),
#undef ROW
};
enum { FOREST_KINDS = sizeof FOREST / sizeof FOREST[0] };

static float card_cost(CombatEnemyKind kind)
{
    for (unsigned i = 0; i < FOREST_KINDS; ++i)
        if (FOREST[i].kind == kind)
            return FOREST[i].cost;
    assert(!"not a Forest card");
    return 0;
}

// GetBaseCreditsPerSecondUncapped and GetNumTargetEnemies, times BaseSummoner.GetMultiplier.
static void the_rate_and_target_grow_with_the_stage_clock(void)
{
    static const struct { unsigned stage, seconds; float rate; unsigned target; } rows[] = {
        {0, 0, 1, 5}, {0, 60, 1.5f, 25}, {0, 300, 3.5f, 105}, {0, 600, 6, 205}, {0, 900, 8.5f, 205},
        {1, 60, 1.5f * 1.4f, 35}, {2, 300, 3.5f * 1.8f, 189},
    };
    start(PROGRESS_MAP_FOREST, 1);
    for (unsigned i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        game.stage = rows[i].stage;
        game.ticks = rows[i].seconds * COMBAT_HZ;
        assert(close_to(combat_credit_rate(&game), rows[i].rate));
        assert(combat_target_enemies(&game) == rows[i].target);
    }
}

static void credits_come_once_a_second_and_are_spent_every_two(void)
{
    start(PROGRESS_MAP_FOREST, 1);
    assert(game.live == 0 && game.spawning.ordinary.credits == 0);
    while (game.ticks < COMBAT_HZ - 1)
        tick();
    assert(game.spawning.ordinary.credits == 0);
    tick();
    const float first = 1 + 0.5f / 60, second = 1 + 1.0f / 60;
    assert(close_to(game.spawning.ordinary.credits, first));
    while (game.ticks < 2 * COMBAT_HZ - 1)
        tick();
    assert(game.live == 0);
    tick();
    assert(game.live > 0);
    // Every Goblin costs 1, and an elite one 2.
    float spent = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game.enemies[i].hp) {
            assert(game.enemies[i].kind == COMBAT_ENEMY_NORMAL);
            assert(game.spawn_flags[i] & SPAWN_ORDINARY);
            spent += game.live == 1 ? 2 : 1;
        }
    assert(close_to(game.spawning.ordinary.credits, first + second - spent));
}

static void the_rate_drops_to_a_quarter_at_the_target_count(void)
{
    start(PROGRESS_MAP_FOREST, 1);
    clear();
    game.ticks = 60 * COMBAT_HZ;
    const unsigned target = combat_target_enemies(&game);
    for (unsigned i = 0; i < target; ++i) {
        game.enemies[i] = (CombatEnemy){{game.player.x + 90, game.player.z}, 1, COMBAT_ENEMY_NORMAL};
        game.spawn_flags[i] = SPAWN_ORDINARY;
    }
    game.live = target;
    assert(close_to(combat_credit_rate(&game), 1.5f / 4));
    // Only the summoner's own enemies count.
    game.spawn_flags[0] = 0;
    assert(close_to(combat_credit_rate(&game), 1.5f));
}

static void spend_with(float credits, unsigned active)
{
    clear();
    game.spawning.active = active;
    game.spawning.ordinary = (CreditSummoner){.credits = credits, .spend = 2 * COMBAT_HZ - 1};
    game.ticks = COMBAT_HZ;
    tick();
}

static void only_affordable_cards_are_bought(void)
{
    const unsigned all = kind_bit(COMBAT_ENEMY_SLIME) | kind_bit(COMBAT_ENEMY_NORMAL) | kind_bit(COMBAT_ENEMY_GOBLIN_TANK);
    start(PROGRESS_MAP_FOREST, 1);
    for (uint32_t seed = 1; seed < 64; ++seed) {
        game.spawn_rng.state = seed;
        spend_with(0.7f, all);
        assert(game.live == 0 && close_to(game.spawning.ordinary.credits, 0.7f));
        spend_with(0.9f, all);
        assert(game.live == 1 && count_kind(COMBAT_ENEMY_SLIME) == 1);
        assert(close_to(game.spawning.ordinary.credits, 0.15f));
        spend_with(1.4f, all);
        assert(count_kind(COMBAT_ENEMY_GOBLIN_TANK) == 0 && game.live == 1);
    }
}

static void normal_cards_are_drawn_evenly_and_elites_at_their_weight(void)
{
    enum { ROUNDS = 400 };
    const unsigned active = kind_bit(COMBAT_ENEMY_SLIME) | kind_bit(COMBAT_ENEMY_NORMAL) | kind_bit(COMBAT_ENEMY_BEE);
    unsigned total = 0, elites = 0, goblins = 0;
    float spent = 0, normal_cost = 0;
    start(PROGRESS_MAP_FOREST, 1);
    for (unsigned round = 0; round < ROUNDS; ++round) {
        spend_with(1000, active);
        spent += 1000 - game.spawning.ordinary.credits;
        for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
            if (!game.enemies[i].hp)
                continue;
            ++total;
            elites += (game.spawn_flags[i] & SPAWN_ELITE) != 0;
            goblins += game.enemies[i].kind == COMBAT_ENEMY_NORMAL;
            normal_cost += card_cost(game.enemies[i].kind);
        }
    }
    assert(total == ROUNDS * 200);
    // The card weight 0.04 against 1, then 0.6 percent of the rest turn elite at no extra cost.
    const float cards = 0.04f / 1.04f, expected = cards + (1 - cards) * 0.006f;
    assert(fabsf((float)elites / total - expected) < 0.004f);
    assert(fabsf((float)goblins / total - 1 / 3.0f) < 0.01f);
    // Elite cards cost twice as much, so the spend runs over the plain prices by the card share alone.
    assert(fabsf(spent / normal_cost - (1 + cards)) < 0.004f);
}

static void a_cycle_buys_200_a_second_500_and_the_field_holds_240(void)
{
    start(PROGRESS_MAP_FOREST, 1);
    spend_with(1000, kind_bit(COMBAT_ENEMY_NORMAL));
    assert(game.live == 200);
    game.spawning.ordinary.spend = 2 * COMBAT_HZ - 1;
    tick();
    assert(game.live == COMBAT_CAPACITY);
    // A full field earns nothing and buys nothing.
    const float credits = game.spawning.ordinary.credits;
    game.spawning.ordinary.give = COMBAT_HZ - 1;
    game.spawning.ordinary.spend = 2 * COMBAT_HZ - 1;
    tick();
    assert(game.spawning.ordinary.credits == credits);

    clear();
    game.spawning.ordinary = (CreditSummoner){.credits = 1000, .spend = 2 * COMBAT_HZ - 1, .spawned = 497};
    game.ticks = COMBAT_HZ;
    tick();
    assert(game.live == 3);
}

static void forest_pool_holds_the_twelve_kinds_at_their_base_stats(void)
{
    start(PROGRESS_MAP_FOREST, 1);
    // Tier 1 scales these stats.
    game.tier = 1;
    unsigned pool = 0;
    for (unsigned i = 0; i < FOREST_KINDS; ++i)
        pool |= kind_bit(FOREST[i].kind);
    assert(FOREST_KINDS == 12);
    assert(game.spawning.active == kind_bit(COMBAT_ENEMY_NORMAL));
    assert(game.spawning.pool == (pool & ~kind_bit(COMBAT_ENEMY_NORMAL)));
    for (unsigned i = 0; i < FOREST_KINDS; ++i) {
        // A budget of exactly the cost, short of an elite's.
        spend_with(FOREST[i].cost, kind_bit(FOREST[i].kind));
        assert(game.live == 1 && game.enemies[0].kind == FOREST[i].kind && game.enemies[0].hp == FOREST[i].hp);
        game.forest_active = false;
        game.enemies[0].position = (CombatVec){game.player.x + 5, game.player.z};
        tick();
        const float step = game.player.x + 5 - game.enemies[0].position.x;
        assert(fabsf(step - FOREST[i].speed / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT)) < 0.00001f);
        game.forest_active = true;
    }
}

// What the pool can offer at a stage second with one kind left in it.
static bool draws(CombatEnemyKind kind, unsigned second)
{
    start(PROGRESS_MAP_FOREST, 1);
    game.spawning.pool = kind_bit(kind);
    game.spawning.last_draw = second - 60;
    at_second(second);
    return game.spawning.active & kind_bit(kind);
}

static void cards_wait_for_their_time_and_the_stage_budget(void)
{
    assert(draws(COMBAT_ENEMY_SLIME, 60));
    assert(!draws(COMBAT_ENEMY_GOLEM, 60) && !draws(COMBAT_ENEMY_GOLEM, 90) && draws(COMBAT_ENEMY_GOLEM, 91));
    assert(!draws(COMBAT_ENEMY_GOBLIN_TANK, 120) && draws(COMBAT_ENEMY_GOBLIN_TANK, 181));
    assert(!draws(COMBAT_ENEMY_MINIBOSS_GOLEM, 540) && !draws(COMBAT_ENEMY_MINIBOSS_PIG, 540));
    // At the target count the budget is a quarter: 0.75 a cycle at 1:00 buys a Slime and not a Bee.
    for (unsigned slime = 0; slime < 2; ++slime) {
        const CombatEnemyKind kind = slime ? COMBAT_ENEMY_SLIME : COMBAT_ENEMY_BEE;
        start(PROGRESS_MAP_FOREST, 1);
        game.spawning.pool = kind_bit(kind);
        game.ticks = 60 * COMBAT_HZ - 1;
        for (unsigned i = 0; i < 30; ++i) {
            game.enemies[i] = (CombatEnemy){{game.player.x + 90, game.player.z}, 1, COMBAT_ENEMY_NORMAL};
            game.spawn_flags[i] = SPAWN_ORDINARY;
        }
        game.live = 30;
        tick();
        assert((game.spawning.active & kind_bit(kind)) == (slime ? kind_bit(kind) : 0));
    }
}

static void a_drawn_card_runs_alone_for_half_the_interval(void)
{
    start(PROGRESS_MAP_FOREST, 3);
    for (unsigned second = 1; second < 60; ++second) {
        at_second(second);
        assert(game.spawning.active == kind_bit(COMBAT_ENEMY_NORMAL));
    }
    at_second(60);
    const unsigned drawn = game.spawning.active & ~kind_bit(COMBAT_ENEMY_NORMAL);
    assert(drawn && !(drawn & (drawn - 1)) && !(game.spawning.pool & drawn));
    bool goblin = false;
    for (unsigned t = 60 * COMBAT_HZ + 1; t < 100 * COMBAT_HZ; ++t) {
        clear();
        tick();
        for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
            if (!game.enemies[i].hp)
                continue;
            if (game.ticks < 90 * COMBAT_HZ)
                assert(kind_bit(game.enemies[i].kind) == drawn);
            goblin |= game.enemies[i].kind == COMBAT_ENEMY_NORMAL;
        }
    }
    assert(goblin);
}

// Plays a whole stage, clearing the field every second, and notes when the roster grew.
static unsigned play_stage(unsigned stage, unsigned seconds, unsigned draws_at[16])
{
    start(PROGRESS_MAP_FOREST, 7);
    game.stage = stage;
    unsigned count = 0, active = game.spawning.active;
    while (game.ticks < seconds * COMBAT_HZ) {
        if (game.ticks % COMBAT_HZ == 0)
            clear();
        tick();
        if (game.spawning.active != active) {
            const unsigned added = game.spawning.active & ~active;
            assert(added && !(added & (added - 1)) && game.ticks % COMBAT_HZ == 0);
            active = game.spawning.active;
            assert(count < 16);
            draws_at[count++] = game.ticks / COMBAT_HZ;
        }
    }
    return count;
}

static void draws_skip_the_minutes_an_event_starts(void)
{
    static const unsigned expected[3][7] = {
        {60, 120, 300, 360, 540}, {60, 240, 300, 480}, {60, 120, 180, 360, 420},
    };
    static const unsigned seconds[] = {CONTENT_STAGE_Forest_1_SECONDS, CONTENT_STAGE_Forest_2_SECONDS,
                                       CONTENT_STAGE_Forest_3_SECONDS};
    for (unsigned stage = 0; stage < 3; ++stage) {
        unsigned drawn[16] = {0};
        const unsigned count = play_stage(stage, seconds[stage] - 1, drawn);
        for (unsigned i = 0; i < 7 && expected[stage][i]; ++i)
            assert(i < count && drawn[i] == expected[stage][i]);
    }
}

static void minibosses_come_at_180_and_480_without_a_repeat(void)
{
    for (uint32_t seed = 1; seed <= 16; ++seed) {
        start(PROGRESS_MAP_FOREST, seed);
        CombatEnemyKind previous = COMBAT_ENEMY_KIND_COUNT;
        for (unsigned event = 0; event < 2; ++event) {
            const unsigned second = event ? 480 : 180;
            at_second(second - 1);
            assert(!count_kind(COMBAT_ENEMY_MINIBOSS_GOLEM) && !count_kind(COMBAT_ENEMY_MINIBOSS_PIG));
            at_second(second);
            assert(count_kind(COMBAT_ENEMY_MINIBOSS_GOLEM) + count_kind(COMBAT_ENEMY_MINIBOSS_PIG) == 1);
            const unsigned golem = find_slot(&game, COMBAT_ENEMY_MINIBOSS_GOLEM);
            const unsigned slot = golem < COMBAT_CAPACITY ? golem : find_slot(&game, COMBAT_ENEMY_MINIBOSS_PIG);
            assert(game.enemies[slot].hp && game.miniboss_spawn_tick[slot]);
            assert(!(game.spawn_flags[slot] & SPAWN_ORDINARY));
            assert(game.enemies[slot].kind != previous && !game.boss_spawned && !game.fight_active);
            previous = game.enemies[slot].kind;
        }
    }
}

static void a_miniboss_slows_ordinary_spawning_for_twenty_seconds(void)
{
    start(PROGRESS_MAP_FOREST, 5);
    at_second(179);
    game.spawning.ordinary = (CreditSummoner){.credits = -1000};
    while (game.ticks < 180 * COMBAT_HZ)
        tick();
    const float before = game.spawning.ordinary.credits;
    unsigned lumps = 0;
    float last = before;
    while (game.ticks < 200 * COMBAT_HZ - 1) {
        clear();
        tick();
        lumps += game.spawning.ordinary.credits != last;
        last = game.spawning.ordinary.credits;
    }
    assert(lumps == 4 || lumps == 5);
    lumps = 0;
    while (game.ticks < 220 * COMBAT_HZ) {
        clear();
        tick();
        lumps += game.spawning.ordinary.credits != last;
        last = game.spawning.ordinary.credits;
    }
    // The timer is part way to its next second when the slowdown ends.
    assert(lumps == 20 || lumps == 21);
}

static void swarms_replace_ordinary_spawning_at_240_and_420(void)
{
    static const struct { unsigned second; CombatEnemyKind kind; float cost; } swarms[] = {
        {CONTENT_STAGE_Forest_1_SWARM_Goblin_SECONDS, COMBAT_ENEMY_NORMAL, CONTENT_ENEMY_Goblin_CREDIT_COST},
        {CONTENT_STAGE_Forest_1_SWARM_GoblinStrong_SECONDS, COMBAT_ENEMY_GOBLIN_STRONG, CONTENT_ENEMY_GoblinStrong_CREDIT_COST},
    };
    assert(swarms[0].second == 240 && swarms[1].second == 420);
    for (unsigned i = 0; i < 2; ++i) {
        start(PROGRESS_MAP_FOREST, 9);
        // Leftover ordinary kinds would show if the ordinary summoner kept buying.
        game.spawning.active = kind_bit(COMBAT_ENEMY_SLIME);
        at_second(swarms[i].second - 1);
        float credits = 0;
        unsigned spawned = 0;
        while (game.ticks < (swarms[i].second + 30) * COMBAT_HZ - 1) {
            clear();
            tick();
            if (game.ticks < swarms[i].second * COMBAT_HZ)
                continue;
            if (game.ticks == swarms[i].second * COMBAT_HZ)
                credits = game.spawning.ordinary.credits;
            assert(game.spawning.ordinary.credits == credits);
            spawned += game.live;
            assert(count_kind(swarms[i].kind) == game.live);
            if (game.ticks >= (swarms[i].second + 29) * COMBAT_HZ)
                assert(game.live == 0);
        }
        // 28 lumps of 240 * cost * 0.05, less the elites' second price.
        assert(spawned <= 28 * 12 && spawned > 28 * 12 * 0.9f);
        clear();
        while (game.ticks < (swarms[i].second + 34) * COMBAT_HZ)
            tick();
        assert(count_kind(COMBAT_ENEMY_SLIME) > 0);
    }
}

static void a_new_stage_starts_a_new_summoner(void)
{
    combat_start_slice(&game, 11, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 2);
    at_second(60);
    at_second(120);
    assert(game.spawning.active != kind_bit(COMBAT_ENEMY_NORMAL));
    game.boss_spawned = game.boss_defeated = game.portal_open = true;
    game.player = game.spawner;
    assert(combat_exit(&game) && game.stage == 1);
    assert(game.live == 0 && game.spawning.active == kind_bit(COMBAT_ENEMY_NORMAL));
    assert(game.spawning.ordinary.credits == 0 && game.spawning.last_draw == 0);
}

static void a_dead_boss_ends_ordinary_spawning(void)
{
    start(PROGRESS_MAP_FOREST, 1);
    game.boss_spawned = game.boss_defeated = true;
    for (unsigned i = 0; i < 10 * COMBAT_HZ; ++i)
        tick();
    assert(game.live == 0);
}

static void a_seed_replays_the_same_stage(void)
{
    static Combat first;
    for (unsigned run = 0; run < 2; ++run) {
        start(PROGRESS_MAP_FOREST, 21);
        for (unsigned i = 0; i < 300 * COMBAT_HZ; ++i) {
            if (game.live > 100)
                clear();
            tick();
        }
        if (!run)
            first = game;
    }
    assert(!memcmp(first.enemies, game.enemies, sizeof game.enemies));
    assert(!memcmp(first.spawn_flags, game.spawn_flags, sizeof game.spawn_flags));
    assert(first.spawning.active == game.spawning.active && first.spawn_rng.state == game.spawn_rng.state);
    start(PROGRESS_MAP_FOREST, 22);
    for (unsigned i = 0; i < 300 * COMBAT_HZ; ++i) {
        if (game.live > 100)
            clear();
        tick();
    }
    assert(memcmp(first.enemies, game.enemies, sizeof game.enemies));
}

static void a_cleared_stage_never_bursts_or_stalls(void)
{
    start(PROGRESS_MAP_FOREST, 33);
    unsigned quiet = 0;
    while (game.ticks < 600 * COMBAT_HZ - 1) {
        clear();
        tick();
        quiet = game.live ? 0 : quiet + 1;
        assert(quiet <= 9 * COMBAT_HZ);
        assert(game.live <= 20);
    }
}

static void desert_and_graveyard_ordinary_spawns_use_the_economy(void)
{
    static const ProgressMap maps[] = {PROGRESS_MAP_DESERT, PROGRESS_MAP_GRAVEYARD};
    static const CombatEnemyKind starts[] = {COMBAT_ENEMY_MUMMY, COMBAT_ENEMY_GHOST};
    for (unsigned i = 0; i < 2; ++i) {
        start(maps[i], 4);
        assert(game.live == 0 && game.spawning.active == kind_bit(starts[i]));
        while (game.ticks < 2 * COMBAT_HZ - 1)
            tick();
        assert(game.live == 0);
        tick();
        assert(game.live > 0 && count_kind(starts[i]) == game.live);
    }
}

static void the_normal_crypt_keeps_its_openers_and_steady_spawns(void)
{
    combat_start_slice(&game, 4, &COMBAT_SIR_OOFIE, PROGRESS_MAP_GRAVEYARD, 0);
    assert(game.crypt.area == CRYPT_NORMAL && game.live == 20 && count_kind(COMBAT_ENEMY_GHOST) == 20);
    while (game.ticks < 5 * COMBAT_HZ)
        tick();
    assert(game.live == 25 && game.spawning.ordinary.credits == 0);
}

int main(void)
{
    the_rate_and_target_grow_with_the_stage_clock();
    credits_come_once_a_second_and_are_spent_every_two();
    the_rate_drops_to_a_quarter_at_the_target_count();
    only_affordable_cards_are_bought();
    normal_cards_are_drawn_evenly_and_elites_at_their_weight();
    a_cycle_buys_200_a_second_500_and_the_field_holds_240();
    forest_pool_holds_the_twelve_kinds_at_their_base_stats();
    cards_wait_for_their_time_and_the_stage_budget();
    a_drawn_card_runs_alone_for_half_the_interval();
    draws_skip_the_minutes_an_event_starts();
    minibosses_come_at_180_and_480_without_a_repeat();
    a_miniboss_slows_ordinary_spawning_for_twenty_seconds();
    swarms_replace_ordinary_spawning_at_240_and_420();
    a_new_stage_starts_a_new_summoner();
    a_dead_boss_ends_ordinary_spawning();
    a_seed_replays_the_same_stage();
    a_cleared_stage_never_bursts_or_stalls();
    desert_and_graveyard_ordinary_spawns_use_the_economy();
    the_normal_crypt_keeps_its_openers_and_steady_spawns();
    return 0;
}
