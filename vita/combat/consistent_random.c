#include "consistent_random.h"

static int32_t wrapped_subtract(int32_t left, int32_t right)
{
    int64_t difference = (int64_t)left - right;
    if (difference < INT32_MIN)
        difference += INT64_C(1) << 32;
    else if (difference > INT32_MAX)
        difference -= INT64_C(1) << 32;
    return (int32_t)difference;
}

void consistent_random_seed(ConsistentRandom *rng, uint32_t seed)
{
    int32_t last = 161803398 - (int32_t)(seed & INT32_MAX), next = 1;
    rng->values[55] = last;
    for (unsigned i = 1; i < 55; ++i) {
        unsigned slot = 21 * i % 55;
        rng->values[slot] = next;
        next = wrapped_subtract(last, next);
        if (next < 0)
            next += INT32_MAX;
        last = rng->values[slot];
    }
    for (unsigned pass = 0; pass < 4; ++pass) {
        for (unsigned slot = 1; slot <= 55; ++slot) {
            int32_t value = wrapped_subtract(rng->values[slot], rng->values[1 + (slot + 30) % 55]);
            rng->values[slot] = value < 0 ? value + INT32_MAX : value;
        }
    }
    rng->head = 0;
    rng->tail = 21;
}

double consistent_random_sample(ConsistentRandom *rng)
{
    rng->head = rng->head % 55 + 1;
    rng->tail = rng->tail % 55 + 1;
    int32_t value = wrapped_subtract(rng->values[rng->head], rng->values[rng->tail]);
    if (value == INT32_MAX)
        --value;
    if (value < 0)
        value += INT32_MAX;
    rng->values[rng->head] = value;
    return value * (1.0 / INT32_MAX);
}
