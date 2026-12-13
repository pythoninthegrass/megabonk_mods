#define _POSIX_C_SOURCE 200809L
#define _DARWIN_C_SOURCE

#include "desktop.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "failed: %s\n", #expr); exit(1); } } while (0)

static void key(SDL_Keycode code, Uint32 type)
{
    SDL_Event event = {.type = type};
    event.key.keysym.sym = code;
    CHECK(SDL_PushEvent(&event) == 1);
}

static void tap(CombatView *view, SDL_Keycode code)
{
    key(code, SDL_KEYDOWN);
    CHECK(desktop_step(view, 17000));
    key(code, SDL_KEYUP);
    CHECK(desktop_step(view, 0));
}

int main(void)
{
    char home[] = "forest-test-home.XXXXXX";
    CHECK(mkdtemp(home) && setenv("HOME", home, 1) == 0);
#ifdef COMBAT_OFFLINE
    char forest_save[128];
    snprintf(forest_save, sizeof forest_save, "%s/.megabonk-vita-forest-progress", home);
    ForestProgress previous = {0};
    forest_progress_record(&previous, true, 99, 12);
    CHECK(forest_progress_store(forest_save, &previous));
#endif
    CHECK(desktop_init());
    CombatView view = {.count = 48};
    combat_view_load_progress(&view);
    CHECK(view.progress.runs == 0);
    Combat *game = desktop_game();
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_CHARACTER && !game->forest_active);
#ifdef COMBAT_OFFLINE
    CHECK(view.character == 0);
    tap(&view, SDLK_LEFT);
    CHECK(view.character == 0);
    tap(&view, SDLK_RIGHT);
    CHECK(view.character == 1);
    tap(&view, SDLK_RIGHT);
    CHECK(view.character == 1);
    tap(&view, SDLK_LEFT);
    CHECK(view.character == 0);
    CHECK(view.tier == 0);
    tap(&view, SDLK_UP);
    CHECK(view.tier == 0);
    tap(&view, SDLK_DOWN);
    tap(&view, SDLK_DOWN);
    tap(&view, SDLK_DOWN);
    CHECK(view.tier == 2);
    tap(&view, SDLK_UP);
    tap(&view, SDLK_UP);
    CHECK(view.tier == 0);
#endif
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->forest_active);
#ifdef COMBAT_OFFLINE
    CHECK(strcmp(game->character->name, "Sir Oofie") == 0);
#else
    CHECK(game->character == &COMBAT_TONY_MCZOOM);
#endif
    CHECK(forest_cell(game->player.x, game->player.z) == game->forest.start);
    CHECK(forest_cell(game->spawner.x, game->spawner.z) >= 0);
    SDL_Keycode move = game->aim.x > 0 ? SDLK_d : game->aim.x < 0 ? SDLK_a :
                       game->aim.z > 0 ? SDLK_s : SDLK_w;
    key(move, SDL_KEYDOWN);
    for (unsigned i = 0; i < 15; ++i)
        CHECK(desktop_step(&view, 50000));
    CHECK(game->ticks == 45 && forest_cell(game->player.x, game->player.z) == game->forest.first);
    key(move, SDL_KEYUP);
    tap(&view, SDLK_e);
    CHECK(game->boss_spawned);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        game->enemies[i].hp = game->enemies[i].kind == COMBAT_ENEMY_BOSS;
#ifdef COMBAT_OFFLINE
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->enemies[i].hp) {
            game->enemies[i].position = (CombatVec){game->player.x + 0.8f * game->aim.x,
                                                   game->player.z + 0.8f * game->aim.z};
            break;
        }
    }
#endif
    game->live = 1;
    game->cooldown = 0;
    for (unsigned remaining = COMBAT_HZ; remaining && !game->boss_defeated; --remaining)
        CHECK(desktop_step(&view, 17000));
    CHECK(game->boss_defeated);
#ifdef COMBAT_OFFLINE
    CHECK(!game->portal_open && view.progress.runs == 0);
    tap(&view, SDLK_e);
    CHECK(game->phase == COMBAT_PLAY && view.progress.runs == 0);
    CHECK(!game->final_swarm && game->ticks >= COMBAT_STAGE_TICKS - COMBAT_BOSS_GRACE_TICKS);
    game->ticks = COMBAT_STAGE_TICKS - 1;
    CHECK(desktop_step(&view, 17000));
    CHECK(game->final_swarm && game->phase == COMBAT_PLAY);
    game->health = 1;
    game->hit_cooldown = 0;
    game->enemies[0] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_GHOST};
    CHECK(desktop_step(&view, 17000));
    CHECK(game->phase == COMBAT_DEFEAT && view.progress.runs == 1 && view.progress.clears == 1);
#else
    CHECK(game->portal_open);
    tap(&view, SDLK_e);
    CHECK(game->phase == COMBAT_EXITED && view.progress.runs == 1 && view.progress.clears == 1);
#endif
    CHECK(desktop_step(&view, 100000) && view.progress.runs == 1);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->forest_active && game->phase == COMBAT_PLAY);
    game->health = 1;
    game->enemies[0].position = game->player;
    CHECK(desktop_step(&view, 50000));
    CHECK(game->phase == COMBAT_DEFEAT && view.progress.runs == 2 && view.progress.clears == 1);
    CHECK(desktop_step(&view, 50000) && view.progress.runs == 2 && !view.save_failed);
    CombatView reloaded = {0};
    combat_view_load_progress(&reloaded);
    CHECK(reloaded.progress.runs == 2 && reloaded.progress.clears == 1 && reloaded.progress.kills == view.progress.kills);
#ifdef COMBAT_OFFLINE
    ForestProgress preserved = {0};
    CHECK(forest_progress_load(forest_save, &preserved));
    CHECK(preserved.runs == previous.runs && preserved.clears == previous.clears &&
          preserved.kills == previous.kills && preserved.best_level == previous.best_level);
#endif
    desktop_end();
}
