#pragma once

#include "render.h"
#include "runtime.h"
#include <SDL.h>

extern SDL_Renderer *desktop_renderer;
bool desktop_init(void);
void desktop_end(void);
Combat *desktop_game(void);
bool desktop_step(CombatView *view, uint64_t elapsed);
bool desktop_keyboard(vr_input_state *pad);
void desktop_clear(unsigned color);
void desktop_rectangle(int x, int y, int w, int h, unsigned color);
void desktop_text(int x, int y, unsigned color, float scale, const char *format, ...);
