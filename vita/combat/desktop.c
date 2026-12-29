#include "desktop.h"
#include <SDL_ttf.h>
#include <vr/vr_platform.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

SDL_Renderer *desktop_renderer;
static SDL_Window *window;
static TTF_Font *fonts[32];

typedef struct {
    char text[192];
    unsigned color, size;
    int w, h;
    SDL_Texture *texture;
} Label;

static Label labels[48];
static unsigned label_count;

bool desktop_init(void)
{
    vr_platform_desc platform = {"forest-combat", NULL};
    if (vr_platform_init(&platform) != VR_OK)
        return false;
    if (SDL_Init(SDL_INIT_VIDEO) || TTF_Init())
        goto failed;
    window = SDL_CreateWindow("Forest Combat", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              960, 544, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window)
        goto failed;
    desktop_renderer = SDL_CreateRenderer(window, -1, 0);
    if (!desktop_renderer || SDL_RenderSetLogicalSize(desktop_renderer, 960, 544))
        goto failed;
    fonts[20] = TTF_OpenFont(COMBAT_FONT, 20);
    if (!fonts[20])
        goto failed;
    // The macOS press-and-hold accent menu only fires while text input is active.
    SDL_StopTextInput();
    return true;
failed:
    fprintf(stderr, "Forest Combat: %s\n", SDL_GetError());
    desktop_end();
    return false;
}

void desktop_end(void)
{
    for (unsigned i = 0; i < SDL_arraysize(labels); ++i)
        if (labels[i].texture)
            SDL_DestroyTexture(labels[i].texture);
    for (unsigned i = 0; i < SDL_arraysize(fonts); ++i)
        if (fonts[i])
            TTF_CloseFont(fonts[i]);
    if (desktop_renderer) {
        render_end();
        SDL_DestroyRenderer(desktop_renderer);
    }
    if (window)
        SDL_DestroyWindow(window);
    vr_platform_shutdown();
    TTF_Quit();
    SDL_Quit();
}

bool desktop_keyboard(vr_input_state *pad)
{
    enum { W = 1 << 12, A = W << 1, S = W << 2, D = W << 3 };
    static const struct { SDL_Keycode key; unsigned bit; } bindings[] = {
        {SDLK_w, W}, {SDLK_a, A}, {SDLK_s, S}, {SDLK_d, D},
        {SDLK_UP, VR_BTN_UP}, {SDLK_DOWN, VR_BTN_DOWN},
        {SDLK_LEFT, VR_BTN_LEFT}, {SDLK_RIGHT, VR_BTN_RIGHT},
        {SDLK_RETURN, VR_BTN_CROSS}, {SDLK_b, VR_BTN_TRIANGLE},
        {SDLK_e, VR_BTN_SQUARE}, {SDLK_ESCAPE, VR_BTN_START},
        {SDLK_q, VR_BTN_L}, {SDLK_r, VR_BTN_R},
        {SDLK_BACKSPACE, VR_BTN_CIRCLE},
    };
    static unsigned held;
    unsigned taps = 0;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT)
            return false;
        if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
            held = taps = 0;
        if ((event.type != SDL_KEYDOWN && event.type != SDL_KEYUP) || event.key.repeat)
            continue;
        for (unsigned i = 0; i < SDL_arraysize(bindings); ++i) {
            if (event.key.keysym.sym != bindings[i].key)
                continue;
            if (event.type == SDL_KEYDOWN) {
                held |= bindings[i].bit;
                taps |= bindings[i].bit;
            } else {
                held &= ~bindings[i].bit;
            }
        }
    }
    unsigned keys = held | taps;
    pad->buttons |= keys & (W - 1);
    if (keys & (W | A | S | D)) {
        pad->left_x = !!(keys & D) - !!(keys & A);
        pad->left_y = !!(keys & S) - !!(keys & W);
    }
    if (keys & (VR_BTN_LEFT | VR_BTN_RIGHT | VR_BTN_UP | VR_BTN_DOWN)) {
        pad->right_x = !!(keys & VR_BTN_RIGHT) - !!(keys & VR_BTN_LEFT);
        pad->right_y = !!(keys & VR_BTN_DOWN) - !!(keys & VR_BTN_UP);
    }
    return true;
}

void desktop_clear(unsigned color)
{
    label_count = 0;
    SDL_SetRenderDrawColor(desktop_renderer, color, color >> 8, color >> 16, 255);
    SDL_RenderClear(desktop_renderer);
}

void desktop_rectangle(int x, int y, int w, int h, unsigned color)
{
    SDL_Rect rect = {x, y, w, h};
    SDL_SetRenderDrawColor(desktop_renderer, color, color >> 8, color >> 16, 255);
    SDL_RenderFillRect(desktop_renderer, &rect);
}

void desktop_text(int x, int y, unsigned color, float scale, const char *format, ...)
{
    unsigned size = (unsigned)(20 * scale);
    if (size >= SDL_arraysize(fonts) || label_count >= SDL_arraysize(labels))
        return;
    Label *label = &labels[label_count++];
    char text[sizeof label->text];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    if (!fonts[size])
        fonts[size] = TTF_OpenFont(COMBAT_FONT, size);
    if (!fonts[size])
        return;
    if (!label->texture || label->size != size || color != label->color || strcmp(text, label->text)) {
        SDL_Color tint = {color, color >> 8, color >> 16, 255};
        SDL_Surface *surface = TTF_RenderUTF8_Blended(fonts[size], text, tint);
        if (!surface)
            return;
        if (label->texture)
            SDL_DestroyTexture(label->texture);
        label->texture = SDL_CreateTextureFromSurface(desktop_renderer, surface);
        label->w = surface->w;
        label->h = surface->h;
        label->size = size;
        label->color = color;
        SDL_strlcpy(label->text, text, sizeof label->text);
        SDL_FreeSurface(surface);
    }
    SDL_Rect rect = {x, y - TTF_FontAscent(fonts[size]), label->w, label->h};
    SDL_RenderCopy(desktop_renderer, label->texture, NULL, &rect);
}
