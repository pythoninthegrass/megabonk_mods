#include "camera.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void expect(bool condition, const char *what)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        exit(1);
    }
}

static void expect_near(float actual, float expected, float tolerance, const char *what)
{
    if (fabsf(actual - expected) > tolerance) {
        fprintf(stderr, "FAIL: %s: got %f, expected %f +/- %f\n", what, actual, expected, tolerance);
        exit(1);
    }
}

// The PC world is left handed; the preview mirrors z so that yaw keeps its meaning.
static CameraVec from_pc(float x, float y, float z)
{
    return (CameraVec){x, y, -z};
}

static void expect_eye(CameraVec player_pc, float yaw, float pitch, float run_seconds, CameraVec eye_pc,
    float tolerance, const char *what)
{
    CameraPose pose;
    camera_pose(from_pc(player_pc.x, player_pc.y, player_pc.z), yaw, pitch, run_seconds, 1.0f, &pose);
    const CameraVec eye = from_pc(eye_pc.x, eye_pc.y, eye_pc.z);
    expect_near(pose.eye.x, eye.x, tolerance, what);
    expect_near(pose.eye.y, eye.y, tolerance, what);
    expect_near(pose.eye.z, eye.z, tolerance, what);
}

static void test_follow_distance_matches_pc_reads(void)
{
    expect_near(camera_follow_distance(0), 12.0f, 0.01f, "follow distance at run start");
    expect_near(camera_follow_distance(12), 12.136f, 0.01f, "follow distance at 0:12");
    expect_near(camera_follow_distance(42), 12.477f, 0.01f, "follow distance at 0:42");
    expect_near(camera_follow_distance(252), 14.864f, 0.01f, "follow distance at 4:12");
    expect_near(camera_follow_distance(1320), 27.0f, 0.01f, "follow distance at 22 minutes");
    expect_near(camera_follow_distance(1e6f), 34.5f, 0.01f, "follow distance clamps at 1.5 times the zoom-out");
    expect_near(camera_follow_distance(-5), 12.0f, 0.01f, "follow distance ignores negative run time");
}

static void test_eye_matches_pc_poses(void)
{
    expect_eye((CameraVec){0, -38.08f, 0}, 0, 0, 13, (CameraVec){0, -35.65f, -12.16f}, 0.05f, "graveyard rest pose");
    expect_eye((CameraVec){0, 21.0f, 1.29f}, 244.75f, 0, 12, (CameraVec){10.99f, 23.43f, 6.47f}, 0.05f,
        "desert rest pose");
    expect_eye((CameraVec){120, 1.93f, 0}, 0, 20, 258.7f, (CameraVec){120, 9.46f, -14.04f}, 0.06f,
        "forest pitch 20 pose");
    expect_eye((CameraVec){-13.81f, -14.91f, -1.43f}, 90, 0, 40, (CameraVec){-26.17f, -12.46f, -1.43f}, 0.2f,
        "forest yaw 90 pose");
}

static void test_head_is_screen_center(void)
{
    static const float yaws[] = {0, 37, 90, 180, 244.75f, 359};
    static const float pitches[] = {-40, 0, 20, 75};
    for (unsigned i = 0; i < sizeof yaws / sizeof yaws[0]; ++i) {
        for (unsigned j = 0; j < sizeof pitches / sizeof pitches[0]; ++j) {
            CameraPose pose;
            const CameraVec player = {3, 1.5f, -7};
            camera_pose(player, yaws[i], pitches[j], 300, CAMERA_PC_UNITS_PER_WORLD, &pose);
            float x, y, depth;
            const CameraVec head = {player.x, player.y + CAMERA_HEAD_HEIGHT / CAMERA_PC_UNITS_PER_WORLD, player.z};
            expect(camera_project(&pose, head, &x, &y, &depth), "head projects");
            expect_near(x, CAMERA_WIDTH / 2.0f, 0.5f, "head x at screen center");
            expect_near(y, CAMERA_HEIGHT / 2.0f, 0.5f, "head y at screen center");
            expect_near(depth * CAMERA_PC_UNITS_PER_WORLD, camera_follow_distance(300), 0.01f, "head depth is follow distance");
        }
    }
}

static void test_field_of_view_at_vita_aspect(void)
{
    CameraPose pose;
    camera_pose((CameraVec){0, 0, 0}, 0, 0, 0, 1.0f, &pose);
    const float half_vertical = tanf(42.5f * 3.14159265f / 180.0f);
    const float half_horizontal = half_vertical * CAMERA_WIDTH / CAMERA_HEIGHT;
    const float depth = 20.0f;
    const CameraVec ahead = {pose.eye.x + pose.forward.x * depth, pose.eye.y + pose.forward.y * depth,
        pose.eye.z + pose.forward.z * depth};
    float x, y, d;
    const CameraVec right_edge = {ahead.x + pose.right.x * depth * half_horizontal, ahead.y,
        ahead.z + pose.right.z * depth * half_horizontal};
    expect(camera_project(&pose, right_edge, &x, &y, &d), "right edge projects");
    expect_near(x, CAMERA_WIDTH, 0.5f, "horizontal field of view puts the edge ray at the screen edge");
    const CameraVec top_edge = {ahead.x, ahead.y + depth * half_vertical, ahead.z};
    expect(camera_project(&pose, top_edge, &x, &y, &d), "top edge projects");
    expect_near(y, 0, 0.5f, "vertical field of view is 85 degrees");
    expect_near(2 * atanf(half_horizontal) * 180.0f / 3.14159265f, 116.6f, 0.2f, "horizontal field of view at 960x544");
}

static void test_projection_rejects_points_behind_the_near_plane(void)
{
    CameraPose pose;
    camera_pose((CameraVec){0, 0, 0}, 0, CAMERA_PITCH_DEFAULT, 0, CAMERA_PC_UNITS_PER_WORLD, &pose);
    float x, y, depth;
    const CameraVec behind = {pose.eye.x - pose.forward.x, pose.eye.y - pose.forward.y, pose.eye.z - pose.forward.z};
    expect(!camera_project(&pose, behind, &x, &y, &depth), "point behind the camera is rejected");
    expect(!camera_project(&pose, pose.eye, &x, &y, &depth), "eye point is rejected");
}

static void test_forward_ground_is_up_the_screen(void)
{
    static const float yaws[] = {0, 90, 180, 270, 33};
    for (unsigned i = 0; i < sizeof yaws / sizeof yaws[0]; ++i) {
        CameraPose pose;
        camera_pose((CameraVec){0, 0, 0}, yaws[i], CAMERA_PITCH_DEFAULT, 0, CAMERA_PC_UNITS_PER_WORLD, &pose);
        float sx0, sy0, sx1, sy1, depth;
        expect(camera_project(&pose, (CameraVec){0, 0, 0}, &sx0, &sy0, &depth), "player feet project");
        const float yaw = yaws[i] * 3.14159265f / 180.0f;
        const CameraVec ahead = {sinf(yaw) * 4, 0, -cosf(yaw) * 4};
        expect(camera_project(&pose, ahead, &sx1, &sy1, &depth), "ground ahead projects");
        expect_near(sx1, sx0, 0.5f, "ground straight ahead stays on the screen center line");
        expect(sy1 < sy0 - 20.0f, "ground ahead is higher on the screen than the feet");
        expect(sy0 > CAMERA_HEIGHT / 2.0f, "feet are below the screen center");
    }
}

static void test_input_rotation_follows_camera_yaw(void)
{
    float x, z;
    camera_rotate_input(0, 0.3f, -0.8f, &x, &z);
    expect_near(x, 0.3f, 1e-5f, "yaw 0 keeps x");
    expect_near(z, -0.8f, 1e-5f, "yaw 0 keeps z");
    camera_rotate_input(90, 0, -1, &x, &z);
    expect_near(x, 1, 1e-5f, "stick up at yaw 90 moves along +x");
    expect_near(z, 0, 1e-5f, "stick up at yaw 90 has no z");
    camera_rotate_input(180, 1, 0, &x, &z);
    expect_near(x, -1, 1e-5f, "stick right at yaw 180 moves along -x");
    camera_rotate_input(37, 0.6f, -0.2f, &x, &z);
    expect_near(sqrtf(x * x + z * z), sqrtf(0.6f * 0.6f + 0.2f * 0.2f), 1e-5f, "rotation keeps stick length");
}

static void test_stick_up_moves_up_the_screen_at_any_yaw(void)
{
    static const float yaws[] = {0, 45, 90, 135, 200, 310};
    for (unsigned i = 0; i < sizeof yaws / sizeof yaws[0]; ++i) {
        CameraPose pose;
        camera_pose((CameraVec){0, 0, 0}, yaws[i], CAMERA_PITCH_DEFAULT, 0, CAMERA_PC_UNITS_PER_WORLD, &pose);
        float wx, wz, sx0, sy0, sx1, sy1, depth;
        camera_rotate_input(yaws[i], 0, -1, &wx, &wz);
        expect(camera_project(&pose, (CameraVec){0, 0, 0}, &sx0, &sy0, &depth), "start projects");
        expect(camera_project(&pose, (CameraVec){wx * 3, 0, wz * 3}, &sx1, &sy1, &depth), "stick-up step projects");
        expect_near(sx1, sx0, 0.5f, "stick up does not drift sideways");
        expect(sy1 < sy0, "stick up moves up the screen");
        camera_rotate_input(yaws[i], 1, 0, &wx, &wz);
        expect(camera_project(&pose, (CameraVec){wx * 3, 0, wz * 3}, &sx1, &sy1, &depth), "stick-right step projects");
        expect(sx1 > sx0, "stick right moves right on the screen");
    }
}

static void test_turn_rate_wraps_and_is_frame_independent(void)
{
    expect_near(camera_turn(0, 1, 0.5f), 0.5f * CAMERA_TURN_DEGREES_PER_SECOND, 1e-4f, "turn right");
    expect_near(camera_turn(350, 1, 0.5f), fmodf(350 + 0.5f * CAMERA_TURN_DEGREES_PER_SECOND, 360), 1e-3f, "wrap past 360");
    expect_near(camera_turn(10, -1, 0.25f), 360 + 10 - 0.25f * CAMERA_TURN_DEGREES_PER_SECOND, 1e-3f, "wrap below 0");
    expect_near(camera_turn(123, 0, 1), 123, 1e-6f, "no direction keeps the yaw");
    expect_near(camera_turn(camera_turn(20, 1, 0.1f), 1, 0.1f), camera_turn(20, 1, 0.2f), 1e-3f, "frame independent");
    float x, z;
    camera_rotate_input(0, -0.0f, -0.0f, &x, &z);
    expect(x == 0 && z == 0, "yaw 0 keeps a centered stick centered");
}

static void test_tilt_is_clamped_to_the_pc_range(void)
{
    expect_near(camera_pitch(0), CAMERA_PITCH_DEFAULT, 1e-6f, "zero offset is the start pitch");
    expect_near(camera_tilt(0, 0, 1), 0, 1e-6f, "centered stick keeps the pitch");
    expect_near(camera_tilt(0, 1, 0.1f), 0.1f * CAMERA_TILT_DEGREES_PER_SECOND, 1e-4f, "stick down tilts the view down");
    expect_near(camera_tilt(0, -1, 0.1f), -0.1f * CAMERA_TILT_DEGREES_PER_SECOND, 1e-4f, "stick up tilts the view up");
    expect_near(camera_tilt(0, 0.5f, 0.1f), 0.05f * CAMERA_TILT_DEGREES_PER_SECOND, 1e-4f, "tilt scales with the axis");
    float offset = 0;
    for (unsigned i = 0; i < 100; ++i)
        offset = camera_tilt(offset, 1, 0.1f);
    expect_near(camera_pitch(offset), CAMERA_PITCH_MAX, 1e-4f, "pitch stops at the maximum");
    for (unsigned i = 0; i < 200; ++i)
        offset = camera_tilt(offset, -1, 0.1f);
    expect_near(camera_pitch(offset), CAMERA_PITCH_MIN, 1e-4f, "pitch stops at the minimum");
    expect_near(camera_tilt(offset, 1, 0.1f) + CAMERA_PITCH_DEFAULT, CAMERA_PITCH_MIN + 0.1f * CAMERA_TILT_DEGREES_PER_SECOND,
                1e-3f, "tilting back from a limit starts at once");
    expect_near(camera_pitch(500), CAMERA_PITCH_MAX, 1e-6f, "a stale offset is clamped when read");
}

static void test_head_stays_centered_while_tilting(void)
{
    float offset = 0;
    for (unsigned i = 0; i < 40; ++i) {
        offset = camera_tilt(offset, i < 20 ? 1 : -1, 0.1f);
        CameraPose pose;
        const CameraVec player = {1, 0.5f, 2};
        camera_pose(player, 70, camera_pitch(offset), 100, CAMERA_PC_UNITS_PER_WORLD, &pose);
        float x, y, depth;
        const CameraVec head = {player.x, player.y + CAMERA_HEAD_HEIGHT / CAMERA_PC_UNITS_PER_WORLD, player.z};
        expect(camera_project(&pose, head, &x, &y, &depth), "head projects while tilting");
        expect_near(x, CAMERA_WIDTH / 2.0f, 0.5f, "head x centered while tilting");
        expect_near(y, CAMERA_HEIGHT / 2.0f, 0.5f, "head y centered while tilting");
    }
}

int main(void)
{
    test_follow_distance_matches_pc_reads();
    test_eye_matches_pc_poses();
    test_head_is_screen_center();
    test_field_of_view_at_vita_aspect();
    test_projection_rejects_points_behind_the_near_plane();
    test_forward_ground_is_up_the_screen();
    test_input_rotation_follows_camera_yaw();
    test_stick_up_moves_up_the_screen_at_any_yaw();
    test_turn_rate_wraps_and_is_frame_independent();
    test_tilt_is_clamped_to_the_pc_range();
    test_head_stays_centered_while_tilting();
    printf("test_camera: ok\n");
    return 0;
}
