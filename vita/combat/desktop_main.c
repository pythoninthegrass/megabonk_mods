#include "desktop.h"
#include <vr/vr_platform.h>

int main(void)
{
    if (!desktop_init())
        return 1;
    CombatView view = {.count = 48};
    combat_start(desktop_game());
    uint64_t last = vr_time_us();
    for (;;) {
        uint64_t now = vr_time_us();
        if (!desktop_step(&view, now - last))
            break;
        last = now;
        SDL_RenderPresent(desktop_renderer);
        uint64_t spent = vr_time_us() - now;
        if (spent < 1000000 / COMBAT_HZ)
            vr_sleep_us(1000000 / COMBAT_HZ - spent);
    }
    desktop_end();
    return 0;
}
