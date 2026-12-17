#include "combat.h"

#include <assert.h>
#include <math.h>
#include <string.h>

enum { MAX_AIR_TICKS = 600 };

static Combat quiet_run(void)
{
    Combat game = {0};
    combat_start_forest(&game, 495261);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    game.health = 1000;
    return game;
}

static float ground(const Combat *game)
{
    return forest_surface(&game->forest, game->player.x, game->player.z);
}

static void grounded_height_follows_the_surface(void)
{
    Combat game = quiet_run();
    assert(game.player_height == ground(&game) && game.player_velocity == 0);
    for (unsigned i = 0; i < 60; ++i) {
        combat_tick(&game, (CombatInput){.move = {1, 0}});
        assert(game.player_height == ground(&game) && game.player_velocity == 0);
    }
}

static void jump_leaves_the_ground_and_lands_on_the_surface(void)
{
    Combat game = quiet_run();
    const float start = game.player_height;
    combat_tick(&game, (CombatInput){.jump = true});
    assert(game.player_height > start && game.player_velocity > 0);
    float apex = game.player_height;
    unsigned ticks = 1;
    while (game.player_height > ground(&game) && ticks < MAX_AIR_TICKS) {
        combat_tick(&game, (CombatInput){0});
        apex = fmaxf(apex, game.player_height);
        ++ticks;
    }
    assert(ticks < MAX_AIR_TICKS && apex > start);
    assert(game.player_height == ground(&game) && game.player_velocity == 0);
}

static void a_second_jump_in_the_air_is_refused(void)
{
    Combat game = quiet_run();
    combat_tick(&game, (CombatInput){.jump = true});
    combat_tick(&game, (CombatInput){0});
    const float speed = game.player_velocity;
    combat_tick(&game, (CombatInput){.jump = true});
    assert(game.player_velocity < speed);
}

static void jumping_is_refused_off_the_play_phase(void)
{
    static const CombatPhase phases[] = {COMBAT_UPGRADE, COMBAT_DEFEAT, COMBAT_EXITED};
    for (unsigned i = 0; i < sizeof phases / sizeof phases[0]; ++i) {
        Combat game = quiet_run();
        const float start = game.player_height;
        game.phase = phases[i];
        combat_tick(&game, (CombatInput){.jump = true});
        assert(game.player_height == start && game.player_velocity == 0);
    }
}

static void a_jump_down_a_ramp_lands_on_the_lower_ground(void)
{
    Combat game = quiet_run();
    const int cell = forest_cell(game.player.x, game.player.z);
    game.forest.tiles[cell].ramp_x = 1;
    game.player_height = ground(&game);
    const float start = game.player_height;
    combat_tick(&game, (CombatInput){.move = {-1, 0}, .jump = true});
    for (unsigned i = 0; i < MAX_AIR_TICKS && game.player_height > ground(&game); ++i)
        combat_tick(&game, (CombatInput){.move = {-1, 0}});
    assert(game.player_height == ground(&game) && game.player_height < start);
}

static void launch_speed_follows_each_characters_jump_height(void)
{
    static const struct { const CombatCharacter *character; float pc_speed; } expected[] = {
        {&COMBAT_SIR_OOFIE, 14}, {&COMBAT_FOX, 16}, {&COMBAT_CL4NK, 18}, {&COMBAT_TONY_MCZOOM, 20},
    };
    for (unsigned i = 0; i < sizeof expected / sizeof expected[0]; ++i) {
        const float speed = expected[i].pc_speed / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT);
        assert(fabsf(combat_jump_speed(expected[i].character) - speed) < 1e-6f);
        Combat game = {0};
        combat_start_forest_as(&game, 495261, expected[i].character);
        memset(game.enemies, 0, sizeof game.enemies);
        game.live = 0;
        game.health = 1000;
        combat_tick(&game, (CombatInput){.jump = true});
        assert(fabsf(game.player_velocity - (speed - 0.002933f)) < 1e-6f);
    }
}

int main(void)
{
    launch_speed_follows_each_characters_jump_height();
    grounded_height_follows_the_surface();
    jump_leaves_the_ground_and_lands_on_the_surface();
    a_second_jump_in_the_air_is_refused();
    jumping_is_refused_off_the_play_phase();
    a_jump_down_a_ramp_lands_on_the_lower_ground();
}
