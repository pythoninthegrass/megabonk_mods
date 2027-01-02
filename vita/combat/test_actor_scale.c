#include "actor_scale.h"
#include "camera.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// PC measurements (pinned build, Forest, 2560x1440 frames) are read by eye and good to about 15 percent.
enum { PC_FRAME_HEIGHT = 1440 };
#define PC_PLAYER_PIXELS_AT_START_FOLLOW 250.0f
#define PC_TOLERANCE 0.20f
// Fox with the default skin, hat tip to boots, at run start: 293 px (0.203 of the frame); the staff is not counted.
#define PC_FOX_PIXELS_AT_START_FOLLOW 293.0f
#define PC_GOBLIN_TO_PLAYER 1.0f
// Ghost bounding box at matched depth: 0.58 tall and 1.15 long at spawn, 0.79 tall and 1.27 long in flight; the table takes the middle height.
#define PC_GHOST_VERTICAL_TO_PLAYER 0.68f
// Lil Bark frame at run clock 4:54: follow distance 15.34, boss origin 17.5 PC units ahead of the player.
#define PC_LIL_BARK_RUN_SECONDS 294.0f
#define PC_LIL_BARK_DISTANCE 17.5f
#define PC_GOLEM_TO_PLAYER 3.3f
#define PC_LIL_BARK_TO_PLAYER 5.8f
// Matched-depth frames (1152x720, Forest start and Desert dune), player and skateboard 125 to 143 px; see docs/vita-offline.md.
#define PC_MUMMY_TO_PLAYER 1.05f
#define PC_SCORPION_TO_PLAYER 1.0f
// The Scorpion's width comes from its mesh (201 by 256 in the front view), not from a frame.
#define PC_SCORPION_WIDTH_TO_PLAYER 0.79f
#define PC_GHOST_LENGTH_TO_PLAYER 1.25f
#define PC_GREATER_GHOST_VERTICAL 0.78f
#define PC_PURPLE_GHOST_VERTICAL 0.88f
#define PC_RED_GHOST_VERTICAL 1.02f
// Depth-corrected PC heights of the stage and miniboss kinds, in player heights; the Lil Bark control frames read 4.2 to 4.9.
#define PC_LIL_BARK_RESTING 4.5f
#define PC_PHARAOH 5.7f
#define PC_GHOST_KING 4.7f
#define PC_CALCIUM_DAD 4.5f
#define PC_GHOSTHAM 3.0f
// The preview draws Lil Bark at 3.75 against 4.5 measured so the top clears the HUD at pitch 20; minibosses take the same factor.
#define BOSS_FRAMING_FACTOR 0.83f
#define BOSS_MIN_FRACTION_OF_PC 0.65f
#define GRAYBOX_MAX_HEIGHT 3.2f
#define GRAYBOX_MAX_HALF_WIDTH 1.1f
// The boss top must clear the HUD bar (bottom at 60) by a margin; the preview pitch is fixed at 20 degrees.
#define HUD_BOTTOM 80.0f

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

static void test_fox_matches_pc_and_is_taller_than_tony(void)
{
    const ActorSpriteSize fox = actor_sprite_size_character("Fox");
    const float pc = PC_FOX_PIXELS_AT_START_FOLLOW / PC_FRAME_HEIGHT;
    expect_near(projected_fraction(fox), pc, pc * PC_TOLERANCE, "fox height fraction");
    expect_near(fox.height / actor_sprite_size_player().height, 4.4f / 3.8f, 0.1f, "fox to tony height");
    const ActorSpriteSize other = actor_sprite_size_character("CL4NK");
    expect_near(other.height, actor_sprite_size_player().height, 1e-6f, "other characters keep the default height");
    expect_near(actor_sprite_size_character(NULL).height, actor_sprite_size_player().height, 1e-6f, "no character");
}

static void test_enemies_match_pc_ratios(void)
{
    const float player = projected_fraction(actor_sprite_size_player());
    expect_near(projected_fraction(actor_sprite_size_enemy(COMBAT_ENEMY_NORMAL)) / player, PC_GOBLIN_TO_PLAYER,
        PC_GOBLIN_TO_PLAYER * PC_TOLERANCE, "goblin-sized enemy to player");
    expect_near(projected_fraction(actor_sprite_size_enemy(COMBAT_ENEMY_GHOST)) / player, PC_GHOST_VERTICAL_TO_PLAYER,
        PC_GHOST_VERTICAL_TO_PLAYER * PC_TOLERANCE, "ghost vertical extent to player");
}

static void test_ghost_length_matches_pc(void)
{
    const ActorSpriteSize ghost = actor_sprite_size_enemy(COMBAT_ENEMY_GHOST);
    const float ratio = 2 * ghost.half_width / actor_sprite_size_player().height;
    expect_near(ratio, PC_GHOST_LENGTH_TO_PLAYER, PC_GHOST_LENGTH_TO_PLAYER * PC_TOLERANCE, "ghost length to player");
}

static void test_boss_is_between_golem_and_lil_bark_and_uncropped(void)
{
    const ActorSpriteSize boss = actor_sprite_size_enemy(COMBAT_ENEMY_BOSS);
    const float ratio = boss.height / actor_sprite_size_player().height;
    if (ratio < PC_GOLEM_TO_PLAYER || ratio > PC_LIL_BARK_TO_PLAYER) {
        fprintf(stderr, "FAIL: boss to player %f outside %f to %f\n", ratio, PC_GOLEM_TO_PLAYER, PC_LIL_BARK_TO_PLAYER);
        exit(1);
    }
    CameraPose pose;
    camera_pose((CameraVec){0, 0, 0}, 0, CAMERA_PITCH_DEFAULT, PC_LIL_BARK_RUN_SECONDS, CAMERA_PC_UNITS_PER_WORLD, &pose);
    const float ahead = PC_LIL_BARK_DISTANCE / CAMERA_PC_UNITS_PER_WORLD;
    float x = 0, feet_y = 0, head_y = 0, depth = 0;
    if (!camera_project(&pose, (CameraVec){0, 0, -ahead}, &x, &feet_y, &depth) ||
        !camera_project(&pose, (CameraVec){0, boss.height, -ahead}, &x, &head_y, &depth) || head_y < HUD_BOTTOM ||
        feet_y > CAMERA_HEIGHT) {
        fprintf(stderr, "FAIL: boss is cropped at the PC separation (head %f, feet %f)\n", head_y, feet_y);
        exit(1);
    }
}

static float height_to_player(CombatEnemyKind kind)
{
    return actor_sprite_size_enemy(kind).height / actor_sprite_size_player().height;
}

static void test_mummy_and_scorpion_match_pc(void)
{
    expect_near(height_to_player(COMBAT_ENEMY_MUMMY), PC_MUMMY_TO_PLAYER, PC_MUMMY_TO_PLAYER * PC_TOLERANCE, "mummy to player");
    expect_near(height_to_player(COMBAT_ENEMY_SCORPION), PC_SCORPION_TO_PLAYER, PC_SCORPION_TO_PLAYER * PC_TOLERANCE,
        "scorpion height to player");
    const float width = 2 * actor_sprite_size_enemy(COMBAT_ENEMY_SCORPION).half_width / actor_sprite_size_player().height;
    expect_near(width, PC_SCORPION_WIDTH_TO_PLAYER, PC_SCORPION_WIDTH_TO_PLAYER * PC_TOLERANCE, "scorpion width to player");
}

static void test_graveyard_enemies_match_fixed_camera_heights(void)
{
    expect_near(height_to_player(COMBAT_ENEMY_ZOMBIE), 1.25f, 0.01f, "graveyard zombie to player");
    expect_near(height_to_player(COMBAT_ENEMY_HEAD), 0.95f, 0.01f, "graveyard head to player");
    expect_near(height_to_player(COMBAT_ENEMY_SKELETON), 1.18f, 0.01f, "graveyard skeleton to player");
    expect_near(height_to_player(COMBAT_ENEMY_GHOUL), 0.98f, 0.01f, "graveyard ghoul to player");
    expect_near(height_to_player(COMBAT_ENEMY_SKELETON_ARMORED), 1.30f, 0.01f, "graveyard armored skeleton to player");
}

// 1512x982 Forest frames, one enemy 8 or 12 units to each side; see docs/vita-offline.md.
static void test_forest_pool_matches_pc_heights(void)
{
    static const struct { CombatEnemyKind kind; float pc; } rows[] = {
        {COMBAT_ENEMY_SLIME, 0.67f}, {COMBAT_ENEMY_BEE, 0.75f}, {COMBAT_ENEMY_BOOMER_SPIDER, 0.86f},
        {COMBAT_ENEMY_GOLEM, 1.5f}, {COMBAT_ENEMY_GOBLIN_TANK, 1.84f},
        {COMBAT_ENEMY_MINIBOSS_GOLEM, 3.3f * BOSS_FRAMING_FACTOR}, {COMBAT_ENEMY_MINIBOSS_PIG, 2.5f * BOSS_FRAMING_FACTOR},
    };
    for (unsigned i = 0; i < sizeof rows / sizeof rows[0]; ++i)
        expect_near(height_to_player(rows[i].kind), rows[i].pc, 0.02f, "forest pool enemy to player");
}

static void test_ghost_family_scales_with_renderer_scale(void)
{
    expect_near(height_to_player(COMBAT_ENEMY_GREATER_GHOST), PC_GREATER_GHOST_VERTICAL, PC_GREATER_GHOST_VERTICAL * PC_TOLERANCE,
        "greater ghost height");
    expect_near(height_to_player(COMBAT_ENEMY_GHOST_PURPLE), PC_PURPLE_GHOST_VERTICAL, PC_PURPLE_GHOST_VERTICAL * PC_TOLERANCE,
        "purple ghost height");
    expect_near(height_to_player(COMBAT_ENEMY_GHOST_RED), PC_RED_GHOST_VERTICAL, PC_RED_GHOST_VERTICAL * PC_TOLERANCE,
        "red ghost height");
}

static void test_minibosses_match_pc_with_the_boss_framing_factor(void)
{
    expect_near(height_to_player(COMBAT_ENEMY_SKELETON_KING), PC_CALCIUM_DAD * BOSS_FRAMING_FACTOR,
        PC_CALCIUM_DAD * BOSS_FRAMING_FACTOR * PC_TOLERANCE, "calcium's dad to player");
    expect_near(height_to_player(COMBAT_ENEMY_GHOSTHAM), PC_GHOSTHAM * BOSS_FRAMING_FACTOR,
        PC_GHOSTHAM * BOSS_FRAMING_FACTOR * PC_TOLERANCE, "ghostham to player");
}

static void test_stage_boss_keeps_at_least_the_minimum_fraction_of_every_pc_boss(void)
{
    const float boss = height_to_player(COMBAT_ENEMY_BOSS);
    const float pc[] = {PC_LIL_BARK_RESTING, PC_PHARAOH, PC_GHOST_KING};
    for (unsigned i = 0; i < sizeof pc / sizeof pc[0]; ++i)
        if (boss < pc[i] * BOSS_MIN_FRACTION_OF_PC) {
            fprintf(stderr, "FAIL: boss %f is under %f of PC boss %f\n", boss, BOSS_MIN_FRACTION_OF_PC, pc[i]);
            exit(1);
        }
}

static void test_graybox_boxes_stay_below_the_near_plane_limit(void)
{
    for (unsigned kind = COMBAT_ENEMY_NORMAL; kind < COMBAT_ENEMY_KIND_COUNT; ++kind) {
        const ActorSpriteSize box = actor_graybox_size_enemy((CombatEnemyKind)kind);
        if (box.height > GRAYBOX_MAX_HEIGHT || box.half_width > GRAYBOX_MAX_HALF_WIDTH || box.height <= 0 || box.half_width <= 0) {
            fprintf(stderr, "FAIL: graybox box for kind %u is %f by %f\n", kind, box.half_width, box.height);
            exit(1);
        }
    }
}

static void test_every_enemy_kind_has_a_size(void)
{
    for (unsigned kind = COMBAT_ENEMY_NORMAL; kind < COMBAT_ENEMY_KIND_COUNT; ++kind) {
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
    test_fox_matches_pc_and_is_taller_than_tony();
    test_enemies_match_pc_ratios();
    test_ghost_length_matches_pc();
    test_boss_is_between_golem_and_lil_bark_and_uncropped();
    test_mummy_and_scorpion_match_pc();
    test_graveyard_enemies_match_fixed_camera_heights();
    test_forest_pool_matches_pc_heights();
    test_ghost_family_scales_with_renderer_scale();
    test_minibosses_match_pc_with_the_boss_framing_factor();
    test_stage_boss_keeps_at_least_the_minimum_fraction_of_every_pc_boss();
    test_graybox_boxes_stay_below_the_near_plane_limit();
    test_every_enemy_kind_has_a_size();
    printf("test_actor_scale: ok\n");
    return 0;
}
