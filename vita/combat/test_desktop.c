#include "desktop.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s: %s\n", #expr, SDL_GetError()); exit(1); } } while (0)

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
    CHECK(desktop_init());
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
    SDL_RenderPresent(desktop_renderer);
    SDL_Event quit = {.type = SDL_QUIT};
    CHECK(SDL_PushEvent(&quit) == 1);
    CHECK(!desktop_step(&view, 17000));
    desktop_end();
    return 0;
}
