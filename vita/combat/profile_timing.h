#ifndef COMBAT_PROFILE_TIMING_H
#define COMBAT_PROFILE_TIMING_H

#include <stdint.h>

typedef struct {
    uint64_t simulation_start, simulation_end;
    uint64_t submission_start, submission_end;
    uint64_t present_start, present_end;
} ProfileTiming;

extern ProfileTiming profile_timing;

#endif
