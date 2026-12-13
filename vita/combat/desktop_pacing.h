#ifndef DESKTOP_PACING_H
#define DESKTOP_PACING_H

#include <stdint.h>

typedef struct {
    uint64_t deadline_units;
} DesktopPacer;

DesktopPacer desktop_pacer_start(uint64_t now);
uint64_t desktop_pace(DesktopPacer *pacer, uint64_t now,
                      uint64_t (*clock_us)(void), void (*sleep_us)(uint64_t));

#endif
