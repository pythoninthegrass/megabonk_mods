#include "render.h"
#include "sweep.h"

#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#ifdef COMBAT_RUNTIME
#include "runtime.h"
#include <vr/vr_platform.h>
#define BUTTON(name) VR_BTN_##name
#else
#define BUTTON(name) SCE_CTRL_##name
#endif

enum { TICK_UNITS = 1000000, COUNT_STEP = 24 };

unsigned int _newlib_heap_size_user = 8 * 1024 * 1024;

static Combat game;

static void choose_benchmark(CombatView *view, uint32_t pressed)
{
    if ((pressed & BUTTON(LEFT)) && view->count > COUNT_STEP)
        view->count -= COUNT_STEP;
    if ((pressed & BUTTON(RIGHT)) && view->count < COMBAT_CAPACITY)
        view->count += COUNT_STEP;
    if (pressed & BUTTON(UP))
        view->scattered = false;
    if (pressed & BUTTON(DOWN))
        view->scattered = true;
    if (pressed & BUTTON(CIRCLE)) {
        view->screen = SCREEN_TITLE;
    } else if (pressed & (BUTTON(TRIANGLE) | BUTTON(SQUARE))) {
        if (sweep_start(&game, (pressed & BUTTON(SQUARE)) != 0))
            view->screen = SCREEN_RUN;
    } else if ((pressed & BUTTON(CROSS)) && combat_benchmark(&game, view->count, view->scattered)) {
        sweep_cancel();
        view->screen = SCREEN_RUN;
    }
}

static bool handle_buttons(CombatView *view, uint32_t pressed)
{
    if (pressed & BUTTON(START)) {
        if (view->screen == SCREEN_TITLE)
            return false;
        sweep_cancel();
        view->screen = SCREEN_TITLE;
        combat_start(&game);
        return true;
    }
    switch (view->screen) {
    case SCREEN_TITLE:
        if (pressed & BUTTON(TRIANGLE)) {
            view->screen = SCREEN_BENCHMARK;
        } else if (pressed & BUTTON(CROSS)) {
            combat_start(&game);
            combat_seed(&game, (uint32_t)sceKernelGetProcessTimeWide());
            view->screen = SCREEN_RUN;
        }
        break;
    case SCREEN_BENCHMARK:
        choose_benchmark(view, pressed);
        break;
    case SCREEN_RUN:
        if (sweep_active())
            break;
        if (game.benchmark && (pressed & BUTTON(SQUARE))) {
            sweep_cancel();
            combat_benchmark(&game, view->count, view->scattered);
        }
        if (!game.benchmark && (pressed & BUTTON(SQUARE)))
            if (!combat_interact(&game))
                combat_exit(&game);
        if ((game.phase == COMBAT_DEFEAT || game.phase == COMBAT_EXITED) && (pressed & BUTTON(CROSS)))
            combat_start(&game);
        if (game.phase == COMBAT_UPGRADE) {
            if ((pressed & BUTTON(UP)) && view->choice > 0)
                --view->choice;
            if ((pressed & BUTTON(DOWN)) && view->choice + 1 < game.offer_count)
                ++view->choice;
            if (pressed & BUTTON(CROSS))
                combat_choose(&game, view->choice);
        }
        break;
    }
    return true;
}

int main(void)
{
    sweep_memory_baseline();
#ifdef COMBAT_RUNTIME
    vr_platform_desc platform = {"combat-runtime", NULL};
    if (vr_platform_init(&platform) != VR_OK || !render_init())
        return 1;
    vr_input_state pad;
    vr_log(VR_LOG_INFO, "Combat ready");
#else
    if (sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE) < 0 || !render_init())
        return 1;
    SceCtrlData pad = {.lx = 128, .ly = 128, .rx = 128, .ry = 128};
#endif
    CombatView view = {.screen = SCREEN_TITLE, .count = 48};
    combat_start(&game);
    uint32_t previous_buttons = 0;
    uint64_t last = sceKernelGetProcessTimeWide();
    unsigned accumulator = 0;
    for (;;) {
#ifdef COMBAT_RUNTIME
        vr_input_poll(&pad);
        uint32_t pressed = runtime_pressed(&pad, previous_buttons);
        bool changed = previous_buttons != pad.buttons;
#else
        SceCtrlData sample;
        if (sceCtrlPeekBufferPositive(0, &sample, 1) > 0)
            pad = sample;
        uint32_t pressed = pad.buttons & ~previous_buttons;
#endif
        previous_buttons = pad.buttons;
        const bool was_running = view.screen == SCREEN_RUN && game.phase == COMBAT_PLAY;
        const unsigned previous_tick = game.ticks;
        if (!handle_buttons(&view, pressed))
            break;
        uint64_t now = sceKernelGetProcessTimeWide(), elapsed = now - last;
        last = now;
        if (was_running && view.screen == SCREEN_RUN && game.ticks == previous_tick) {
#ifdef COMBAT_RUNTIME
            const CombatInput input = sweep_active() ? (CombatInput){0} : runtime_input(&pad);
#else
            const CombatInput input = sweep_active() ? (CombatInput){0} : (CombatInput){
                .move = {combat_axis(pad.lx), combat_axis(pad.ly)},
                .aim = {combat_axis(pad.rx), combat_axis(pad.ry)},
            };
#endif
            accumulator += (elapsed > 100000 ? 100000 : (unsigned)elapsed) * COMBAT_HZ;
            while (accumulator >= TICK_UNITS && game.phase == COMBAT_PLAY) {
                accumulator -= TICK_UNITS;
                combat_tick(&game, input);
                if (game.phase == COMBAT_UPGRADE)
                    view.choice = 0;
            }
        } else {
            accumulator = 0;
        }
        sweep_update(&game);
        if (game.ticks < previous_tick)
            accumulator = 0;
        render_frame(&game, &view);
#ifdef COMBAT_RUNTIME
        if (!sweep_active() && (changed || (game.ticks != previous_tick && game.ticks % 30 == 0)))
            vr_log(VR_LOG_INFO, "screen=%d phase=%d tick=%u x100=%d z100=%d live=%u",
                   view.screen, game.phase, game.ticks, (int)(100 * game.player.x), (int)(100 * game.player.z), game.live);
#endif
    }
    render_end();
#ifdef COMBAT_RUNTIME
    vr_platform_shutdown();
#endif
    return 0;
}
