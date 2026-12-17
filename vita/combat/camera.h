#ifndef COMBAT_CAMERA_H
#define COMBAT_CAMERA_H

#include <stdbool.h>

enum { CAMERA_WIDTH = 960, CAMERA_HEIGHT = 544 };

// Pinned PC values, in PC world units.
#define CAMERA_FOV_DEGREES 85.0f
#define CAMERA_HEAD_HEIGHT 2.43f
#define CAMERA_FOLLOW_BASE 12.0f
#define CAMERA_FOLLOW_EXTRA 15.0f
#define CAMERA_FOLLOW_SECONDS 1320.0f
#define CAMERA_FOLLOW_RATIO_MAX 1.5f
#define CAMERA_NEAR 0.2f
#define CAMERA_PITCH_MIN (-40.0f)
#define CAMERA_PITCH_MAX 75.0f
#define CAMERA_PITCH_DEFAULT 20.0f
#define CAMERA_PC_UNITS_PER_WORLD 2.9f
#define CAMERA_TURN_DEGREES_PER_SECOND 120.0f
#define CAMERA_TILT_DEGREES_PER_SECOND 90.0f

typedef struct { float x, y, z; } CameraVec;
typedef struct {
    CameraVec eye, forward, right, up;
    float focal, near;
} CameraPose;

float camera_follow_distance(float run_seconds);
void camera_pose(CameraVec player, float yaw_degrees, float pitch_degrees, float run_seconds, float pc_units_per_world,
    CameraPose *pose);
bool camera_project(const CameraPose *pose, CameraVec point, float *x, float *y, float *depth);
float camera_turn(float yaw_degrees, float direction, float seconds);
// The view stores pitch as an offset from CAMERA_PITCH_DEFAULT, so a zeroed view starts at the default.
float camera_pitch(float offset_degrees);
float camera_tilt(float offset_degrees, float axis, float seconds);
void camera_rotate_input(float yaw_degrees, float x, float z, float *world_x, float *world_z);

#endif
