#include "actor_scale.h"
#include "camera.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// PC measurements (pinned build, Forest, 2560x1440 frames) are read by eye and good to about 15 percent.
enum { PC_FRAME_HEIGHT = 1440 };
#define PC_PLAYER_PIXELS_AT_START_FOLLOW 250.0f
#define PC_TOLERANCE 0.20f
#define PC_GOBLIN_TO_PLAYER 1.0f
#define PC_GHOST_VERTICAL_TO_PLAYER 0.55f
// Lil Bark frame at run clock 4:54: follow distance 15.34, pitch 0, boss origin 17.5 PC units ahead, 530 px tall.
#define PC_LIL_BARK_RUN_SECONDS 294.0f
#define PC_LIL_BARK_DISTANCE 17.5f
#define PC_LIL_BARK_PIXELS 530.0f

static void expect_near(float actual, float expected, float tolerance, const char *what)
{
    if (fabsf(actual - expected) > tolerance) {
        fprintf(stderr, "FAIL: %s: got %f, expected %f +/- %f\n", what, actual, expected, tolerance);
        exit(1);
    }
}

// Projected sprite height as a fraction of the viewport for an actor standing ahead of the player (yaw 0 looks to -z).
static float projected_fraction_at(ActorSpriteSize size, float ahead_world, float pitch, float run_seconds)
{
    CameraPose pose;
    camera_pose((CameraVec){0, 0, 0}, 0, pitch, run_seconds, CAMERA_PC_UNITS_PER_WORLD, &pose);
    float x, feet_y, head_y, depth;
    if (!camera_project(&pose, (CameraVec){0, 0, -ahead_world}, &x, &feet_y, &depth) ||
        !camera_project(&pose, (CameraVec){0, size.height, -ahead_world}, &x, &head_y, &depth)) {
        fprintf(stderr, "FAIL: actor does not project\n");
        exit(1);
    }
    return (feet_y - head_y) / CAMERA_HEIGHT;
}

static float projected_fraction(ActorSpriteSize size)
{
    return projected_fraction_at(size, 0, CAMERA_PITCH_DEFAULT, 0);
}

static void test_player_matches_pc_fraction(void)
{
    const float pc = PC_PLAYER_PIXELS_AT_START_FOLLOW / PC_FRAME_HEIGHT;
    expect_near(projected_fraction(actor_sprite_size_player()), pc, pc * PC_TOLERANCE, "player height fraction");
}

static void test_enemies_match_pc_ratios(void)
{
    const float player = projected_fraction(actor_sprite_size_player());
    expect_near(projected_fraction(actor_sprite_size_enemy(COMBAT_ENEMY_NORMAL)) / player, PC_GOBLIN_TO_PLAYER,
        PC_GOBLIN_TO_PLAYER * PC_TOLERANCE, "goblin-sized enemy to player");
    expect_near(projected_fraction(actor_sprite_size_enemy(COMBAT_ENEMY_GHOST)) / player, PC_GHOST_VERTICAL_TO_PLAYER,
        PC_GHOST_VERTICAL_TO_PLAYER * PC_TOLERANCE, "ghost vertical extent to player");
}

static void test_boss_matches_pc_lil_bark_frame(void)
{
    const float pc = PC_LIL_BARK_PIXELS / PC_FRAME_HEIGHT;
    const float vita = projected_fraction_at(actor_sprite_size_enemy(COMBAT_ENEMY_BOSS),
        PC_LIL_BARK_DISTANCE / CAMERA_PC_UNITS_PER_WORLD, 0, PC_LIL_BARK_RUN_SECONDS);
    expect_near(vita, pc, pc * PC_TOLERANCE, "boss height fraction at the Lil Bark frame");
}

static void test_every_enemy_kind_has_a_size(void)
{
    for (unsigned kind = COMBAT_ENEMY_NORMAL; kind <= COMBAT_ENEMY_GHOST_RED; ++kind) {
        const ActorSpriteSize size = actor_sprite_size_enemy((CombatEnemyKind)kind);
        if (!(size.height > 0 && size.half_width > 0)) {
            fprintf(stderr, "FAIL: enemy kind %u has no sprite size\n", kind);
            exit(1);
        }
    }
}

int main(void)
{
    test_player_matches_pc_fraction();
    test_enemies_match_pc_ratios();
    test_boss_matches_pc_lil_bark_frame();
    test_every_enemy_kind_has_a_size();
    printf("test_actor_scale: ok\n");
    return 0;
}
