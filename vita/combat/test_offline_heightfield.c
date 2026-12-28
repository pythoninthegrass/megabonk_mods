#include "combat.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#define SCALE COMBAT_PC_UNITS_PER_WORLD_UNIT

static Combat game, forest;

static void start(unsigned tier)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, tier);
    game.harness.spawns_off = true;
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

typedef float (*Shape)(float x, float z);

// Replaces the generated terrain; heights are given and applied in world units.
static void shape_ground(Shape shape)
{
    for (int row = 0; row < DESERT_SIDE; ++row)
        for (int column = 0; column < DESERT_SIDE; ++column)
            game.desert.height[column + row * DESERT_SIDE] =
                shape(desert_column_x(&game.desert, column), desert_row_z(&game.desert, row)) * SCALE;
    desert_flood(&game.desert);
    game.player = (CombatVec){0, 0};
    game.player_height = desert_surface(&game.desert, 0, 0);
    game.player_velocity = 0;
    game.last_ground = game.player;
}

static float flat(float x, float z)
{
    (void)x;
    (void)z;
    return 0;
}

static float cliff_east(float x, float z)
{
    (void)z;
    return x > 5 ? 8 : 0;
}

static float plateau(float x, float z)
{
    (void)z;
    return x < 5 ? 25 : 0;
}

// A 25 unit drop onto ground tilted about 10 degrees.
static float plateau_over_ramp(float x, float z)
{
    (void)z;
    return x < 5 ? 25 : -0.18f * (x - 5);
}

static float gentle_downhill(float x, float z)
{
    (void)z;
    return -0.5f * x;
}

static float surface(void)
{
    return desert_surface(&game.desert, game.player.x, game.player.z);
}

static void walk(float x, float z, unsigned ticks)
{
    for (unsigned i = 0; i < ticks; ++i) {
        game.phase = COMBAT_PLAY;
        combat_tick(&game, (CombatInput){.move = {x, z}});
    }
}

static void desert_runs_stand_on_the_heightfield_and_forest_runs_do_not(void)
{
    start(0);
    combat_start_slice(&forest, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    assert(game.desert_active && !forest.desert_active);
    assert(game.desert.scale == 1.0f);
    assert(game.player.x == 0 && game.player.z == 0 && game.player_height == surface());
    assert(desert_inside(&game.desert, game.spawner.x, game.spawner.z));
    assert(desert_reachable(&game.desert, game.spawner.x, game.spawner.z));
    assert(hypotf(game.spawner.x, game.spawner.z) > 25);
}

static void walking_follows_a_slope_without_leaving_the_ground(void)
{
    start(0);
    shape_ground(gentle_downhill);
    for (unsigned i = 0; i < 100; ++i) {
        walk(1, 0, 1);
        assert(game.player_height == surface() && game.player_velocity == 0);
    }
    assert(game.player.x > 9);
}

static void a_face_steeper_than_45_degrees_stops_the_player(void)
{
    start(0);
    shape_ground(cliff_east);
    walk(1, 0, 100);
    assert(game.player.x > 3 && game.player.x < 6.5f && game.player_height < 1);
}

static void a_high_drop_onto_flat_ground_costs_health_and_a_slope_does_not(void)
{
    start(0);
    shape_ground(plateau);
    assert(game.player_height == 25);
    const unsigned health = game.health + game.shield;
    walk(1, 0, 200);
    assert(game.player_height == surface() && game.player.x > 10);
    assert(game.health + game.shield < health);

    start(0);
    shape_ground(plateau_over_ramp);
    walk(1, 0, 200);
    assert(game.player_height == surface() && game.player.x > 10);
    assert(game.health + game.shield == health);
}

static void a_jump_rises_and_lands_on_the_surface(void)
{
    start(0);
    shape_ground(flat);
    combat_tick(&game, (CombatInput){.jump = true});
    float apex = 0;
    unsigned ticks = 1;
    while (game.player_height > 0) {
        apex = fmaxf(apex, game.player_height);
        combat_tick(&game, (CombatInput){0});
        assert(++ticks < 200);
    }
    assert(apex > 1 && apex < 1.2f && game.player_height == 0 && game.player_velocity == 0);
}

static void walking_past_the_edge_falls_and_returns_after_two_seconds_without_damage(void)
{
    start(0);
    shape_ground(flat);
    const float edge = desert_half_extent(&game.desert);
    assert(fabsf(edge - 480 / SCALE) < 0.001f);
    game.player = game.last_ground = (CombatVec){edge - 0.05f, 3};
    const unsigned health = game.health, shield = game.shield;
    walk(1, 0, 1);
    assert(game.player.x > edge);
    walk(1, 0, 60);
    assert(game.player_height < -1);
    walk(1, 0, 58);
    assert(game.player.x > edge);
    walk(1, 0, 1);
    assert(game.player.x <= edge && game.player.x > edge - 1 && game.player.z == 3);
    assert(game.player_height == 0 && game.player_velocity == 0);
    assert(game.health == health && game.shield == shield);
}

static void enemies_head_straight_for_the_player_and_stay_inside_the_edge(void)
{
    start(0);
    shape_ground(cliff_east);
    game.harness.invulnerable = true;
    game.enemies[0] = (CombatEnemy){{12, 0}, 100, COMBAT_ENEMY_MUMMY};
    game.live = 1;
    walk(0, 0, 300);
    assert(game.enemies[0].position.x < 2);

    const float edge = desert_half_extent(&game.desert);
    game.player = (CombatVec){edge + 5, 0};
    game.enemies[0].position = (CombatVec){edge - 0.01f, 0};
    walk(0, 0, 10);
    assert(game.enemies[0].position.x <= edge);
}

static void enemies_spawn_around_the_player_inside_the_edge(void)
{
    start(0);
    shape_ground(flat);
    const float edge = desert_half_extent(&game.desert);
    game.player = game.last_ground = (CombatVec){edge - 1, edge - 1};
    game.harness.spawns_off = false;
    bool alive[COMBAT_CAPACITY] = {0};
    unsigned seen = 0;
    for (unsigned tick = 0; tick < 30 * COMBAT_HZ; ++tick) {
        game.health = game.max_health;
        walk(0, 0, 1);
        for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
            const CombatEnemy *enemy = &game.enemies[i];
            if (enemy->hp && !alive[i]) {
                ++seen;
                assert(desert_inside(&game.desert, enemy->position.x, enemy->position.z));
                // A new enemy starts well away, even where the edge cuts the spawn ring.
                assert(hypotf(enemy->position.x - game.player.x, enemy->position.z - game.player.z) > 7);
            }
            alive[i] = enemy->hp;
        }
    }
    assert(seen > 8);
}

static void the_grave_chain_stands_at_the_stock_coordinates_on_reachable_ground(void)
{
    static const float graves[] = {-113.5f, -108.5f, -104.0f, -99.5f};
    start(1);
    shape_ground(flat);
    for (unsigned i = 0; i < 4; ++i) {
        const CombatVec at = combat_encounter_position(&game, i);
        assert(fabsf(at.x - graves[i] / SCALE) < 0.001f && fabsf(at.z + 269.77f / SCALE) < 0.001f);
    }
    const CombatVec statue = combat_encounter_position(&game, 4);
    assert(fabsf(statue.x + 82.73f / SCALE) < 0.001f && fabsf(statue.z + 251.52f / SCALE) < 0.001f);

    for (uint32_t seed = 1; seed <= 40; ++seed) {
        combat_start_slice(&game, seed * 7919u, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
        for (unsigned i = 0; i < COMBAT_GRAVE_STEPS; ++i) {
            const CombatVec at = combat_encounter_position(&game, i);
            assert(desert_reachable(&game.desert, at.x, at.z));
        }
        assert(desert_reachable(&game.desert, game.spawner.x, game.spawner.z));
    }
}

static void each_stage_regenerates_at_its_stock_scale(void)
{
    static const float scales[] = {1.0f, 1.1f, 1.2f};
    combat_start_slice(&game, 495261, &COMBAT_CL4NK, PROGRESS_MAP_DESERT, 2);
    for (unsigned stage = 0; stage < 3; ++stage) {
        assert(game.stage == stage && game.desert_active && game.desert.scale == scales[stage]);
        assert(game.player_height == surface());
        if (stage == 2)
            break;
        game.player = game.spawner;
        assert(combat_interact(&game));
        game.portal_open = true;
        assert(combat_exit(&game));
    }
    game.player = game.spawner;
    assert(combat_interact(&game) && game.final_boss && game.desert_active);
}

static void a_sight_line_is_cut_short_where_terrain_blocks_it(void)
{
    start(0);
    shape_ground(flat);
    const float from[3] = {0, 1, 0}, behind[3] = {0, 3, 8}, under[3] = {0, -3, 8};
    assert(desert_clear_fraction(&game.desert, from, behind, 0.3f) == 1);
    const float grazing = desert_clear_fraction(&game.desert, from, under, 0.3f);
    assert(grazing > 0.05f && grazing < 0.2f);
    shape_ground(cliff_east);
    const float east[3] = {10, 1, 0};
    const float blocked = desert_clear_fraction(&game.desert, from, east, 0.3f);
    assert(blocked > 0.2f && blocked < 0.55f);
}

// This seed's center sits where every edge is too steep to climb, though the player can walk down and out.
static void a_boxed_in_center_still_finds_the_open_ground(void)
{
    combat_start_slice(&game, 902766, &COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 2);
    desert_generate(&game.desert, 902766, 2);
    unsigned reachable = 0;
    for (unsigned i = 0; i < DESERT_VERTICES; ++i)
        reachable += game.desert.reachable[i];
    assert(reachable > DESERT_VERTICES * 9 / 10);
}

static void the_harness_teleports_only_inside_the_edge(void)
{
    start(0);
    assert(combat_harness_teleport(&game, (CombatVec){50, -60}));
    assert(game.player.x == 50 && game.player_height == surface());
    assert(!combat_harness_teleport(&game, (CombatVec){desert_half_extent(&game.desert) + 1, 0}));
    assert(game.player.x == 50);
}

int main(void)
{
    desert_runs_stand_on_the_heightfield_and_forest_runs_do_not();
    walking_follows_a_slope_without_leaving_the_ground();
    a_face_steeper_than_45_degrees_stops_the_player();
    a_high_drop_onto_flat_ground_costs_health_and_a_slope_does_not();
    a_jump_rises_and_lands_on_the_surface();
    walking_past_the_edge_falls_and_returns_after_two_seconds_without_damage();
    enemies_head_straight_for_the_player_and_stay_inside_the_edge();
    enemies_spawn_around_the_player_inside_the_edge();
    the_grave_chain_stands_at_the_stock_coordinates_on_reachable_ground();
    each_stage_regenerates_at_its_stock_scale();
    a_sight_line_is_cut_short_where_terrain_blocks_it();
    a_boxed_in_center_still_finds_the_open_ground();
    the_harness_teleports_only_inside_the_edge();
    return 0;
}
