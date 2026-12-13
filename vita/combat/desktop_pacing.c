#include "desktop_pacing.h"
#include "combat.h"

enum { FRAME_UNITS = 1000000 };

DesktopPacer desktop_pacer_start(uint64_t now)
{
    return (DesktopPacer){.deadline_units = now * COMBAT_HZ};
}

uint64_t desktop_pace(DesktopPacer *pacer, uint64_t now,
                      uint64_t (*clock_us)(void), void (*sleep_us)(uint64_t))
{
    pacer->deadline_units += FRAME_UNITS;
    const uint64_t deadline = (pacer->deadline_units + COMBAT_HZ - 1) / COMBAT_HZ;
    uint64_t requested = 0;
    while (now < deadline) {
        const uint64_t remaining = deadline - now;
        requested += remaining;
        sleep_us(remaining);
        now = clock_us();
    }
    if (now * COMBAT_HZ - pacer->deadline_units >= FRAME_UNITS / 2)
        pacer->deadline_units = now * COMBAT_HZ;
    return requested;
}
