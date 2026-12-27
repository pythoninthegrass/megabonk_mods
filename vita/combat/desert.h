#ifndef COMBAT_DESERT_H
#define COMBAT_DESERT_H

#include <stdbool.h>
#include <stdint.h>

// The stock Desert terrain grid; see "The Desert surface" in docs/vita-offline.md.
enum { DESERT_SIDE = 241, DESERT_VERTICES = DESERT_SIDE * DESERT_SIDE, DESERT_STAGES = 3 };

typedef struct {
    // Vertex heights in PC units, indexed column + row * DESERT_SIDE.
    float height[DESERT_VERTICES];
    float scale;
    // Vertices on the open ground a player can get to from the center.
    uint8_t reachable[DESERT_VERTICES];
} DesertMap;

// UnityEngine.Mathf.PerlinNoise.
float desert_perlin(float x, float y);
float desert_curve(float noise);
// The normalized noise grid for a run's map seed, stage counted from 0.
void desert_noise(float noise[DESERT_VERTICES], uint32_t seed, unsigned stage);
void desert_generate(DesertMap *map, uint32_t seed, unsigned stage);

// Positions and surface heights below are in preview world units, with the map centered on the origin.
float desert_column_x(const DesertMap *map, int column);
float desert_row_z(const DesertMap *map, int row);
// Distance from the center to the ground's edge along either axis.
float desert_half_extent(const DesertMap *map);
bool desert_inside(const DesertMap *map, float x, float z);
// Height of the triangle under a point; a point past the edge reads the edge.
float desert_surface(const DesertMap *map, float x, float z);
float desert_slope_degrees(const DesertMap *map, float x, float z);
// Stock floor rule: a step up is refused onto ground steeper than 45 degrees. Past the edge there is no ground.
bool desert_can_walk(const DesertMap *map, float x, float z, float feet);
// How far from one x,y,z point toward another a sphere of the radius gets before meeting the ground, 0 to 1.
float desert_clear_fraction(const DesertMap *map, const float from[3], const float to[3], float radius);
// Recomputes reachable; desert_generate calls it.
void desert_flood(DesertMap *map);
bool desert_reachable(const DesertMap *map, float x, float z);
// Moves anchor the least distance that puts every anchor + offset on reachable ground.
void desert_place(const DesertMap *map, const float (*offsets)[2], unsigned count, float anchor[2]);
// A seeded, level, reachable spot away from the center for the stage's boss shrine.
void desert_boss_spot(const DesertMap *map, uint32_t seed, float spot[2]);

#endif
