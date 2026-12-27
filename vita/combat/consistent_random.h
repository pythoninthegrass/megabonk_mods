#ifndef COMBAT_CONSISTENT_RANDOM_H
#define COMBAT_CONSISTENT_RANDOM_H

#include <stdint.h>

// The game's ConsistentRandom, the subtractive generator of .NET's System.Random.
typedef struct {
    int32_t values[56];
    unsigned head, tail;
} ConsistentRandom;

void consistent_random_seed(ConsistentRandom *rng, uint32_t seed);
// The next draw in [0, 1).
double consistent_random_sample(ConsistentRandom *rng);

#endif
