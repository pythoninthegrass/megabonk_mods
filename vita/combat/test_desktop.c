#include "desktop.h"
#include "desktop_pacing.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s: %s\n", #expr, SDL_GetError()); exit(1); } } while (0)

static uint64_t fake_now;
static int wake_offset;
static unsigned waits;

static uint64_t fake_clock(void)
{
    return fake_now;
}

static void fake_wait(uint64_t delay)
{
    CHECK(delay > 0);
    ++waits;
    fake_now += (int64_t)delay + wake_offset;
    wake_offset = 0;
}

static uint64_t pace(DesktopPacer *pacer)
{
    waits = 0;
    return desktop_pace(pacer, fake_now, fake_clock, fake_wait);
}

static void check_pacing(void)
{
    fake_now = 7000;
    DesktopPacer pacer = desktop_pacer_start(fake_now);
    fake_now += 2000;
    CHECK(pace(&pacer) == 14667 && fake_now == 23667 && waits == 1);

    fake_now += 1000;
    wake_offset = 4000;
    CHECK(pace(&pacer) == 15667 && fake_now == 44334 && waits == 1);
    CHECK(pace(&pacer) == 12666 && fake_now == 57000 && waits == 1);

    wake_offset = -500;
    CHECK(pace(&pacer) == 17167 && fake_now == 73667 && waits == 2);

    fake_now = 92000;
    CHECK(pace(&pacer) == 0 && waits == 0);
    CHECK(pace(&pacer) == 15000 && fake_now == 107000 && waits == 1);

    fake_now += 200000;
    CHECK(pace(&pacer) == 0 && waits == 0);
    const uint64_t restart = fake_now;
    for (unsigned frame = 0; frame < 600; ++frame) {
        uint64_t delay = pace(&pacer);
        CHECK((delay == 16666 || delay == 16667) && waits == 1);
    }
    CHECK(fake_now == restart + 10000000);

    wake_offset = 50000;
    CHECK(pace(&pacer) == 16667 && waits == 1);
    CHECK(pace(&pacer) == 16667 && waits == 1);
}

static void key(SDL_Keycode code, Uint32 type)
{
    SDL_Event event = {.type = type};
    event.key.keysym.sym = code;
    CHECK(SDL_PushEvent(&event) == 1);
}

static unsigned pixel(int x, int y)
{
    SDL_Rect point = {x, y, 1, 1};
    unsigned color;
    CHECK(SDL_RenderReadPixels(desktop_renderer, &point, SDL_PIXELFORMAT_ABGR8888, &color, 4) == 0);
    return color;
}

int main(void)
{
    check_pacing();
    CHECK(desktop_init());
    // The macOS press-and-hold accent menu needs an active text-input context.
    CHECK(!SDL_IsTextInputActive());
    CombatView view = {.count = 48};
    Combat *game = desktop_game();
    combat_start(game);
    CHECK(desktop_step(&view, 0));
    CHECK(pixel(205, 146) == 0xff9bde81);
    SDL_RenderPresent(desktop_renderer);
    key(SDLK_b, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 17000));
    CHECK(view.screen == SCREEN_BENCHMARK);
    key(SDLK_RIGHT, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 17000));
    CHECK(desktop_step(&view, 17000));
    CHECK(view.count == 72);
    key(SDLK_RIGHT, SDL_KEYUP);
    key(SDLK_RETURN, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 17000));
    CHECK(game->benchmark && game->live == 72);
    key(SDLK_RETURN, SDL_KEYUP);
    key(SDLK_ESCAPE, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 17000));
    CHECK(view.screen == SCREEN_TITLE);
    key(SDLK_ESCAPE, SDL_KEYUP);
    key(SDLK_RETURN, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 17000));
    CHECK(view.screen == SCREEN_RUN && !game->benchmark);
    key(SDLK_d, SDL_KEYDOWN);
    key(SDLK_LEFT, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 50000));
    CHECK(game->ticks == 3 && game->player.x > 0 && game->aim.x < 0);
    CHECK(pixel(480, 267) == 0xff76a962);
    CHECK(pixel(205, 146) != 0xff9bde81 && pixel(20, 20) == 0xff24201a);
    static const struct { uint64_t elapsed; unsigned ticks; } intervals[] = {
        {5000, 3}, {11667, 4}, {1000, 4}, {32333, 6}, {250000, 12}, {16667, 13},
    };
    for (unsigned i = 0; i < SDL_arraysize(intervals); ++i) {
        CHECK(desktop_step(&view, intervals[i].elapsed));
        CHECK(game->ticks == intervals[i].ticks);
    }
    SDL_RenderPresent(desktop_renderer);
    SDL_Event quit = {.type = SDL_QUIT};
    CHECK(SDL_PushEvent(&quit) == 1);
    CHECK(!desktop_step(&view, 17000));
#ifdef COMBAT_PROFILE_STRESS
    const unsigned counts[] = {500, 1000};
    for (unsigned i = 0; i < SDL_arraysize(counts); ++i) {
        CHECK(combat_benchmark(game, counts[i], true));
        for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
            game->drops[slot] = (CombatDrop){.active = true};
        game->portal_open = true;
        game->benchmark = false;
        CHECK(render_frame(game, &(CombatView){.screen = SCREEN_RUN}));
        SDL_RenderPresent(desktop_renderer);
    }
#endif
    desktop_end();
    return 0;
}
