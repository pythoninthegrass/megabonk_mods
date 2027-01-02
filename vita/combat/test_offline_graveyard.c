#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static void start_normal_crypt(Combat *game, uint32_t seed)
{
    combat_start_slice(game, seed, &COMBAT_SIR_OOFIE, PROGRESS_MAP_GRAVEYARD, 0);
}

static void start_graveyard(Combat *game, uint32_t seed)
{
    start_normal_crypt(game, seed);
    game->player = game->spawner;
    assert(combat_exit(game));
}

static void normal_crypt_has_a_reachable_exit_and_hides_the_keys(void)
{
    Combat game = {0};
    start_normal_crypt(&game, 495261);
    CombatVec at;
    assert(game.crypt.area == CRYPT_NORMAL);
    assert(!combat_next_encounter(&game, &at));
    assert(!combat_exit(&game));
    const int exit = forest_cell(game.spawner.x, game.spawner.z);
    assert(game.routes[exit] >= 0);
    game.player = game.spawner;
    assert(combat_exit(&game) && game.phase == COMBAT_PLAY);
    assert(game.crypt.area == CRYPT_OUTDOOR);
    assert(combat_next_encounter(&game, &at));
}

static void win_coffin(Combat *game, unsigned coffin)
{
    game->player = combat_encounter_position(game, coffin);
    assert(combat_interact(game));
    static const unsigned hp[] = {1100, 2250, 5500, 9000};
    assert(game->fight_active);
    assert(game->enemies[game->fight_slot].hp == hp[game->keys]);
    if (game->keys == 1) {
        game->shield = 1;
        game->hit_cooldown = 0;
        game->weapons[0].cooldown = COMBAT_HZ;
        const unsigned health = game->health;
        combat_tick(game, (CombatInput){0});
        assert(game->shield == 0 && game->health == health);
    }
    defeat_slot(game, game->fight_slot);
}

static void graveyard_loads_with_the_960_second_clock_and_the_ghost_pool(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    assert(game.map == PROGRESS_MAP_GRAVEYARD && game.tier == 0 && game.stage == 0);
    assert(combat_stage_ticks(&game) == 960 * COMBAT_HZ);
    while (game.ticks < 2 * COMBAT_HZ)
        combat_tick(&game, (CombatInput){0});
    assert(game.live > 0);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game.enemies[i].hp)
            assert(game.enemies[i].kind == COMBAT_ENEMY_GHOST);
}

static void at_second(Combat *game, unsigned second)
{
    memset(game->enemies, 0, sizeof game->enemies);
    game->live = 0;
    game->ticks = second * COMBAT_HZ - 1;
    combat_tick(game, (CombatInput){0});
}

static void the_first_card_is_drawn_at_one_minute(void)
{
    for (uint32_t seed = 1; seed <= 32; ++seed) {
        Combat game = {0};
        start_graveyard(&game, seed);
        at_second(&game, 59);
        assert(game.spawning.active == 1u << COMBAT_ENEMY_GHOST);
        at_second(&game, 60);
        const unsigned drawn = game.spawning.active;
        assert(drawn != 1u << COMBAT_ENEMY_GHOST);
        for (unsigned second = 61; second < 90; ++second) {
            at_second(&game, second);
            assert(game.spawning.active == drawn);
        }
    }
}

static void cards_follow_the_measured_time_gates_health_and_speed(void)
{
    static const struct {
        CombatEnemyKind kind;
        unsigned seconds;
        float cost, hp, speed;
    } cards[] = {
        {COMBAT_ENEMY_GHOST, 0, 1, 10, 6},
        {COMBAT_ENEMY_ZOMBIE, 0, 1, 12, 6.5f},
        {COMBAT_ENEMY_HEAD, 0, 1, 12, 7},
        {COMBAT_ENEMY_SKELETON, 0, 1, 20, 5.5f},
        {COMBAT_ENEMY_GHOUL, 0, 1, 9, 9},
        {COMBAT_ENEMY_SKELETON_ARMORED, 90, 1.5f, 30, 4},
        {COMBAT_ENEMY_GREATER_GHOST, 180, 1.5f, 20, 7},
        {COMBAT_ENEMY_GHOST_PURPLE, 420, 1.5f, 40, 8},
        {COMBAT_ENEMY_GHOST_RED, 720, 1.5f, 100, 10},
        {COMBAT_ENEMY_SKELETON_KING, UINT32_MAX, 40, 0, 0},
        {COMBAT_ENEMY_GHOSTHAM, UINT32_MAX, 40, 0, 0},
    };
    for (unsigned i = 0; i < sizeof cards / sizeof cards[0]; ++i) {
        const unsigned bit = 1u << cards[i].kind;
        for (unsigned second = 60; second < 960; second += 60) {
            Combat game = {0};
            start_graveyard(&game, 1);
            if (cards[i].kind != COMBAT_ENEMY_GHOST)
                assert(game.spawning.pool & bit);
            game.spawning.pool = bit;
            game.spawning.active = 0;
            game.spawning.last_draw = second - 60;
            at_second(&game, second);
            static const unsigned events[] = {180, 240, 420, 480, 600, 660, 780, 840};
            bool event = false;
            for (unsigned at = 0; at < sizeof events / sizeof events[0]; ++at)
                event |= events[at] == second;
            assert(!game.spawning.active == (event || second <= cards[i].seconds));
        }
        if (!cards[i].hp)
            continue;

        Combat game = {0};
        start_graveyard(&game, 1);
        game.spawning.active = bit;
        game.spawning.ordinary = (CreditSummoner){.credits = cards[i].cost, .spend = 2 * COMBAT_HZ - 1};
        at_second(&game, 1);
        assert(game.live >= 1 && game.enemies[0].kind == cards[i].kind && game.enemies[0].hp == cards[i].hp);
        game.forest_active = false;
        game.enemies[0].position = (CombatVec){game.player.x + 5, game.player.z};
        const float before = game.enemies[0].position.x;
        combat_tick(&game, (CombatInput){0});
        assert(fabsf(before - game.enemies[0].position.x -
                     cards[i].speed / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT)) < 0.00001f);
    }
}

static void timed_swarms_add_one_enemy_a_second_beside_ordinary_spawns(void)
{
    static const unsigned starts[] = {240, 480, 660, 840};
    static const CombatEnemyKind kinds[] = {
        COMBAT_ENEMY_GHOST, COMBAT_ENEMY_GREATER_GHOST, COMBAT_ENEMY_GHOST_PURPLE, COMBAT_ENEMY_GHOST_RED,
    };
    for (unsigned i = 0; i < sizeof starts / sizeof starts[0]; ++i) {
        for (int offset = -1; offset <= 30; ++offset) {
            Combat game = {0};
            start_graveyard(&game, 1);
            game.spawning.active = 1u << COMBAT_ENEMY_ZOMBIE;
            game.spawning.pool = 0;
            // Any count of ordinary enemies leaves the swarm alone.
            game.spawning.ordinary = (CreditSummoner){.credits = 80, .spend = 2 * COMBAT_HZ - 1};
            at_second(&game, starts[i] + offset);
            unsigned swarm = 0;
            for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
                swarm += game.enemies[slot].hp && game.enemies[slot].kind == kinds[i];
            assert(swarm == (offset >= 0 && offset < 30));
            assert(game.live > 60);
        }
    }
}

static void four_coffins_each_hold_a_miniboss_fight_that_drops_one_key(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    assert(game.keys == 0);
    game.player = game.spawner;
    assert(!combat_interact(&game));
    for (unsigned coffin = 0; coffin < COMBAT_COFFINS; ++coffin) {
        game.player = combat_encounter_position(&game, coffin);
        assert(combat_interact(&game));
        if (coffin + 1 < COMBAT_COFFINS) {
            game.player = combat_encounter_position(&game, coffin + 1);
            assert(!combat_interact(&game));
            game.player = combat_encounter_position(&game, coffin);
        }
        defeat_slot(&game, game.fight_slot);
        assert(game.keys == coffin + 1);
        assert(!combat_interact(&game));
    }
}

static void tick_steps(Combat *game, unsigned steps)
{
    game->health = 1000;
    for (unsigned i = 0; i < steps; ++i) {
        if (game->phase == COMBAT_UPGRADE)
            assert(combat_choose(game, 0));
        assert(game->phase == COMBAT_PLAY);
        combat_tick(game, (CombatInput){0});
    }
}

static void the_four_key_crypt_starts_its_timer_only_at_the_trigger(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    for (unsigned coffin = 0; coffin < COMBAT_COFFINS; ++coffin) {
        game.player = game.spawner;
        assert(!combat_interact(&game) && !game.boss_spawned);
        win_coffin(&game, COMBAT_COFFINS - 1 - coffin);
    }
    game.player = game.spawner;
    assert(combat_interact(&game) && game.crypt.area == CRYPT_TIMED && !game.boss_spawned);
    const unsigned limit = game.crypt.limit_ticks;
    assert(limit == COMBAT_HZ * (game.crypt.room_seconds[0] + game.crypt.room_seconds[1] +
                                 game.crypt.room_seconds[2]));
    assert(limit >= 40 * COMBAT_HZ && limit <= 78 * COMBAT_HZ);
    tick_steps(&game, limit + COMBAT_HZ);
    assert(!game.crypt.timer_started && find_slot(&game, COMBAT_ENEMY_OVERTIME_GHOST) == COMBAT_CAPACITY);
    game.player = game.crypt.trigger;
    tick_steps(&game, 1);
    assert(game.crypt.timer_started);
    tick_steps(&game, limit);
    assert(find_slot(&game, COMBAT_ENEMY_OVERTIME_GHOST) == COMBAT_CAPACITY);
    tick_steps(&game, 1);
    unsigned ghost = find_slot(&game, COMBAT_ENEMY_OVERTIME_GHOST);
    assert(ghost < COMBAT_CAPACITY);
    game.hit_cooldown = 7 * COMBAT_HZ; // GhostInvincible's contact kills
    tick_steps(&game, 3 * COMBAT_HZ);
    assert(game.enemies[ghost].hp == UINT32_MAX);
    game.enemies[ghost].hp = 0;
    --game.live;
    tick_steps(&game, 3 * COMBAT_HZ);
    assert(find_slot(&game, COMBAT_ENEMY_OVERTIME_GHOST) == COMBAT_CAPACITY);
    game.player = game.spawner;
    assert(combat_exit(&game) && game.crypt.area == CRYPT_BOSS_ROOM);
    tick_steps(&game, 3 * COMBAT_HZ - 1);
    assert(!game.boss_spawned && !combat_exit(&game));
    tick_steps(&game, 1);
    assert(game.boss_spawned);
    const unsigned boss = find_slot(&game, COMBAT_ENEMY_BOSS);
    assert(boss < COMBAT_CAPACITY);
    assert(game.enemies[boss].hp == 500000);

    static const unsigned armor[] = {99, 95, 80, 60, 0};
    assert(combat_crypt_armor(&game) == armor[0] && combat_crypt_shields(&game) == 4);
    const unsigned full_hp = game.enemies[boss].hp;
    game.player = (CombatVec){game.enemies[boss].position.x - 1, game.enemies[boss].position.z};
    game.weapons[0].cooldown = game.weapons[0].pending = 0;
    tick_steps(&game, 1);
    assert(game.enemies[boss].hp == full_hp && game.crypt.boss_damage_remainder > 0);
    game.player = combat_crypt_lamp_position(0);
    tick_steps(&game, COMBAT_HZ);
    assert(game.crypt.lamps[0].charge == COMBAT_HZ);
    game.player = game.spawner;
    tick_steps(&game, COMBAT_HZ / 4);
    assert(game.crypt.lamps[0].charge == 0);
    for (unsigned lamp = 0; lamp < 4; ++lamp) {
        game.player = combat_crypt_lamp_position(lamp);
        tick_steps(&game, 3 * COMBAT_HZ - 1);
        assert(!game.crypt.lamps[lamp].remaining);
        tick_steps(&game, 1);
        const unsigned remaining = game.crypt.lamps[lamp].remaining;
        assert(remaining >= 20 * COMBAT_HZ && remaining < 75 * COMBAT_HZ && remaining % COMBAT_HZ == 0);
        tick_steps(&game, 1);
        assert(game.crypt.lamps[lamp].remaining == remaining);
        assert(combat_crypt_armor(&game) == armor[lamp + 1] && combat_crypt_shields(&game) == 3 - lamp);
    }
    game.crypt.lamps[0].remaining = 1;
    tick_steps(&game, 1);
    assert(!game.crypt.lamps[0].charge && combat_crypt_armor(&game) == 60);
    game.player = combat_crypt_lamp_position(0);
    tick_steps(&game, 3 * COMBAT_HZ);
    assert(combat_crypt_armor(&game) == 0);
    game.player = (CombatVec){game.enemies[boss].position.x - 1, game.enemies[boss].position.z};
    game.weapons[0].cooldown = game.weapons[0].pending = 0;
    tick_steps(&game, 1);
    assert(game.enemies[boss].hp < full_hp);

    game.player = (CombatVec){60, 60};
    game.crypt.activated_at = 0;
    game.ticks = 36 * COMBAT_HZ;
    game.shield = 0;
    const float first_lava_hit = roundf(1 + 0.05f * combat_character_health(game.character)) * 1.15f;
    tick_steps(&game, 1);
    assert(fabsf(game.crypt.lava_damage - first_lava_hit) < 0.001f);
    // Lava bypasses evasion and is reduced by armor; tick_steps starts from 1000 health.
    assert(game.health == (unsigned)(1000 - (1 - upgrades_stat(&game.upgrades, game.character, STAT_ARMOR)) * game.crypt.lava_damage));
    tick_steps(&game, COMBAT_HZ);
    assert(fabsf(game.crypt.lava_damage - first_lava_hit * 1.15f) < 0.001f);
    // The hit window refuses lava as it does every source.
    game.hit_cooldown = 2 * COMBAT_HZ;
    tick_steps(&game, COMBAT_HZ);
    assert(fabsf(game.crypt.lava_damage - first_lava_hit * 1.15f * 1.15f) < 0.001f && game.health == 1000);
    game.hit_cooldown = 0;
    game.player = game.spawner;
    tick_steps(&game, 6 * COMBAT_HZ);
    game.player = (CombatVec){60, 60};
    tick_steps(&game, 1);
    assert(fabsf(game.crypt.lava_damage - first_lava_hit) < 0.001f);

    game.player = game.spawner;
    defeat_slot(&game, boss);
    assert(game.boss_defeated && game.portal_open && combat_can_exit(&game));
    assert(!combat_crypt_gate_open(&game));
    tick_steps(&game, 3 * COMBAT_HZ);
    assert(combat_crypt_gate_open(&game));
    assert(combat_exit(&game) && game.phase == COMBAT_EXITED);
    ForestProgress progress = {0};
    progress.flags = forest_progress_run_clear_flag(game.map, game.tier, game.stage, game.boss_defeated);
    forest_progress_record(&progress, game.boss_defeated, game.kills, game.level);
    assert(forest_progress_store_offline("graveyard-route.dat", &progress));
    ForestProgress loaded = {0};
    assert(forest_progress_load("graveyard-route.dat", &loaded));
    assert((loaded.flags & GRAVEYARD_CLEAR) && loaded.runs == 1 && loaded.clears == 1);
}

static void a_defeat_leaves_no_clear_bit(void)
{
    Combat game = {0};
    start_graveyard(&game, 495261);
    assert(forest_progress_run_clear_flag(game.map, game.tier, game.stage, game.boss_defeated) == 0);
}

static void every_encounter_cell_is_reachable_on_many_seeds(void)
{
    for (uint32_t seed = 1; seed <= 64; ++seed) {
        Combat game = {0};
        start_graveyard(&game, seed);
        int16_t next[FOREST_CELLS];
        forest_routes(&game.forest, game.forest.start, next);
        int cells[COMBAT_COFFINS + 1];
        for (unsigned i = 0; i < COMBAT_COFFINS; ++i) {
            const CombatVec at = combat_encounter_position(&game, i);
            cells[i] = forest_cell(at.x, at.z);
            assert(cells[i] >= 0 && cells[i] != game.forest.start && cells[i] != game.forest.first);
            assert(cells[i] == game.forest.start || next[cells[i]] >= 0);
            for (unsigned j = 0; j < i; ++j)
                assert(cells[i] != cells[j]);
        }
        assert(next[game.forest.first] >= 0);
    }
}

static void miniboss_timeline_is_independent_of_coffin_keys(void)
{
    static const unsigned seconds[] = {180, 420, 600, 780};
    Combat game = {0};
    start_graveyard(&game, 1);
    unsigned previous = COMBAT_ENEMY_KIND_COUNT;
    for (unsigned event = 0; event < 4; ++event) {
        game.ticks = seconds[event] * COMBAT_HZ - 2;
        combat_tick(&game, (CombatInput){0});
        assert(find_slot(&game, COMBAT_ENEMY_SKELETON_KING) == COMBAT_CAPACITY);
        assert(find_slot(&game, COMBAT_ENEMY_GHOSTHAM) == COMBAT_CAPACITY);
        combat_tick(&game, (CombatInput){0});
        unsigned slot = find_slot(&game, COMBAT_ENEMY_SKELETON_KING);
        if (slot == COMBAT_CAPACITY)
            slot = find_slot(&game, COMBAT_ENEMY_GHOSTHAM);
        assert(slot < COMBAT_CAPACITY);
        assert(game.enemies[slot].hp == 320);
        if (event % 2)
            assert(game.enemies[slot].kind != previous);
        previous = game.enemies[slot].kind;
        defeat_slot(&game, slot);
        assert(!game.keys && !game.fight_active && !game.boss_defeated);
    }
}

int main(void)
{
    miniboss_timeline_is_independent_of_coffin_keys();
    normal_crypt_has_a_reachable_exit_and_hides_the_keys();
    graveyard_loads_with_the_960_second_clock_and_the_ghost_pool();
    the_first_card_is_drawn_at_one_minute();
    cards_follow_the_measured_time_gates_health_and_speed();
    timed_swarms_add_one_enemy_a_second_beside_ordinary_spawns();
    four_coffins_each_hold_a_miniboss_fight_that_drops_one_key();
    the_four_key_crypt_starts_its_timer_only_at_the_trigger();
    a_defeat_leaves_no_clear_bit();
    every_encounter_cell_is_reachable_on_many_seeds();
    return 0;
}
