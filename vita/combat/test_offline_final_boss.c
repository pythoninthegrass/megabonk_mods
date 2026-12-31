#include "combat.h"

#include <assert.h>
#include <math.h>

static unsigned find_boss(const Combat *game)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp && game->enemies[i].kind == COMBAT_ENEMY_BOSS)
            return i;
    return COMBAT_CAPACITY;
}

static void kill_boss(Combat *game)
{
    game->player = game->spawner;
    assert(combat_interact(game));
    const unsigned boss = find_boss(game);
    assert(boss < COMBAT_CAPACITY);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (i != boss)
            game->enemies[i].hp = 0;
    game->live = 1;
    game->enemies[boss].hp = 1;
    game->enemies[boss].position = (CombatVec){game->player.x + 1.0f, game->player.z};
    game->weapons[0].cooldown = 0;
    for (unsigned i = 0; i < COMBAT_HZ && !game->boss_defeated; ++i)
        combat_tick(game, (CombatInput){.aim = {1, 0}});
    assert(game->boss_defeated);
}

static void advance_to_final_stage(Combat *game, uint32_t seed)
{
    combat_start_forest_tier(game, seed, &COMBAT_SIR_OOFIE, 2);
    for (unsigned stage = 0; stage < 2; ++stage) {
        kill_boss(game);
        assert(game->portal_open);
        game->player = game->spawner;
        assert(combat_exit(game) && game->stage == stage + 1);
    }
    assert(game->stage == 2 && game->tier == 2);
    assert(!game->boss_spawned && !game->boss_defeated && !game->final_swarm);
}

static void final_stage_portal_is_usable_on_arrival(void)
{
    Combat game = {0};
    advance_to_final_stage(&game, 17);
    game.player = game.spawner;
    assert(combat_interact(&game));
    assert(game.final_boss && game.phase == COMBAT_PLAY && !game.boss_defeated);
    const unsigned boss = find_boss(&game);
    assert(boss < COMBAT_CAPACITY);
    assert(!game.portal_open && !game.final_swarm);
}

static void final_arena_keeps_the_run_progress(void)
{
    Combat game = {0};
    combat_start_forest_tier(&game, 23, &COMBAT_CL4NK, 2);
    game.level = 5;
    game.xp = 2;
    game.shield = 3;
    game.silver = 7;
    game.upgrades.level[UPGRADE_REVOLVER] = 2;
    game.upgrades.level[UPGRADE_TOME_DAMAGE] = 3;
    for (unsigned stage = 0; stage < 2; ++stage) {
        kill_boss(&game);
        game.player = game.spawner;
        assert(combat_exit(&game) && game.stage == stage + 1);
    }
    const unsigned silver = game.silver, kills = game.kills;
    game.player = game.spawner;
    assert(combat_interact(&game) && game.final_boss);
    assert(game.phase == COMBAT_PLAY && game.stage == 2 && game.tier == 2);
    assert(game.level == 5 && game.xp == 2 && game.shield == 3 && game.silver == silver);
    assert(game.kills == kills && game.health > 0);
    assert(game.upgrades.level[UPGRADE_REVOLVER] == 2 && game.upgrades.level[UPGRADE_TOME_DAMAGE] == 3);
    assert(game.ticks == 0 && !game.final_swarm);
}

static void final_boss_death_opens_the_victory_exit(void)
{
    Combat game = {0};
    advance_to_final_stage(&game, 29);
    game.player = game.spawner;
    assert(combat_interact(&game) && game.final_boss);
    const unsigned boss = find_boss(&game);
    game.enemies[boss].hp = 1;
    game.enemies[boss].position = (CombatVec){game.player.x + 1.0f, game.player.z};
    game.weapons[0].cooldown = 0;
    for (unsigned i = 0; i < COMBAT_HZ && !game.boss_defeated; ++i)
        combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.boss_defeated && game.portal_open && !game.final_swarm);
    game.player = game.spawner;
    assert(combat_exit(&game) && game.phase == COMBAT_EXITED);
}

static void final_arena_has_no_swarm_and_no_regular_spawns(void)
{
    Combat game = {0};
    advance_to_final_stage(&game, 31);
    game.player = game.spawner;
    assert(combat_interact(&game) && game.final_boss);
    game.enemies[find_boss(&game)].hp = 1u << 30;
    for (unsigned i = 0; i < 700 * COMBAT_HZ; ++i) {
        game.health = 6000;
        combat_tick(&game, (CombatInput){0});
    }
    assert(game.phase == COMBAT_PLAY && !game.final_swarm);
    assert(game.live == 1 && find_boss(&game) < COMBAT_CAPACITY);
}

static unsigned enter_final_arena_from_stage_three(Combat *game, const CombatCharacter *character)
{
    combat_start_forest_tier(game, 37, character, 2);
    for (unsigned stage = 0; stage < 2; ++stage) {
        kill_boss(game);
        game->player = game->spawner;
        assert(combat_exit(game) && game->stage == stage + 1);
    }
    game->player = game->spawner;
    assert(combat_interact(game) && game->final_boss);
    const unsigned boss = find_boss(game);
    assert(boss < COMBAT_CAPACITY);
    return boss;
}

static void final_arena_boss_has_the_stage_three_boss_health(void)
{
    Combat game = {0};
    unsigned boss = enter_final_arena_from_stage_three(&game, &COMBAT_SIR_OOFIE);
    assert(game.enemies[boss].hp == 10000);
    boss = enter_final_arena_from_stage_three(&game, &COMBAT_CL4NK);
    assert(game.enemies[boss].hp == 10000);
}

static void final_arena_boss_walks_at_the_stage_three_boss_speed(void)
{
    Combat game = {0};
    const unsigned boss = enter_final_arena_from_stage_three(&game, &COMBAT_SIR_OOFIE);
    const CombatVec start = {game.player.x + 1.0f, game.player.z};
    game.enemies[boss].position = start;
    combat_tick(&game, (CombatInput){0});
    const float walked = hypotf(start.x - game.enemies[boss].position.x, start.z - game.enemies[boss].position.z);
    assert(fabsf(walked - 3.0f / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT)) < 0.0001f);
}

static void final_arena_boss_contact_costs_its_damage_less_armor(void)
{
    Combat game = {0};
    const unsigned boss = enter_final_arena_from_stage_three(&game, &COMBAT_SIR_OOFIE);
    game.enemies[boss].position = game.player;
    game.hit_cooldown = 0;
    game.shield = 0;
    const unsigned health = game.health;
    combat_tick(&game, (CombatInput){0});
    assert(game.health == (unsigned)(health - (1 - upgrades_stat(&game.upgrades, game.character, STAT_ARMOR)) * 22));
}

static void earlier_stage_bosses_have_their_pc_health(void)
{
    static const unsigned health[] = {CONTENT_ENEMY_Ent1_HP, CONTENT_ENEMY_Ent2_HP};
    Combat game = {0};
    combat_start_forest_tier(&game, 41, &COMBAT_SIR_OOFIE, 2);
    for (unsigned stage = 0; stage < 2; ++stage) {
        game.player = game.spawner;
        assert(combat_interact(&game));
        assert(game.enemies[find_boss(&game)].hp == health[stage]);
        game.enemies[find_boss(&game)].hp = 0;
        game.boss_spawned = false;
        kill_boss(&game);
        game.player = game.spawner;
        assert(combat_exit(&game));
    }
}

int main(void)
{
    final_arena_boss_has_the_stage_three_boss_health();
    final_arena_boss_walks_at_the_stage_three_boss_speed();
    final_arena_boss_contact_costs_its_damage_less_armor();
    earlier_stage_bosses_have_their_pc_health();
    final_stage_portal_is_usable_on_arrival();
    final_arena_keeps_the_run_progress();
    final_boss_death_opens_the_victory_exit();
    final_arena_has_no_swarm_and_no_regular_spawns();
}
