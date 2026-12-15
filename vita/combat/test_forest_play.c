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

static unsigned free_enemy_slot(const Combat *game)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (!game->enemies[i].hp)
            return i;
    return 0;
}

static void defeat_boss(CombatView *view, Combat *game)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        bool boss = game->enemies[i].kind == COMBAT_ENEMY_BOSS && game->enemies[i].hp;
        game->enemies[i].hp = boss;
#ifdef COMBAT_OFFLINE
        if (boss)
            game->enemies[i].position = (CombatVec){game->player.x + 0.8f * game->aim.x,
                                                   game->player.z + 0.8f * game->aim.z};
#endif
    }
    game->live = 1;
    game->cooldown = 0;
    for (unsigned remaining = COMBAT_HZ; remaining && !game->boss_defeated; --remaining)
        CHECK(desktop_step(view, 17000));
    CHECK(game->boss_defeated);
}

int main(void)
{
    char home[] = "forest-test-home.XXXXXX";
    CHECK(mkdtemp(home) && setenv("HOME", home, 1) == 0);
#ifdef COMBAT_OFFLINE
    char forest_save[128];
    snprintf(forest_save, sizeof forest_save, "%s/.megabonk-vita-forest-progress", home);
    char offline_save[128];
    snprintf(offline_save, sizeof offline_save, "%s/.megabonk-vita-offline-progress", home);
    ForestProgress previous = {0};
    forest_progress_record(&previous, true, 99, 12);
    CHECK(forest_progress_store(forest_save, &previous));
    CHECK(forest_progress_store(offline_save, &previous));
#endif
    CHECK(desktop_init());
    CombatView view = {.count = 48};
    combat_view_load_progress(&view);
#ifdef COMBAT_OFFLINE
    CHECK(view.progress.runs == 1 && view.progress.clears == 1 && view.progress.best_level == 12);
#else
    CHECK(view.progress.runs == 0);
#endif
    const unsigned previous_runs = view.progress.runs, previous_clears = view.progress.clears;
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
    CHECK(view.character == 2);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_CHARACTER && !game->forest_active);
    tap(&view, SDLK_e);
    CHECK(view.screen == SCREEN_CHARACTER && !game->forest_active);
    tap(&view, SDLK_LEFT);
    tap(&view, SDLK_LEFT);
    CHECK(view.character == 0);
    CHECK(view.tier == 0);
    tap(&view, SDLK_UP);
    CHECK(view.tier == 0);
    tap(&view, SDLK_DOWN);
    CHECK(view.tier == 1);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_CHARACTER && !game->forest_active);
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
    defeat_boss(&view, game);
#ifdef COMBAT_OFFLINE
    CHECK(!game->portal_open && view.progress.runs == previous_runs);
    CHECK(view.progress.flags & FOREST_CL4NK_QUEST);
    CHECK(!forest_progress_tier_unlocked(&view.progress, 1));
    ForestProgress boss_save = {0};
    CHECK(forest_progress_load(offline_save, &boss_save));
    CHECK(boss_save.flags & FOREST_CL4NK_QUEST);
    tap(&view, SDLK_e);
    CHECK(game->phase == COMBAT_PLAY && view.progress.runs == previous_runs);
    CHECK(!game->final_swarm && game->ticks >= COMBAT_STAGE_TICKS - COMBAT_BOSS_GRACE_TICKS);
    game->ticks = COMBAT_STAGE_TICKS - 1;
    CHECK(desktop_step(&view, 17000));
    CHECK(game->final_swarm && game->phase == COMBAT_PLAY);
    game->health = 1;
    game->hit_cooldown = 0;
    game->enemies[0] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_GHOST};
    CHECK(desktop_step(&view, 17000));
    CHECK(game->phase == COMBAT_DEFEAT && forest_progress_tier_unlocked(&view.progress, 1));
    CHECK(!forest_progress_tier_unlocked(&view.progress, 2));
#else
    CHECK(game->portal_open);
    tap(&view, SDLK_e);
    CHECK(game->phase == COMBAT_EXITED);
#endif
    CHECK(desktop_step(&view, 100000) && view.progress.runs == previous_runs + 1 &&
          view.progress.clears == previous_clears + 1);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->forest_active && game->phase == COMBAT_PLAY);
    game->health = 1;
#ifdef COMBAT_OFFLINE
    game->silver = 12;
#endif
    game->enemies[0].position = game->player;
    CHECK(desktop_step(&view, 50000));
    CHECK(game->phase == COMBAT_DEFEAT && view.progress.runs == previous_runs + 2 &&
          view.progress.clears == previous_clears + 1);
    CHECK(desktop_step(&view, 50000) && view.progress.runs == previous_runs + 2 && !view.save_failed);
    CombatView reloaded = {0};
    combat_view_load_progress(&reloaded);
    CHECK(reloaded.progress.runs == previous_runs + 2 && reloaded.progress.clears == previous_clears + 1 &&
          reloaded.progress.kills == view.progress.kills);
#ifdef COMBAT_OFFLINE
    CHECK(forest_progress_tier_unlocked(&reloaded.progress, 1));
    CHECK(reloaded.progress.silver >= 12 && reloaded.progress.silver < FOREST_CL4NK_PRICE);
    tap(&reloaded, SDLK_RETURN);
    tap(&reloaded, SDLK_RIGHT);
    tap(&reloaded, SDLK_RIGHT);
    tap(&reloaded, SDLK_DOWN);
    tap(&reloaded, SDLK_e);
    tap(&reloaded, SDLK_RETURN);
    CHECK(reloaded.screen == SCREEN_CHARACTER && !(reloaded.progress.flags & FOREST_CL4NK_OWNED));
    const unsigned silver = reloaded.progress.silver;
    tap(&reloaded, SDLK_b);
    tap(&reloaded, SDLK_b);
    CHECK(reloaded.progress.silver == silver + 2 && (reloaded.progress.flags & FOREST_CL4NK_CLAIMED));
    tap(&reloaded, SDLK_e);
    tap(&reloaded, SDLK_e);
    CHECK(reloaded.progress.silver == silver + 2 - FOREST_CL4NK_PRICE);
    CombatView purchased = {0};
    combat_view_load_progress(&purchased);
    CHECK(purchased.progress.flags & FOREST_CL4NK_OWNED);
    CHECK(purchased.progress.silver == reloaded.progress.silver);
    CHECK(forest_progress_tier_unlocked(&purchased.progress, 1));
    tap(&purchased, SDLK_RETURN);
    tap(&purchased, SDLK_RIGHT);
    tap(&purchased, SDLK_RIGHT);
    tap(&purchased, SDLK_DOWN);
    tap(&purchased, SDLK_RETURN);
    CHECK(purchased.screen == SCREEN_RUN && game->character == &COMBAT_CL4NK && game->tier == 1);
    CHECK(!game->portal_open && !(purchased.progress.flags & FOREST_DESERT_QUEST));
    game->player = game->spawner;
    tap(&purchased, SDLK_e);
    CHECK(game->boss_spawned);
    defeat_boss(&purchased, game);
    CHECK(game->portal_open && !(purchased.progress.flags & FOREST_DESERT_QUEST));
    tap(&purchased, SDLK_e);
    CHECK(game->stage == 1 && game->phase == COMBAT_PLAY && !game->portal_open);
    CombatView after_portal = {0};
    combat_view_load_progress(&after_portal);
    CHECK(after_portal.progress.runs == previous_runs + 2 && after_portal.progress.clears == previous_clears + 1);
    CHECK(after_portal.progress.flags & FOREST_DESERT_QUEST);

    ForestProgress preserved = {0};
    CHECK(forest_progress_load(forest_save, &preserved));
    CHECK(preserved.runs == previous.runs && preserved.clears == previous.clears &&
          preserved.kills == previous.kills && preserved.best_level == previous.best_level);

    game->health = 1;
    game->shield = 0;
    game->hit_cooldown = 0;
    game->enemies[0] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_GHOST};
    CHECK(desktop_step(&purchased, 17000));
    CHECK(game->phase == COMBAT_DEFEAT && !(purchased.progress.flags & FOREST_TIER_3_CLEAR));
    ForestProgress tier3 = purchased.progress;
    tier3.flags |= FOREST_TIER_1_CLEAR | FOREST_TIER_2_CLEAR;
    CHECK(forest_progress_store_offline(offline_save, &tier3));
    CombatView finals = {0};
    combat_view_load_progress(&finals);
    CHECK(forest_progress_tier_unlocked(&finals.progress, 2));
    tap(&finals, SDLK_RETURN);
    tap(&finals, SDLK_DOWN);
    tap(&finals, SDLK_DOWN);
    tap(&finals, SDLK_RETURN);
    CHECK(finals.screen == SCREEN_RUN && game->tier == 2 && game->stage == 0);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->boss_spawned);
    defeat_boss(&finals, game);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->stage == 1 && !game->boss_spawned);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->boss_spawned);
    defeat_boss(&finals, game);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->stage == 2 && !game->boss_spawned && !game->final_boss);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->final_boss && game->boss_spawned && game->phase == COMBAT_PLAY);
    game->health = 1;
    game->hit_cooldown = 0;
    game->enemies[free_enemy_slot(game)] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_GHOST};
    CHECK(desktop_step(&finals, 17000));
    CHECK(game->phase == COMBAT_DEFEAT && !(finals.progress.flags & FOREST_TIER_3_CLEAR));
    ForestProgress lost = {0};
    CHECK(forest_progress_load(offline_save, &lost));
    CHECK(!(lost.flags & FOREST_TIER_3_CLEAR));
    tap(&finals, SDLK_RETURN);
    CHECK(game->phase == COMBAT_PLAY && game->stage == 0 && game->tier == 2 && !game->final_boss);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->boss_spawned);
    defeat_boss(&finals, game);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->stage == 1);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->boss_spawned);
    defeat_boss(&finals, game);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->stage == 2 && !game->boss_spawned);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->final_boss);
    defeat_boss(&finals, game);
    CHECK(game->boss_defeated && game->portal_open && !game->final_swarm);
    game->player = game->spawner;
    tap(&finals, SDLK_e);
    CHECK(game->phase == COMBAT_EXITED);
    CHECK((finals.progress.flags & FOREST_TIER_3_CLEAR) && (finals.progress.flags & FOREST_CL4NK_QUEST));
    const unsigned winner_clears = finals.progress.clears, winner_runs = finals.progress.runs;
    CombatView winner = {0};
    combat_view_load_progress(&winner);
    CHECK((winner.progress.flags & FOREST_TIER_3_CLEAR) && winner.progress.clears == winner_clears &&
          winner.progress.runs == winner_runs);
#endif
    desktop_end();
}
