#include "combat.h"

#include <assert.h>
#include <math.h>
#include <string.h>

enum { MAX_WALK_TICKS = 240, MAX_AIR_TICKS = 2000, SWEEP_SEEDS = 64 };

static Combat flat_run(const CombatCharacter *character)
{
    Combat game = {0};
    combat_start_forest_as(&game, 495261, character);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    game.shield = 0;
    game.harness.spawns_off = true;
    for (int cell = 0; cell < FOREST_CELLS; ++cell)
        game.forest.tiles[cell] = (ForestTile){0};
    return game;
}

static int stand_on(Combat *game, int cell, float east_offset)
{
    game->player = (CombatVec){forest_center_x(cell) + east_offset, forest_center_z(cell)};
    game->player_height = forest_surface(&game->forest, game->player.x, game->player.z);
    game->player_velocity = 0;
    return cell + FOREST_SIDE;
}

static float ground(const Combat *game)
{
    return forest_surface(&game->forest, game->player.x, game->player.z);
}

static unsigned walk_east(Combat *game, unsigned ticks, bool *airborne)
{
    unsigned landed_at = 0;
    for (unsigned i = 0; i < ticks; ++i) {
        combat_tick(game, (CombatInput){.move = {1, 0}});
        if (game->player_height > ground(game))
            *airborne = true;
        else if (*airborne && !landed_at)
            landed_at = i + 1;
    }
    return landed_at;
}

static void walking_off_a_raised_cell_lowers_the_player(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    const int cell = 7 * FOREST_SIDE + 7;
    game.forest.tiles[cell].height = 1;
    const int lower = stand_on(&game, cell, 3.5f);
    bool airborne = false;
    walk_east(&game, MAX_WALK_TICKS, &airborne);
    assert(forest_cell(game.player.x, game.player.z) >= lower);
    assert(airborne);
    assert(game.player_height == ground(&game) && game.player_height == 0 && game.player_velocity == 0);
    assert(game.health == 150 && game.phase == COMBAT_PLAY);
}

static void a_higher_neighbor_still_blocks_the_walk(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    const int cell = 7 * FOREST_SIDE + 7;
    const int higher = stand_on(&game, cell, 3.5f);
    game.forest.tiles[higher].height = 2;
    bool airborne = false;
    walk_east(&game, MAX_WALK_TICKS, &airborne);
    assert(forest_cell(game.player.x, game.player.z) == cell);
    assert(game.player.x < forest_center_x(cell) + FOREST_TILE_WIDTH * 0.5f && game.player_height == 0);
}

static void a_jump_does_not_clear_a_terrace_wall(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    const int cell = 7 * FOREST_SIDE + 7;
    const int higher = stand_on(&game, cell, 3.5f);
    game.forest.tiles[higher].height = 1;
    combat_tick(&game, (CombatInput){.move = {1, 0}, .jump = true});
    for (unsigned i = 0; i < MAX_WALK_TICKS; ++i)
        combat_tick(&game, (CombatInput){.move = {1, 0}});
    assert(forest_cell(game.player.x, game.player.z) == cell && game.player_height == 0);
}

static void a_jump_over_a_ledge_still_lands_on_the_lower_cell(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    const int cell = 7 * FOREST_SIDE + 7;
    game.forest.tiles[cell].height = 1;
    const int lower = stand_on(&game, cell, 3.5f);
    combat_tick(&game, (CombatInput){.move = {1, 0}, .jump = true});
    for (unsigned i = 0; i < MAX_WALK_TICKS; ++i)
        combat_tick(&game, (CombatInput){.move = {1, 0}});
    assert(forest_cell(game.player.x, game.player.z) >= lower && game.player_height == ground(&game));
}

static void the_walk_rule_only_differs_from_the_enemy_rule_on_drops(void)
{
    for (unsigned seed = 1; seed <= SWEEP_SEEDS; ++seed) {
        ForestMap map;
        forest_generate(&map, seed);
        for (int cell = 0; cell < FOREST_CELLS; ++cell) {
            for (unsigned direction = 0; direction < 4; ++direction) {
                const int near = forest_neighbor(cell, direction);
                if (near < 0)
                    continue;
                const float x = 0.5f * (forest_center_x(cell) + forest_center_x(near));
                const float z = 0.5f * (forest_center_z(cell) + forest_center_z(near));
                const float feet = forest_tile_surface(&map, cell, x, z);
                const float target = forest_tile_surface(&map, near, x, z);
                const bool old_rule = forest_can_move(&map, forest_center_x(cell), forest_center_z(cell), forest_center_x(near),
                                                      forest_center_z(near));
                const bool walk = forest_can_walk(&map, forest_center_x(cell), forest_center_z(cell), forest_center_x(near),
                                                  forest_center_z(near), feet);
                assert(walk == (old_rule || target < feet - 0.01f));
                assert(!walk || target <= feet + 0.01f);
            }
        }
    }
}

static void every_layout_stays_traversable_from_spawn_to_shrine(void)
{
    for (unsigned seed = 1; seed <= SWEEP_SEEDS; ++seed) {
        Combat game = {0};
        combat_start_forest_as(&game, seed, &COMBAT_SIR_OOFIE);
        memset(game.enemies, 0, sizeof game.enemies);
        game.live = 0;
        game.health = 1000;
        int16_t next[FOREST_CELLS];
        forest_routes(&game.forest, game.forest.first, next);
        int cell = forest_cell(game.player.x, game.player.z);
        assert(cell == game.forest.start && next[cell] >= 0);
        unsigned guard = 0;
        while (cell != game.forest.first && guard++ < FOREST_CELLS) {
            const int step = next[cell];
            for (unsigned i = 0; i < MAX_WALK_TICKS && forest_cell(game.player.x, game.player.z) != step; ++i) {
                const float dx = forest_center_x(step) - game.player.x, dz = forest_center_z(step) - game.player.z;
                const float length = sqrtf(dx * dx + dz * dz);
                combat_tick(&game, (CombatInput){.move = {dx / length, dz / length}});
            }
            assert(forest_cell(game.player.x, game.player.z) == step);
            cell = step;
        }
        assert(cell == game.forest.first && game.phase == COMBAT_PLAY);
    }
}

static void the_map_edge_still_blocks_walking_jumping_and_falling(void)
{
    static const CombatVec directions[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (unsigned i = 0; i < 4; ++i) {
        Combat game = flat_run(&COMBAT_SIR_OOFIE);
        stand_on(&game, 7 * FOREST_SIDE + 7, 0);
        game.health = 1000;
        combat_tick(&game, (CombatInput){.move = directions[i], .jump = true});
        for (unsigned tick = 0; tick < 4000; ++tick)
            combat_tick(&game, (CombatInput){.move = directions[i]});
        assert(forest_cell(game.player.x, game.player.z) >= 0 && game.phase == COMBAT_PLAY);
        assert(game.player_height == ground(&game) && game.player_velocity == 0);
    }
}

static void fall_damage_follows_the_stock_formula(void)
{
    assert(combat_fall_damage_points(29, &COMBAT_SIR_OOFIE) == 0);
    assert(combat_fall_damage_points(36.9f, &COMBAT_SIR_OOFIE) == 0);
    assert(combat_fall_damage_points(59, &COMBAT_FOX) == 21);
    assert(combat_fall_damage_points(154, &COMBAT_FOX) == 72);
    assert(combat_fall_damage_points(234, &COMBAT_FOX) == 115);
    assert(combat_fall_damage_points(59, &COMBAT_CL4NK) == 10);
    assert(combat_fall_damage_points(38.9f, &COMBAT_CL4NK) == 0);
}

static float drop_and_return_impact_speed(Combat *game, float drop)
{
    const float cell_ground = ground(game);
    game->player_height = cell_ground + drop;
    game->player_velocity = 0;
    float impact = 0;
    for (unsigned i = 0; i < MAX_AIR_TICKS && game->player_height > ground(game); ++i) {
        impact = -game->player_velocity;
        combat_tick(game, (CombatInput){0});
    }
    return impact * COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT;
}

static void a_long_fall_costs_the_stock_damage_less_armor(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    const float speed = drop_and_return_impact_speed(&game, 40);
    const unsigned points = combat_fall_damage_points(speed, &COMBAT_SIR_OOFIE);
    assert(points > 0);
    const float taken = (1 - upgrades_stat(&game.upgrades, game.character, STAT_ARMOR)) * points;
    assert(game.health == (unsigned)(150 - taken) && game.phase == COMBAT_PLAY);
}

// A fall is not an enemy hit, so it leaves contact open.
static void a_damaging_fall_opens_no_hit_window(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    drop_and_return_impact_speed(&game, 40);
    assert(game.health < 150 && !game.hit_cooldown && !game.contact_block);
}

static void a_short_terrace_drop_costs_nothing(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    const float speed = drop_and_return_impact_speed(&game, 4);
    assert(combat_fall_damage_points(speed, &COMBAT_SIR_OOFIE) == 0 && game.health == 150);
}

static void a_shield_takes_the_whole_fall(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    game.shield = 1;
    drop_and_return_impact_speed(&game, 40);
    assert(game.shield == 0 && game.health == 150);
}

static void a_fall_never_takes_the_last_health(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    game.health = 1;
    drop_and_return_impact_speed(&game, 400);
    assert(game.health == 1 && game.phase == COMBAT_PLAY);
}

static void an_active_hit_cooldown_refuses_fall_damage(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    game.hit_cooldown = COMBAT_HZ * 10;
    drop_and_return_impact_speed(&game, 40);
    assert(game.health == 150 && game.shield == 0);
}

static void an_invulnerable_player_takes_no_fall_damage(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    game.harness.invulnerable = true;
    drop_and_return_impact_speed(&game, 40);
    assert(game.health == 150);
}

static void a_landing_on_a_ramp_is_exempt(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    const int cell = 7 * FOREST_SIDE + 7;
    game.forest.tiles[cell].ramp_x = 1;
    stand_on(&game, cell, 0);
    drop_and_return_impact_speed(&game, 40);
    assert(game.health == 150);
}

static void a_teleport_in_mid_air_lands_without_damage(void)
{
    Combat game = flat_run(&COMBAT_SIR_OOFIE);
    stand_on(&game, 7 * FOREST_SIDE + 7, 0);
    game.player_height = 100;
    game.player_velocity = -0.4f;
    assert(combat_harness_teleport(&game, (CombatVec){forest_center_x(8 * FOREST_SIDE + 8), forest_center_z(8 * FOREST_SIDE + 8)}));
    assert(game.player_height == ground(&game) && game.player_velocity == 0 && game.health == 150);
    combat_tick(&game, (CombatInput){0});
    assert(game.health == 150);
}

static void cl4nk_takes_half_the_damage_of_the_same_fall(void)
{
    Combat oofie = flat_run(&COMBAT_SIR_OOFIE), clank = flat_run(&COMBAT_CL4NK);
    stand_on(&oofie, 7 * FOREST_SIDE + 7, 0);
    stand_on(&clank, 7 * FOREST_SIDE + 7, 0);
    oofie.health = clank.health = 60;
    drop_and_return_impact_speed(&oofie, 120);
    drop_and_return_impact_speed(&clank, 120);
    assert(60 - clank.health < 60 - oofie.health && 60 - clank.health > 0);
}

int main(void)
{
    walking_off_a_raised_cell_lowers_the_player();
    a_higher_neighbor_still_blocks_the_walk();
    a_jump_does_not_clear_a_terrace_wall();
    a_jump_over_a_ledge_still_lands_on_the_lower_cell();
    the_walk_rule_only_differs_from_the_enemy_rule_on_drops();
    every_layout_stays_traversable_from_spawn_to_shrine();
    the_map_edge_still_blocks_walking_jumping_and_falling();
    fall_damage_follows_the_stock_formula();
    a_long_fall_costs_the_stock_damage_less_armor();
    a_damaging_fall_opens_no_hit_window();
    a_short_terrace_drop_costs_nothing();
    a_shield_takes_the_whole_fall();
    a_fall_never_takes_the_last_health();
    an_active_hit_cooldown_refuses_fall_damage();
    an_invulnerable_player_takes_no_fall_damage();
    a_landing_on_a_ramp_is_exempt();
    a_teleport_in_mid_air_lands_without_damage();
    cl4nk_takes_half_the_damage_of_the_same_fall();
}
