#include "desktop.h"
#include "desktop_pacing.h"
#include <vr/vr_platform.h>

int main(void)
{
    if (!desktop_init())
        return 1;
    CombatView view = {.count = 48};
#ifdef COMBAT_FOREST_RUN
    combat_view_load_progress(&view);
#endif
    combat_start(desktop_game());
    uint64_t last = vr_time_us();
    DesktopPacer pacer = desktop_pacer_start(last);
    for (;;) {
        uint64_t now = vr_time_us();
        if (!desktop_step(&view, now - last))
            break;
        last = now;
        SDL_RenderPresent(desktop_renderer);
        desktop_pace(&pacer, vr_time_us(), vr_time_us, vr_sleep_us);
    }
    desktop_end();
    return 0;
}
