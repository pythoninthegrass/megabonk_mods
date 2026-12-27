#ifndef COMBAT_DESERT_H
#define COMBAT_DESERT_H

#include <stdint.h>

// The stock Desert terrain grid; see "The Desert surface" in docs/vita-offline.md.
enum { DESERT_SIDE = 241, DESERT_VERTICES = DESERT_SIDE * DESERT_SIDE, DESERT_STAGES = 3 };

typedef struct {
    // Vertex heights in PC units, indexed column + row * DESERT_SIDE.
    float height[DESERT_VERTICES];
    float scale;
} DesertMap;

// UnityEngine.Mathf.PerlinNoise.
float desert_perlin(float x, float y);
float desert_curve(float noise);
// The normalized noise grid for a run's map seed, stage counted from 0.
void desert_noise(float noise[DESERT_VERTICES], uint32_t seed, unsigned stage);
void desert_generate(DesertMap *map, uint32_t seed, unsigned stage);

#endif
