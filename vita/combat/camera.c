#include "camera.h"

#include <math.h>

static const float RADIANS = 3.14159265f / 180.0f;

static float clampf(float value, float low, float high)
{
    return value < low ? low : value > high ? high : value;
}

float camera_follow_distance(float run_seconds)
{
    return CAMERA_FOLLOW_BASE +
           CAMERA_FOLLOW_EXTRA * clampf(run_seconds / CAMERA_FOLLOW_SECONDS, 0, CAMERA_FOLLOW_RATIO_MAX);
}

void camera_pose(CameraVec player, float yaw_degrees, float pitch_degrees, float run_seconds, float pc_units_per_world,
    CameraPose *pose)
{
    const float yaw = yaw_degrees * RADIANS;
    const float pitch = clampf(pitch_degrees, CAMERA_PITCH_MIN, CAMERA_PITCH_MAX) * RADIANS;
    const float sy = sinf(yaw), cy = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch);
    pose->forward = (CameraVec){sy * cp, -sp, -cy * cp};
    pose->right = (CameraVec){cy, 0, sy};
    pose->up = (CameraVec){sy * sp, cp, -cy * sp};
    const float distance = camera_follow_distance(run_seconds) / pc_units_per_world;
    const float head = player.y + CAMERA_HEAD_HEIGHT / pc_units_per_world;
    pose->eye = (CameraVec){
        player.x - pose->forward.x * distance,
        head - pose->forward.y * distance,
        player.z - pose->forward.z * distance,
    };
    pose->focal = (CAMERA_HEIGHT / 2.0f) / tanf(CAMERA_FOV_DEGREES * 0.5f * RADIANS);
    pose->near = CAMERA_NEAR / pc_units_per_world;
}

bool camera_project(const CameraPose *pose, CameraVec point, float *x, float *y, float *depth)
{
    const CameraVec d = {point.x - pose->eye.x, point.y - pose->eye.y, point.z - pose->eye.z};
    const float z = d.x * pose->forward.x + d.y * pose->forward.y + d.z * pose->forward.z;
    if (z < pose->near)
        return false;
    const float side = d.x * pose->right.x + d.y * pose->right.y + d.z * pose->right.z;
    const float rise = d.x * pose->up.x + d.y * pose->up.y + d.z * pose->up.z;
    *x = CAMERA_WIDTH / 2.0f + side / z * pose->focal;
    *y = CAMERA_HEIGHT / 2.0f - rise / z * pose->focal;
    *depth = z;
    return true;
}

void camera_rotate_input(float yaw_degrees, float x, float z, float *world_x, float *world_z)
{
    const float yaw = yaw_degrees * RADIANS;
    const float c = cosf(yaw), s = sinf(yaw);
    *world_x = x * c - z * s;
    *world_z = x * s + z * c;
}

float camera_turn(float yaw_degrees, float direction, float seconds)
{
    const float yaw = fmodf(yaw_degrees + direction * CAMERA_TURN_DEGREES_PER_SECOND * seconds, 360.0f);
    return yaw < 0 ? yaw + 360.0f : yaw;
}

float camera_pitch(float offset_degrees)
{
    return clampf(CAMERA_PITCH_DEFAULT + offset_degrees, CAMERA_PITCH_MIN, CAMERA_PITCH_MAX);
}

float camera_tilt(float offset_degrees, float axis, float seconds)
{
    return camera_pitch(offset_degrees + axis * CAMERA_TILT_DEGREES_PER_SECOND * seconds) - CAMERA_PITCH_DEFAULT;
}
