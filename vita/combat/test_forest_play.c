#define _POSIX_C_SOURCE 200809L
#define _DARWIN_C_SOURCE

#include "camera.h"
#include "desktop.h"
#include <math.h>
#include "sprite_assets.h"
#ifdef COMBAT_OFFLINE
#include "combat_internal.h"
#include "shop.h"
#include "unlocks.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)

// 2x2 opaque fixture: (0,0) red, (1,0) green, (0,1) blue, (1,1) yellow.
static const unsigned char fixture_png[] = {
    137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13,
    73, 72, 68, 82, 0, 0, 0, 2, 0, 0, 0, 2,
    8, 6, 0, 0, 0, 114, 182, 13, 36, 0, 0, 0,
    20, 73, 68, 65, 84, 120, 156, 99, 248, 207, 192, 240,
    31, 12, 129, 52, 16, 48, 252, 7, 0, 71, 202, 8,
    248, 139, 78, 67, 133, 0, 0, 0, 0, 73, 69, 78,
    68, 174, 66, 96, 130,
};

static void write_fixture(const char *path)
{
    FILE *file = fopen(path, "wb");
    CHECK(file);
    CHECK(fwrite(fixture_png, 1, sizeof fixture_png, file) == sizeof fixture_png);
    CHECK(fclose(file) == 0);
}

static unsigned pixel(int x, int y)
{
    if (x < 0 || y < 0 || x >= 960 || y >= 544)
        return 0;
    SDL_Rect point = {x, y, 1, 1};
    unsigned color;
    CHECK(SDL_RenderReadPixels(desktop_renderer, &point, SDL_PIXELFORMAT_ABGR8888, &color, 4) == 0);
    return color;
}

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

// An evaded hit leaves the player alive, so pin the next defense roll to 0.999 before the step.
static void step_into_hit(CombatView *view, Combat *game, uint64_t elapsed)
{
#ifdef COMBAT_OFFLINE
    game->defense_rng.state = 15872;
#else
    (void)game;
#endif
    CHECK(desktop_step(view, elapsed));
}

#ifdef COMBAT_OFFLINE
static unsigned sprite_color(unsigned index)
{
    return 0xff000000 | (255 - index) << 16 | index;
}

static void check_color_near(int x, int y, unsigned expected)
{
    for (int dy = -4; dy <= 4; ++dy)
        for (int dx = -4; dx <= 4; ++dx)
            if (pixel(x + dx, y + dy) == expected)
                return;
    fprintf(stderr, "expected ABGR %#010x near (%d, %d), center was %#010x\n",
            expected, x, y, pixel(x, y));
    exit(1);
}

static unsigned front_shade(unsigned color)
{
    return 0xff000000 | ((color >> 16 & 255) * 195 / 255) << 16 | ((color >> 8 & 255) * 195 / 255) << 8 |
           (color & 255) * 195 / 255;
}

static void check_world_color(const Combat *game, const CombatView *view, CombatVec p, float height, unsigned expected)
{
    float x, y;
    float base = game->forest_active ? forest_surface(&game->forest, p.x, p.z) : 0;
    CHECK(render_world_to_screen(game, view, p.x, base + height, p.z, &x, &y));
    check_color_near((int)x, (int)y, expected);
}

static void check_manifest(const char *directory)
{
    const bool fallback = strcmp(directory, "fallback") == 0;
    CHECK(setenv("MEGABONK_ASSET_DIR", directory, 1) == 0);
    unsetenv("MEGABONK_SPRITE");
    CHECK(desktop_init());
    CombatView view = {.screen = SCREEN_RUN};
    Combat *game = desktop_game();
    combat_start_forest_as(game, 42, &COMBAT_CL4NK);
    memset(game->enemies, 0, sizeof game->enemies);
    game->boss_spawned = true;
    static const struct {
        const CombatCharacter *character;
        unsigned sprite, weapon;
    } characters[] = {
        {&COMBAT_CL4NK, 2, 17}, {&COMBAT_FOX, 1, 18},
        {&COMBAT_SIR_OOFIE, 3, 16}, {&COMBAT_TONY_MCZOOM, 4, 0},
    };
    for (unsigned i = 0; i < SDL_arraysize(characters); ++i) {
        game->character = characters[i].character;
        CHECK(render_frame(game, &view));
        check_world_color(game, &view, game->player, 1.0f,
                         fallback && i == 0 ? front_shade(0xff9bde81) : sprite_color(characters[i].sprite));
        CHECK(pixel(562, 38) == (characters[i].weapon ? sprite_color(characters[i].weapon) : 0xff24201a));
        if (i == 0)
            check_color_near(480, 300, fallback ? front_shade(0xff9bde81) : sprite_color(characters[i].sprite));
    }

    view.yaw = 90;
    const CombatVec ahead = {game->player.x + 4, game->player.z};
    game->enemies[0] = (CombatEnemy){ahead, 1, COMBAT_ENEMY_NORMAL};
    CHECK(render_frame(game, &view));
    float ahead_x, ahead_y;
    CHECK(render_world_to_screen(game, &view, ahead.x, forest_surface(&game->forest, ahead.x, ahead.z), ahead.z,
                                 &ahead_x, &ahead_y));
    CHECK(ahead_x > 479 && ahead_x < 481 && ahead_y < 272);
    check_world_color(game, &view, ahead, 0.95f, sprite_color(5));
    game->enemies[0].hp = 0;
    view.yaw = 0;

    game->forest_active = false;
    game->player = (CombatVec){10, 0};
    const CombatVec target = {11, 0};
    static const unsigned enemy_fallback[] = {0, 0xffc84bd8, 0, 0xffe8d6b0, 0, 0xff3030e0};
    for (unsigned kind = COMBAT_ENEMY_NORMAL; kind <= COMBAT_ENEMY_GHOST_RED; ++kind) {
        game->enemies[0] = (CombatEnemy){target, 1, kind};
        CHECK(render_frame(game, &view));
        check_world_color(game, &view, target, kind == COMBAT_ENEMY_BOSS ? 1.6f : kind == COMBAT_ENEMY_NORMAL ? 0.47f : 0.2f,
                          fallback && enemy_fallback[kind] ? front_shade(enemy_fallback[kind]) : sprite_color(5 + kind));
    }
    static const struct {
        CombatEnemyKind kind;
        unsigned sprite, box;
        bool dropped_in_fallback;
        ProgressMap map;
    } extra[] = {
        {COMBAT_ENEMY_MUMMY, 21, 0xff6137d8, true, PROGRESS_MAP_DESERT},
        {COMBAT_ENEMY_SCORPION, 22, 0xff6137d8, false, PROGRESS_MAP_DESERT},
        {COMBAT_ENEMY_SKELETON_KING, 19, 0xffa0a0a8, true, PROGRESS_MAP_GRAVEYARD},
        {COMBAT_ENEMY_GHOSTHAM, 20, 0xff70d0a0, false, PROGRESS_MAP_GRAVEYARD},
        {COMBAT_ENEMY_ZOMBIE, 23, 0xff607c55, false, PROGRESS_MAP_GRAVEYARD},
        {COMBAT_ENEMY_HEAD, 24, 0xff707ec3, true, PROGRESS_MAP_GRAVEYARD},
        {COMBAT_ENEMY_SKELETON, 25, 0xffd0dedc, false, PROGRESS_MAP_GRAVEYARD},
        {COMBAT_ENEMY_GHOUL, 26, 0xff775ca0, false, PROGRESS_MAP_GRAVEYARD},
        {COMBAT_ENEMY_SKELETON_ARMORED, 27, 0xff9b8a70, false, PROGRESS_MAP_GRAVEYARD},
        {COMBAT_ENEMY_SLIME, 28, 0xff62d86a, true, PROGRESS_MAP_FOREST},
        {COMBAT_ENEMY_BEE, 29, 0xff30c8f0, false, PROGRESS_MAP_FOREST},
        {COMBAT_ENEMY_BOOMER_SPIDER, 30, 0xff3a4a9a, false, PROGRESS_MAP_FOREST},
        {COMBAT_ENEMY_GOLEM, 31, 0xff8a8f94, false, PROGRESS_MAP_FOREST},
        {COMBAT_ENEMY_GOBLIN_TANK, 32, 0xff2f6b3c, false, PROGRESS_MAP_FOREST},
        {COMBAT_ENEMY_MINIBOSS_GOLEM, 33, 0xff6f7a80, false, PROGRESS_MAP_FOREST},
        {COMBAT_ENEMY_MINIBOSS_PIG, 34, 0xffa08cf0, true, PROGRESS_MAP_FOREST},
    };
    for (unsigned i = 0; i < SDL_arraysize(extra); ++i) {
        game->enemies[0] = (CombatEnemy){target, 2, extra[i].kind};
        // Only the current map's art is resident.
        game->map = extra[i].map;
        CHECK(render_frame(game, &view));
        check_world_color(game, &view, target, extra[i].kind == COMBAT_ENEMY_HEAD ? 0.30f : 0.6f,
                          fallback && extra[i].dropped_in_fallback ? front_shade(extra[i].box) : sprite_color(extra[i].sprite));
    }
    game->map = PROGRESS_MAP_FOREST;
    game->enemies[0] = (CombatEnemy){target, 1, COMBAT_ENEMY_BOSS};
    game->final_boss = true;
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, target, 1.6f, fallback ? front_shade(0xffc84bd8) : sprite_color(6));
    game->enemies[0].hp = 0;

    game->drops[0] = (CombatDrop){.position = target, .active = true};
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, target, 0.25f, fallback ? front_shade(0xfff0e243) : sprite_color(11));
    check_world_color(game, &view, (CombatVec){14, 0}, 2.5f, sprite_color(15));
    game->drops[0].active = false;

    game->spawner = target;
    game->portal_open = true;
    game->final_boss = false;
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, target, 1.6f, sprite_color(13));
    game->final_boss = true;
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, target, fallback ? 1.9f : 1.75f, fallback ? front_shade(0xfff0c040) : sprite_color(14));

    combat_start_forest_as(game, 42, &COMBAT_TONY_MCZOOM);
    game->boss_spawned = true;
    const CombatVec dagger = {game->player.x + 3, game->player.z};
    game->spawner = dagger;
    game->boss_spawned = false;
    game->tier = game->stage = 2;
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, dagger, fallback ? 0.6f : 1.6f, fallback ? front_shade(0xffc84bd8) : sprite_color(14));

    game->boss_spawned = true;
    game->shots[0] = (CombatShot){.position = dagger, .ticks_left = 1};
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, dagger, fallback ? 0.75f : 0.68f, fallback ? front_shade(0xff8eeaff) : sprite_color(12));

    // Bullets and fireballs are plain boxes, and a second weapon adds a list of the slots.
    game->shots[0].weapon = WEAPON_REVOLVER;
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, dagger, 0.75f, front_shade(0xff2bd7ff));
    game->shots[0].weapon = WEAPON_FIRESTAFF;
    CHECK(render_frame(game, &view));
    check_world_color(game, &view, dagger, 0.75f, front_shade(0xff2a7aff));
    game->weapon_count = 1;
    CHECK(render_frame(game, &view));
    CHECK(pixel(22, 500) != 0xff24201a);
    game->weapons[1] = (CombatWeaponSlot){.kind = WEAPON_REVOLVER};
    game->weapon_count = 2;
    CHECK(render_frame(game, &view));
    CHECK(pixel(22, 500) == 0xff24201a);
    desktop_end();
}

// Every enemy a full stage and its final swarm produce must have its art resident on that map.
static void check_spawned_kinds_are_resident(Combat *game, const CombatView *view)
{
    for (ProgressMap map = PROGRESS_MAP_FOREST; map <= PROGRESS_MAP_GRAVEYARD; ++map) {
        for (unsigned stage = 0; stage < (map == PROGRESS_MAP_GRAVEYARD ? 1u : 3u); ++stage) {
            combat_start_slice(game, 7 + stage, &COMBAT_FOX, map, 2);
            game->stage = stage;
            game->crypt.area = CRYPT_OUTDOOR;
            bool seen[COMBAT_ENEMY_KIND_COUNT] = {0};
            for (unsigned tick = 0; tick < 1500 * COMBAT_HZ; ++tick) {
                game->health = game->max_health;
                if (game->phase == COMBAT_UPGRADE || game->phase == COMBAT_SHRINE)
                    CHECK(combat_choose(game, 0));
                CHECK(game->phase == COMBAT_PLAY);
                combat_tick(game, (CombatInput){0});
                if (tick % COMBAT_HZ == 0)
                    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
                        if (game->enemies[i].hp) {
                            seen[game->enemies[i].kind] = true;
                            game->enemies[i].hp = 0;
                            --game->live;
                        }
            }
            CHECK(render_frame(game, view));
            unsigned kinds = 0;
            for (unsigned kind = 0; kind < COMBAT_ENEMY_KIND_COUNT; ++kind) {
                const char *slot = seen[kind] ? render_enemy_sprite(kind) : NULL;
                if (!slot)
                    continue;
                ++kinds;
                if (!render_sprite_resident(slot)) {
                    fprintf(stderr, "map %d stage %u spawns %s without its art\n", map, stage, slot);
                    exit(1);
                }
            }
            CHECK(kinds >= 2);
        }
    }
    render_end();
}

static void expect_resident(const char *label, const char *const *slots, bool resident)
{
    for (; *slots; ++slots)
        if (render_sprite_resident(*slots) != resident) {
            fprintf(stderr, "%s: %s should%s be resident\n", label, *slots, resident ? "" : " not");
            exit(1);
        }
}

#define RESIDENT(label, ...) expect_resident(label, (const char *const[]){__VA_ARGS__, NULL}, true)
#define ABSENT(label, ...) expect_resident(label, (const char *const[]){__VA_ARGS__, NULL}, false)

static void check_residency(const char *directory)
{
    CHECK(setenv("MEGABONK_ASSET_DIR", directory, 1) == 0);
    CHECK(desktop_init());
    CombatView view = {.screen = SCREEN_RUN};
    Combat *game = desktop_game();
    combat_start_slice(game, 42, &COMBAT_CL4NK, PROGRESS_MAP_FOREST, 2);
    CHECK(render_frame(game, &view));
    RESIDENT("forest", "character.cl4nk", "weapon.revolver", "enemy.normal", "enemy.boss", "enemy.ghost",
             "enemy.ghost_red", "enemy.slime", "enemy.bee", "enemy.boomer_spider", "enemy.golem", "enemy.goblin_tank",
             "enemy.miniboss_golem", "enemy.miniboss_pig", "enemy.ghoul", "enemy.skeleton", "enemy.skeleton_armored",
             "drop.xp", "projectile.dagger", "portal.normal", "portal.final", "deco.tree");
    ABSENT("forest", "character.fox", "character.sir_oofie", "character.tony", "weapon.sword", "weapon.firestaff",
           "enemy.mummy", "enemy.scorpion", "enemy.zombie", "enemy.skeleton_king", "enemy.ghostham");

    // Stage portals and the final arena stay on the map, so nothing is uploaded again.
    const unsigned forest_uploads = render_sprite_uploads();
    game->boss_spawned = game->boss_defeated = game->portal_open = true;
    game->player = game->spawner;
    CHECK(combat_exit(game) && game->stage == 1);
    CHECK(render_frame(game, &view));
    game->stage = 2;
    game->player = game->spawner;
    CHECK(combat_interact(game) && game->final_boss);
    CHECK(render_frame(game, &view));
    CHECK(render_sprite_uploads() == forest_uploads);

    combat_start_slice(game, 42, &COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    CHECK(render_frame(game, &view));
    RESIDENT("new character", "character.fox", "weapon.firestaff", "enemy.normal");
    ABSENT("new character", "character.cl4nk", "weapon.revolver");
    CHECK(render_sprite_uploads() == forest_uploads + 2);

    combat_start_slice(game, 42, &COMBAT_FOX, PROGRESS_MAP_DESERT, 0);
    CHECK(render_frame(game, &view));
    RESIDENT("desert", "enemy.mummy", "enemy.scorpion", "enemy.skeleton_king", "enemy.boss", "character.fox");
    ABSENT("desert", "enemy.normal", "enemy.zombie", "enemy.ghostham", "deco.tree");

    combat_start_slice(game, 42, &COMBAT_FOX, PROGRESS_MAP_GRAVEYARD, 0);
    CHECK(render_frame(game, &view));
    RESIDENT("graveyard", "enemy.zombie", "enemy.head", "enemy.skeleton", "enemy.ghoul", "enemy.skeleton_armored",
             "enemy.skeleton_king", "enemy.ghostham", "enemy.ghost", "enemy.boss");
    ABSENT("graveyard", "enemy.normal", "enemy.slime", "enemy.miniboss_pig", "enemy.mummy", "enemy.scorpion", "deco.tree");

    // The title draws the Forest arena behind its panel, with the starter's sprite.
    combat_start(game);
    view.screen = SCREEN_TITLE;
    CHECK(render_frame(game, &view));
    RESIDENT("title", "character.tony", "enemy.normal", "deco.tree");
    ABSENT("title", "character.fox", "weapon.firestaff", "enemy.zombie", "enemy.ghostham");
    render_end();
    CHECK(!render_sprite_resident("enemy.normal"));
    view.screen = SCREEN_RUN;
    check_spawned_kinds_are_resident(game, &view);
    desktop_end();
}

static unsigned free_enemy_slot(const Combat *game)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (!game->enemies[i].hp)
            return i;
    return 0;
}
#endif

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
    for (unsigned i = 0; i < game->weapon_count; ++i)
        game->weapons[i].cooldown = 0;
    for (unsigned remaining = COMBAT_HZ; remaining && !game->boss_defeated; --remaining)
        CHECK(desktop_step(view, 17000));
    CHECK(game->boss_defeated);
    // What the run had already killed can add up to a level by now.
    while (game->phase == COMBAT_UPGRADE)
        CHECK(combat_choose(game, 0));
}

#ifdef COMBAT_OFFLINE
static void quiet_run(CombatView *view, Combat *game)
{
    *view = (CombatView){.screen = SCREEN_RUN};
    combat_start_forest_as(game, 42, &COMBAT_CL4NK);
    memset(game->enemies, 0, sizeof game->enemies);
    game->boss_spawned = true;
    CHECK(desktop_step(view, 17000));
}

typedef float (*DesertShape)(float x, float z);

// Replaces the generated Desert terrain and stands the player at its center; world units.
static void shape_desert(Combat *game, DesertShape shape)
{
    DesertMap *map = &game->desert;
    for (int row = 0; row < DESERT_SIDE; ++row)
        for (int column = 0; column < DESERT_SIDE; ++column)
            map->height[column + row * DESERT_SIDE] =
                shape(desert_column_x(map, column), desert_row_z(map, row)) * COMBAT_PC_UNITS_PER_WORLD_UNIT;
    game->player = (CombatVec){0, 0};
    game->player_height = desert_surface(map, 0, 0);
}

static float level_ground(float x, float z)
{
    (void)x;
    (void)z;
    return 0;
}

static float hill_ahead(float x, float z)
{
    (void)x;
    return z < -12 && z > -30 ? 20 : 0;
}

static float wall_behind(float x, float z)
{
    (void)x;
    return z > 2 ? 12 : 0;
}

static void desert_run(CombatView *view, Combat *game, unsigned stage)
{
    *view = (CombatView){.screen = SCREEN_RUN};
    combat_start_slice(game, 42, &COMBAT_CL4NK, PROGRESS_MAP_DESERT, 2);
    game->stage = stage;
    desert_generate(&game->desert, 42, stage);
    memset(game->enemies, 0, sizeof game->enemies);
    game->boss_spawned = true;
}

static float sideways_pixels(const Combat *game, const CombatView *view)
{
    float x, y;
    const float head = game->player_height + CAMERA_HEAD_HEIGHT / CAMERA_PC_UNITS_PER_WORLD;
    CHECK(render_world_to_screen(game, view, game->player.x + 1, head, game->player.z, &x, &y));
    return x - CAMERA_WIDTH / 2.0f;
}

static void check_desert_draws_its_heightfield(void)
{
    CombatView view;
    Combat *game = desktop_game();
    desert_run(&view, game, 0);
    shape_desert(game, level_ground);
    CHECK(render_frame(game, &view));
    const unsigned sky = pixel(480, 100);
    for (view.yaw = 0; view.yaw < 360; view.yaw += 45) {
        CHECK(render_frame(game, &view));
        for (int x = 40; x < 960; x += 110)
            CHECK(pixel(x, 500) != sky && pixel(x, 400) != sky);
    }
    view.yaw = 0;
    CHECK(render_frame(game, &view));
    CHECK(pixel(480, 130) == sky);
    const float open = sideways_pixels(game, &view);
    shape_desert(game, hill_ahead);
    CHECK(render_frame(game, &view));
    CHECK(pixel(480, 130) != sky);

    // Terrain behind the player pulls the camera in front of it.
    shape_desert(game, wall_behind);
    CHECK(render_frame(game, &view));
    CHECK(sideways_pixels(game, &view) > open * 1.5f);
}

static float bumpy_ground(float x, float z)
{
    return 2 * sinf(x / 3) * cosf(z / 4);
}

static void check_desert_detail_levels_leave_no_seams(void)
{
    CombatView view;
    Combat *game = desktop_game();
    desert_run(&view, game, 0);
    shape_desert(game, level_ground);
    CHECK(render_frame(game, &view));
    const unsigned sky = pixel(480, 100);
    shape_desert(game, bumpy_ground);
    view.pitch_offset = 45;
    static uint32_t frame[544][960];
    for (view.yaw = 0; view.yaw < 360; view.yaw += 15) {
        CHECK(render_frame(game, &view));
        CHECK(SDL_RenderReadPixels(desktop_renderer, NULL, SDL_PIXELFORMAT_ABGR8888, frame, 960 * 4) == 0);
        // Below the HUD, a pitched camera sees only ground.
        for (int y = 70; y < 544; ++y)
            for (int x = 0; x < 960; ++x)
                CHECK(frame[y][x] != sky);
    }
}

static void check_desert_fits_the_vertex_budget_everywhere(void)
{
    CombatView view;
    Combat *game = desktop_game();
    for (unsigned stage = 0; stage < 3; ++stage) {
        desert_run(&view, game, stage);
        const float edge = desert_half_extent(&game->desert);
        for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
            game->enemies[i] = (CombatEnemy){{(float)(i % 16) - 8, (float)(i / 16) - 8}, 1, COMBAT_ENEMY_MUMMY};
        for (int column = -2; column <= 2; ++column)
            for (int row = -2; row <= 2; ++row) {
                game->player = (CombatVec){column * edge / 2, row * edge / 2};
                game->player_height = desert_surface(&game->desert, game->player.x, game->player.z);
                for (view.yaw = 0; view.yaw < 360; view.yaw += 45)
                    for (view.pitch_offset = -60; view.pitch_offset <= 60; view.pitch_offset += 60)
                        CHECK(render_frame(game, &view));
            }
    }
}

static void hold_steps(CombatView *view, SDL_Keycode code, unsigned steps, uint64_t elapsed)
{
    key(code, SDL_KEYDOWN);
    for (unsigned i = 0; i < steps; ++i)
        CHECK(desktop_step(view, elapsed));
    key(code, SDL_KEYUP);
    CHECK(desktop_step(view, 0));
}

static void check_look_stick_tilts_within_pc_limits(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    CHECK(view.pitch_offset == 0 && camera_pitch(view.pitch_offset) == CAMERA_PITCH_DEFAULT);
    hold_steps(&view, SDLK_UP, 3, 100000);
    CHECK(view.pitch_offset < -26.9f && view.pitch_offset > -27.1f);
    hold_steps(&view, SDLK_UP, 30, 100000);
    CHECK(camera_pitch(view.pitch_offset) == CAMERA_PITCH_MIN);
    hold_steps(&view, SDLK_DOWN, 60, 100000);
    CHECK(camera_pitch(view.pitch_offset) == CAMERA_PITCH_MAX);
    for (float pitch = -40; pitch <= 75; pitch += 23) {
        view.pitch_offset = pitch - CAMERA_PITCH_DEFAULT;
        float x, y;
        const float head = forest_surface(&game->forest, game->player.x, game->player.z) +
                           CAMERA_HEAD_HEIGHT / CAMERA_PC_UNITS_PER_WORLD;
        CHECK(render_frame(game, &view));
        CHECK(render_world_to_screen(game, &view, game->player.x, head, game->player.z, &x, &y));
        CHECK(fabsf(x - CAMERA_WIDTH / 2.0f) < 1 && fabsf(y - CAMERA_HEIGHT / 2.0f) < 1);
    }
    view.yaw = 0;
    hold_steps(&view, SDLK_RIGHT, 5, 100000);
    CHECK(view.yaw > 59.9f && view.yaw < 60.1f);
    hold_steps(&view, SDLK_q, 2, 100000);
    CHECK(view.yaw > 35.9f && view.yaw < 36.1f);
}

static void check_run_start_resets_the_camera(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    hold_steps(&view, SDLK_UP, 5, 100000);
    hold_steps(&view, SDLK_RIGHT, 5, 100000);
    CHECK(view.pitch_offset != 0 && view.yaw != 0);
    combat_start_forest_as(game, 43, &COMBAT_CL4NK);
    CHECK(desktop_step(&view, 17000));
    CHECK(view.pitch_offset == 0 && view.yaw == 0);
}

static void check_aim_follows_the_move_direction(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    hold_steps(&view, SDLK_d, 2, 17000);
    CHECK(game->aim.x == 1 && game->aim.z == 0);
    hold_steps(&view, SDLK_UP, 2, 17000);
    CHECK(game->aim.x == 1 && game->aim.z == 0);
    hold_steps(&view, SDLK_LEFT, 2, 17000);
    CHECK(game->aim.x == 1 && game->aim.z == 0);
    view.yaw = 0;
    hold_steps(&view, SDLK_w, 2, 17000);
    CHECK(game->aim.x == 0 && game->aim.z == -1);
}

static float player_ground(const Combat *game)
{
    return forest_surface(&game->forest, game->player.x, game->player.z);
}

static void check_cross_jumps_once_during_play(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    CHECK(game->player_height == player_ground(game));
    tap(&view, SDLK_RETURN);
    CHECK(game->player_height > player_ground(game));
    for (unsigned i = 0; i < 60 && game->player_height > player_ground(game); ++i)
        CHECK(desktop_step(&view, 50000));
    CHECK(game->player_height == player_ground(game) && game->player_velocity == 0);
}

static void check_held_stick_walks_off_a_ledge_and_lands_below(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    for (int cell = 0; cell < FOREST_CELLS; ++cell)
        game->forest.tiles[cell] = (ForestTile){0};
    const int cell = 7 * FOREST_SIDE + 7;
    game->forest.tiles[cell].height = 1;
    game->player = (CombatVec){forest_center_x(cell) + 3.5f, forest_center_z(cell)};
    game->player_height = player_ground(game);
    CHECK(game->player_height == FOREST_TILE_RISE);
    hold_steps(&view, SDLK_d, 120, 17000);
    CHECK(forest_cell(game->player.x, game->player.z) > cell);
    CHECK(game->player_height == 0 && game->player_velocity == 0);
}

static void check_run_start_press_does_not_jump(void)
{
    CombatView view = {0};
    Combat *game = desktop_game();
    combat_view_load_progress(&view);
    for (unsigned i = 0; i < 6 && view.screen != SCREEN_RUN; ++i)
        tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN);
    CHECK(desktop_step(&view, 50000));
    CHECK(game->player_height == player_ground(game) && game->player_velocity == 0);
}

static void camera_run(bool tilt, Combat *out)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    game->enemies[0] = (CombatEnemy){{game->player.x + 3, game->player.z}, 5, COMBAT_ENEMY_NORMAL};
    game->live = 1;
    key(SDLK_d, SDL_KEYDOWN);
    if (tilt)
        key(SDLK_UP, SDL_KEYDOWN);
    for (unsigned i = 0; i < 20; ++i)
        CHECK(desktop_step(&view, 50000));
    key(SDLK_d, SDL_KEYUP);
    key(SDLK_UP, SDL_KEYUP);
    CHECK(desktop_step(&view, 0));
    CHECK(!tilt || view.pitch_offset < 0);
    *out = *game;
}

static void check_tilt_never_changes_the_simulation(void)
{
    static Combat plain, tilted;
    camera_run(false, &plain);
    camera_run(true, &tilted);
    CHECK(plain.ticks == tilted.ticks && plain.run_ticks == tilted.run_ticks);
    CHECK(plain.player.x == tilted.player.x && plain.player.z == tilted.player.z);
    CHECK(plain.aim.x == tilted.aim.x && plain.aim.z == tilted.aim.z);
    CHECK(plain.live == tilted.live && plain.health == tilted.health && plain.xp == tilted.xp);
    CHECK(plain.spawner.x == tilted.spawner.x && plain.spawner.z == tilted.spawner.z);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        CHECK(plain.enemies[i].hp == tilted.enemies[i].hp && plain.enemies[i].position.x == tilted.enemies[i].position.x &&
              plain.enemies[i].position.z == tilted.enemies[i].position.z);
}

static void store_flags(const char *save, uint32_t flags)
{
    ForestProgress progress = {.runs = 1, .best_level = 1, .flags = flags};
    CHECK(forest_progress_store_offline(save, &progress));
}

// Lets the next touching enemy hit.
static void open_contact(Combat *game)
{
    game->hit_cooldown = 0;
#ifdef COMBAT_OFFLINE
    game->contact_block = 0;
    memset(game->contact_ready, 0, sizeof game->contact_ready);
#endif
}

static void lose_run(CombatView *view, Combat *game)
{
    game->health = 1;
    game->shield = 0;
#ifdef COMBAT_OFFLINE
    game->max_shield = 0; // a recharging sliver of shield would take the whole hit
#endif
    open_contact(game);
    game->enemies[free_enemy_slot(game)] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_MUMMY};
    step_into_hit(view, game, 17000);
    CHECK(game->phase == COMBAT_DEFEAT);
}

static bool saved_clank_quest(const char *save)
{
    ForestProgress progress = {0};
    CHECK(forest_progress_load(save, &progress));
    return (progress.unlocks & UNLOCK_CL4NK_QUEST) != 0;
}

static float saved_stat(const char *save, const char *name)
{
    ForestProgress progress = {0};
    CHECK(forest_progress_load(save, &progress));
    return forest_progress_stat(&progress, name);
}

static void quit_run(CombatView *view)
{
    tap(view, SDLK_ESCAPE);
    tap(view, SDLK_DOWN);
    tap(view, SDLK_RETURN);
    CHECK(view->screen == SCREEN_TITLE && !view->paused);
}

static void fail_saves(CombatView *view, SDL_Keycode code)
{
    char home[256];
    snprintf(home, sizeof home, "%s", getenv("HOME"));
    CHECK(setenv("HOME", "no-such-home", 1) == 0);
    tap(view, code);
    CHECK(setenv("HOME", home, 1) == 0);
    CHECK(view->save_failed);
}

// Whether anything is drawn over the panel in a rectangle.
static bool lettered(int left, int top, int right, int bottom)
{
    const unsigned background = pixel(48, 500);
    for (int y = top; y < bottom; ++y)
        for (int x = left; x < right; ++x)
            if (pixel(x, y) != background)
                return true;
    return false;
}

// Claims every completed quest from the title, then buys CL4NK.
static void claim_quests_and_buy_clank(CombatView *view)
{
    tap(view, SDLK_b);
    CHECK(view->screen == SCREEN_QUESTS && view->list_row == 0);
    CHECK(lettered(72, 464, 400, 482));
    tap(view, SDLK_UP);
    CHECK(view->list_row == 0);
    tap(view, SDLK_DOWN);
    CHECK(view->list_row == 1);
    tap(view, SDLK_UP);
    tap(view, SDLK_RIGHT);
    CHECK(view->list_row > 1);
    for (unsigned i = 0; i < 20; ++i)
        tap(view, SDLK_RIGHT);
    CHECK(view->list_row == quest_count() - 1);
    for (unsigned i = 0; i < 20; ++i)
        tap(view, SDLK_LEFT);
    CHECK(view->list_row == 0);

    unsigned silver = view->progress.silver;
    CHECK(quest_row(&view->progress, 0).state == QUEST_CLAIMABLE);
    fail_saves(view, SDLK_RETURN);
    CHECK(view->progress.silver == silver && quest_row(&view->progress, 0).state == QUEST_CLAIMABLE);
    while (quest_row(&view->progress, 0).state == QUEST_CLAIMABLE) {
        silver += quest_row(&view->progress, 0).silver;
        tap(view, SDLK_RETURN);
        CHECK(view->progress.silver == silver && !view->save_failed);
    }
    CHECK(view->progress.unlocks & UNLOCK_CL4NK_CLAIMED);
    tap(view, SDLK_RETURN);
    CHECK(view->progress.silver == silver);
    tap(view, SDLK_BACKSPACE);
    CHECK(view->screen == SCREEN_TITLE);

    tap(view, SDLK_e);
    CHECK(view->screen == SCREEN_UNLOCKS && view->unlock_tab == UNLOCK_TAB_CHARACTERS && view->list_row == 0);
    tap(view, SDLK_RETURN);
    CHECK(view->progress.silver == silver);
    tap(view, SDLK_LEFT);
    CHECK(view->unlock_tab == UNLOCK_TAB_CHARACTERS);
    tap(view, SDLK_DOWN);
    tap(view, SDLK_RIGHT);
    CHECK(view->unlock_tab == UNLOCK_TAB_WEAPONS && view->list_row == 0);
    tap(view, SDLK_RIGHT);
    CHECK(view->unlock_tab == UNLOCK_TAB_TOMES);
    // Fourteen tomes and the footer fit in the frame.
    CHECK(lettered(72, 406, 300, 421) && lettered(72, 464, 400, 482));
    // The list turns the page, so the cursor bar of the last tome stays on the panel.
    const unsigned bar = pixel(57, 135);
    for (unsigned i = 0; i < unlock_count(UNLOCK_TAB_TOMES); ++i)
        tap(view, SDLK_DOWN);
    const unsigned last = unlock_count(UNLOCK_TAB_TOMES) - 1;
    CHECK(view->list_row == last && pixel(57, 135 + (int)(last % UNLOCK_PAGE_ROWS) * 21) == bar);
    tap(view, SDLK_LEFT);
    tap(view, SDLK_LEFT);
    for (unsigned i = 0; i < 4; ++i)
        tap(view, SDLK_DOWN);
    CHECK(view->list_row == 2);
    const UnlockRow clank = unlock_row(&view->progress, UNLOCK_TAB_CHARACTERS, 2);
    CHECK(clank.state == CONTENT_BUYABLE && clank.price == 14 && silver >= clank.price);
    fail_saves(view, SDLK_RETURN);
    CHECK(view->progress.silver == silver && !(view->progress.unlocks & UNLOCK_CL4NK_OWNED));
    tap(view, SDLK_RETURN);
    CHECK(view->progress.silver == silver - clank.price && (view->progress.unlocks & UNLOCK_CL4NK_OWNED));
    tap(view, SDLK_RETURN);
    CHECK(view->progress.silver == silver - clank.price);
    tap(view, SDLK_ESCAPE);
    CHECK(view->screen == SCREEN_TITLE);
}

// Presses a key in a frame too short to reach a tick.
static void press_between_ticks(CombatView *view, SDL_Keycode code)
{
    key(code, SDL_KEYDOWN);
    CHECK(desktop_step(view, 0));
    key(code, SDL_KEYUP);
    CHECK(desktop_step(view, 0));
}

static void check_pause_stops_the_run_until_resume(void)
{
    static Combat frozen;
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    game->enemies[0] = (CombatEnemy){{game->player.x + 6, game->player.z}, 5, COMBAT_ENEMY_NORMAL};
    game->live = 1;
    press_between_ticks(&view, SDLK_ESCAPE);
    CHECK(view.paused && view.screen == SCREEN_RUN && view.pause_choice == 0 && game->forest_active);
    frozen = *game;
    for (unsigned i = 0; i < 30; ++i)
        CHECK(desktop_step(&view, 100000));
    hold_steps(&view, SDLK_d, 10, 100000);
    hold_steps(&view, SDLK_RIGHT, 5, 100000);
    hold_steps(&view, SDLK_UP, 5, 100000);
    hold_steps(&view, SDLK_q, 5, 100000);
    tap(&view, SDLK_e);
    tap(&view, SDLK_b);
    CHECK(view.paused && view.yaw == 0 && view.pitch_offset == 0);
    CHECK(memcmp(&frozen, game, sizeof frozen) == 0);
    tap(&view, SDLK_ESCAPE);
    CHECK(!view.paused && view.screen == SCREEN_RUN);
    CHECK(desktop_step(&view, 17000));
    CHECK(game->ticks > frozen.ticks);
}

static void check_pause_panel_buttons(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    tap(&view, SDLK_ESCAPE);
    tap(&view, SDLK_DOWN);
    CHECK(view.pause_choice == 1);
    tap(&view, SDLK_UP);
    CHECK(view.pause_choice == 0);
    tap(&view, SDLK_RETURN);
    CHECK(!view.paused && view.screen == SCREEN_RUN);
    tap(&view, SDLK_ESCAPE);
    tap(&view, SDLK_DOWN);
    tap(&view, SDLK_BACKSPACE);
    CHECK(!view.paused && view.screen == SCREEN_RUN);
    tap(&view, SDLK_ESCAPE);
    CHECK(view.paused && view.pause_choice == 0);
}

static void check_pause_keeps_the_partial_tick(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    // A frame off the run screen empties the accumulator.
    view.screen = SCREEN_TITLE;
    CHECK(desktop_step(&view, 0));
    view.screen = SCREEN_RUN;
    const unsigned before = game->ticks;
    CHECK(desktop_step(&view, 10000));
    press_between_ticks(&view, SDLK_ESCAPE);
    CHECK(desktop_step(&view, 100000));
    press_between_ticks(&view, SDLK_ESCAPE);
    CHECK(game->ticks == before);
    CHECK(desktop_step(&view, 10000));
    CHECK(game->ticks == before + 1);
}

static void check_panel_presses_do_not_reach_the_run(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    // A jump buffered before the pause is dropped, and the Cross that resumes is not a jump.
    press_between_ticks(&view, SDLK_RETURN);
    press_between_ticks(&view, SDLK_ESCAPE);
    press_between_ticks(&view, SDLK_RETURN);
    CHECK(!view.paused);
    CHECK(desktop_step(&view, 50000));
    CHECK(game->player_height == player_ground(game) && game->player_velocity == 0);
    key(SDLK_ESCAPE, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 0));
    key(SDLK_ESCAPE, SDL_KEYUP);
    key(SDLK_RETURN, SDL_KEYDOWN);
    CHECK(desktop_step(&view, 17000));
    CHECK(desktop_step(&view, 50000));
    key(SDLK_RETURN, SDL_KEYUP);
    CHECK(desktop_step(&view, 50000));
    CHECK(!view.paused && game->player_height == player_ground(game) && game->player_velocity == 0);
    tap(&view, SDLK_RETURN);
    CHECK(game->player_height > player_ground(game));
}

// Seed 400931 opens with a defense roll of 0.004, under the 0.0099 base evasion.
static void check_forced_defeat_survives_an_evasion_roll(void)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    game->defense_rng.state = UINT32_C(400931) ^ 0x5bd1e995u;
    UpgradeRng next = game->defense_rng;
    CHECK(upgrades_rng_unit(&next) <= upgrades_stat(&game->upgrades, game->character, STAT_EVASION));
    lose_run(&view, game);
}

static void check_start_is_ignored_over_menus_and_leaves_end_screens(void)
{
    const CombatPhase menus[] = {COMBAT_UPGRADE, COMBAT_CHEST, COMBAT_SHRINE};
    CombatView view;
    Combat *game = desktop_game();
    for (unsigned i = 0; i < SDL_arraysize(menus); ++i) {
        quiet_run(&view, game);
        game->phase = menus[i];
        tap(&view, SDLK_ESCAPE);
        CHECK(!view.paused && view.screen == SCREEN_RUN && game->phase == menus[i]);
    }
    quiet_run(&view, game);
    lose_run(&view, game);
    tap(&view, SDLK_ESCAPE);
    CHECK(!view.paused && view.screen == SCREEN_TITLE);
}

#ifdef COMBAT_HARNESS
static void check_harness_load_leaves_the_pause(const char *home)
{
    char root[160], command[224];
    snprintf(root, sizeof root, "%s/harness", home);
    CHECK(setenv("COMBAT_HARNESS_DIR", root, 1) == 0);
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    // The harness opens its folders on the first poll, which comes within its polling interval.
    for (unsigned i = 0; i < 30; ++i)
        CHECK(desktop_step(&view, 0));
    tap(&view, SDLK_ESCAPE);
    CHECK(view.paused);
    snprintf(command, sizeof command, "%s/commands/load.json", root);
    FILE *file = fopen(command, "w");
    CHECK(file && fputs("{\"command\":\"load-level\"}", file) >= 0 && fclose(file) == 0);
    for (unsigned i = 0; i < 30 && view.paused; ++i)
        CHECK(desktop_step(&view, 0));
    CHECK(!view.paused && view.screen == SCREEN_RUN);
    CHECK(unsetenv("COMBAT_HARNESS_DIR") == 0);
}

// Plays a seeded run through the frame loop to a tick count before its first level-up and returns the frames it took.
static unsigned scaled_run(unsigned timescale, unsigned ticks, Combat *out)
{
    CombatView view;
    Combat *game = desktop_game();
    quiet_run(&view, game);
    combat_start_slice(game, 495261, COMBAT_CHARACTERS[COMBAT_CHARACTER_OOFIE], PROGRESS_MAP_FOREST, 0);
    game->harness.invulnerable = true;
    game->harness.timescale = timescale;
    unsigned frames = 0;
    for (; game->ticks < ticks; ++frames) {
        CHECK(game->phase == COMBAT_PLAY && frames <= ticks);
        CHECK(desktop_step(&view, 50000));
    }
    CHECK(game->ticks == ticks);
    *out = *game;
    out->harness.timescale = 0;
    return frames;
}

static void check_timescale_speeds_up_the_frame_loop_only(void)
{
    static Combat plain, fast;
    CHECK(scaled_run(0, 180, &plain) == 60);
    CHECK(scaled_run(10, 180, &fast) == 6);
    CHECK(!memcmp(&plain, &fast, sizeof plain));
}
#endif

// Quit keeps what the stock game keeps on leaving a run: silver, counters and quests, but no run record.
static void check_quit_banks_the_run_once_and_records_no_run(const char *save, Combat *game)
{
    ForestProgress seed = {.runs = 3, .clears = 1, .kills = 40, .best_level = 5, .silver = 7};
    CHECK(forest_progress_store_offline(save, &seed));
    CombatView view = {0};
    combat_view_load_progress(&view);
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->tier == 0);
    game->silver = 5;
    game->kills = 9;
    game->level = 12;
    game->boss_defeated = true;
    game->run_stats[RUN_STAT_CHESTS_BOUGHT] = 3;
    tap(&view, SDLK_ESCAPE);
    ForestProgress paused = {0};
    CHECK(forest_progress_load(save, &paused));
    CHECK(paused.silver == 7 && saved_stat(save, "chestsBought") == 3);
    tap(&view, SDLK_ESCAPE);
    game->run_stats[RUN_STAT_CHESTS_BOUGHT] = 2;
    quit_run(&view);
    CombatView reloaded = {0};
    combat_view_load_progress(&reloaded);
    CHECK(reloaded.progress.silver == 12 && saved_stat(save, "chestsBought") == 5);
    CHECK(reloaded.progress.runs == 3 && reloaded.progress.clears == 1 && reloaded.progress.kills == 40 &&
          reloaded.progress.best_level == 5 && reloaded.progress.flags == 0);
    CHECK(saved_stat(save, "runs") == 0);
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_ESCAPE);
    CHECK(view.screen == SCREEN_TITLE && view.progress.silver == 12);
    CHECK(forest_progress_load(save, &paused));
    CHECK(paused.silver == 12);

    // A run that is paused and resumed still records and banks once when it ends.
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_RETURN);
    game->silver = 4;
    tap(&view, SDLK_ESCAPE);
    tap(&view, SDLK_ESCAPE);
    lose_run(&view, game);
    tap(&view, SDLK_ESCAPE);
    CHECK(forest_progress_load(save, &paused));
    CHECK(paused.silver == 16 && paused.runs == 4 && saved_stat(save, "runs") == 1);
}

static unsigned shop_level(const CombatView *view, ShopEntry entry)
{
    return shop_row(&view->progress, entry).level;
}

static void idle_frames(CombatView *view, unsigned frames)
{
    for (unsigned i = 0; i < frames; ++i)
        CHECK(desktop_step(view, 100000));
}

static void check_shop_buys_refunds_and_feeds_the_run(const char *save, Combat *game)
{
    ForestProgress seed = {.runs = 3, .clears = 1, .best_level = 5, .silver = 100};
    CHECK(forest_progress_set_value(&seed, PROGRESS_QUEST, "a_refresh", PROGRESS_QUEST_DONE));
    CHECK(forest_progress_store_offline(save, &seed));
    CombatView view = {0};
    combat_view_load_progress(&view);
    tap(&view, SDLK_e);
    for (unsigned i = 0; i < 5; ++i)
        tap(&view, SDLK_RIGHT);
    CHECK(view.screen == SCREEN_UNLOCKS && view.unlock_tab == SHOP_TAB && view.list_row == 0);
    // Silver Gain sells and never refunds.
    tap(&view, SDLK_RETURN);
    CHECK(view.progress.silver == 95 && shop_level(&view, SHOP_SILVER) == 1);
    tap(&view, SDLK_b);
    CHECK(view.progress.silver == 95 && shop_level(&view, SHOP_SILVER) == 1);
    tap(&view, SDLK_DOWN);
    fail_saves(&view, SDLK_RETURN);
    CHECK(view.progress.silver == 95 && !shop_level(&view, SHOP_REFRESH));
    tap(&view, SDLK_RETURN);
    CHECK(view.progress.silver == 87 && shop_level(&view, SHOP_REFRESH) == 1);
    fail_saves(&view, SDLK_b);
    CHECK(view.progress.silver == 87 && shop_level(&view, SHOP_REFRESH) == 1);
    tap(&view, SDLK_b);
    CHECK(view.progress.silver == 95 && !shop_level(&view, SHOP_REFRESH));
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_DOWN);
    tap(&view, SDLK_RETURN);
    CHECK(view.progress.silver == 87 && !shop_level(&view, SHOP_SKIP));
    for (unsigned i = 0; i < 10; ++i)
        tap(&view, SDLK_DOWN);
    CHECK(view.list_row == SHOP_ENTRY_COUNT - 1);
    // The last entry, its detail lines and the footer all fit in the frame.
    CHECK(lettered(72, 372, 300, 390) && lettered(72, 432, 600, 452) && lettered(72, 464, 400, 482));
    tap(&view, SDLK_LEFT);
    CHECK(view.unlock_tab == UNLOCK_TAB_TOMES && view.list_row == 0);
    tap(&view, SDLK_BACKSPACE);

    CombatView reloaded = {0};
    combat_view_load_progress(&reloaded);
    CHECK(reloaded.progress.silver == 87 && shop_level(&reloaded, SHOP_SILVER) == 1 &&
          shop_level(&reloaded, SHOP_REFRESH) == 1);
    tap(&reloaded, SDLK_RETURN);
    tap(&reloaded, SDLK_RETURN);
    CHECK(reloaded.screen == SCREEN_RUN && game->upgrades.tome_slots == 2);
    CHECK(fabsf(game->upgrades.silver_addition - 0.025f) < 1e-6f);
    CHECK(game->refreshes == 1 && game->skips == 0 && game->banishes == 0);
    CHECK(game->next_silver_tick == 0);

    // The wait for the next silver outlives the run; menus count it down and a paused run does not.
    game->next_silver_tick = game->run_ticks + 20 * COMBAT_HZ;
    tap(&reloaded, SDLK_ESCAPE);
    idle_frames(&reloaded, 50);
    tap(&reloaded, SDLK_DOWN);
    tap(&reloaded, SDLK_RETURN);
    CHECK(reloaded.screen == SCREEN_TITLE);
    CHECK(fabsf(reloaded.silver_wait - 20) < 0.2f);
    idle_frames(&reloaded, 50);
    CHECK(fabsf(reloaded.silver_wait - 15) < 0.2f);
    tap(&reloaded, SDLK_RETURN);
    tap(&reloaded, SDLK_RETURN);
    CHECK(reloaded.screen == SCREEN_RUN && fabsf((float)game->next_silver_tick - 15 * COMBAT_HZ) < 12);
    lose_run(&reloaded, game);
    CHECK(reloaded.silver_wait > 14 && reloaded.silver_wait < 15);
    tap(&reloaded, SDLK_ESCAPE);
    idle_frames(&reloaded, 200);
    CHECK(reloaded.silver_wait == 0);
}

static void open_level_up(CombatView *view, Combat *game)
{
    game->xp = (int)combat_xp_to_next(game);
    combat_collect_all_xp(game);
    CHECK(game->phase == COMBAT_UPGRADE && view->choice == 0 && !view->banishing);
    CHECK(desktop_step(view, 0));
}

// Down walks past the offers onto the reroll, skip and banish row.
static void choose_action(CombatView *view, const Combat *game, LevelupAction action)
{
    for (unsigned i = view->choice; i < game->offer_count; ++i)
        tap(view, SDLK_DOWN);
    CHECK(view->choice >= game->offer_count);
    for (unsigned i = 0; i < LEVELUP_ACTIONS; ++i)
        tap(view, SDLK_LEFT);
    for (unsigned i = 0; i < LEVELUP_ACTIONS && view->choice != game->offer_count + action; ++i)
        tap(view, SDLK_RIGHT);
    CHECK(view->choice == game->offer_count + action);
}

static unsigned offer_with_level(const Combat *game, bool owned)
{
    for (unsigned i = 0; i < game->offer_count; ++i)
        if (!game->upgrades.level[game->offers[i].id] != owned)
            return i;
    return game->offer_count;
}

static void check_level_up_actions_on_the_controller(const char *save, Combat *game)
{
    ForestProgress seed = {.runs = 3, .clears = 1, .best_level = 5};
    CHECK(forest_progress_set_value(&seed, PROGRESS_SHOP, "Refresh", 2));
    CHECK(forest_progress_set_value(&seed, PROGRESS_SHOP, "Banish", 1));
    CHECK(forest_progress_store_offline(save, &seed));
    CombatView view = {0};
    combat_view_load_progress(&view);
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->refreshes == 2 && game->skips == 0 && game->banishes == 1);
    memset(game->enemies, 0, sizeof game->enemies);
    game->boss_spawned = true;

    // With no skip this run the row holds reroll and banish only.
    open_level_up(&view, game);
    for (unsigned i = 0; i < game->offer_count; ++i)
        tap(&view, SDLK_DOWN);
    CHECK(view.choice == game->offer_count + ACTION_REROLL);
    tap(&view, SDLK_RIGHT);
    CHECK(view.choice == game->offer_count + ACTION_BANISH);
    tap(&view, SDLK_RIGHT);
    CHECK(view.choice == game->offer_count + ACTION_BANISH);
    tap(&view, SDLK_LEFT);
    CHECK(view.choice == game->offer_count + ACTION_REROLL);
    tap(&view, SDLK_UP);
    CHECK(view.choice == game->offer_count - 1);

    const unsigned level = game->level;
    choose_action(&view, game, ACTION_REROLL);
    tap(&view, SDLK_RETURN);
    CHECK(game->phase == COMBAT_UPGRADE && game->refreshes == 1 && game->level == level);
    CHECK(view.choice == game->offer_count + ACTION_REROLL);
    // The second reroll needs 5 gold.
    game->gold = 0;
    tap(&view, SDLK_RETURN);
    CHECK(game->refreshes == 1 && game->actions_used[ACTION_REROLL] == 1);
    game->gold = 5;
    tap(&view, SDLK_RETURN);
    CHECK(game->refreshes == 0 && game->gold == 0);
    tap(&view, SDLK_RETURN);
    CHECK(game->phase == COMBAT_UPGRADE && game->actions_used[ACTION_REROLL] == 2);

    choose_action(&view, game, ACTION_BANISH);
    tap(&view, SDLK_RETURN);
    CHECK(view.banishing && view.choice == 0 && game->banishes == 1);
    // The cursor stays on the offers while banishing, and Circle leaves the mode unspent.
    for (unsigned i = 0; i < UPGRADE_OFFERS + 1; ++i)
        tap(&view, SDLK_DOWN);
    CHECK(view.choice == game->offer_count - 1);
    tap(&view, SDLK_BACKSPACE);
    CHECK(!view.banishing && game->banishes == 1 && game->phase == COMBAT_UPGRADE && view.screen == SCREEN_RUN);

    const unsigned owned = offer_with_level(game, true);
    if (owned < game->offer_count) {
        choose_action(&view, game, ACTION_BANISH);
        tap(&view, SDLK_RETURN);
        for (unsigned i = 0; i < owned; ++i)
            tap(&view, SDLK_DOWN);
        tap(&view, SDLK_RETURN);
        CHECK(view.banish_refused && !view.banishing && game->banishes == 1 && game->phase == COMBAT_UPGRADE);
    }

    const unsigned target = offer_with_level(game, false);
    CHECK(target < game->offer_count);
    const UpgradeId banished = game->offers[target].id;
    choose_action(&view, game, ACTION_BANISH);
    tap(&view, SDLK_RETURN);
    CHECK(!view.banish_refused);
    for (unsigned i = 0; i < target; ++i)
        tap(&view, SDLK_DOWN);
    tap(&view, SDLK_RETURN);
    CHECK(game->phase == COMBAT_PLAY && game->banishes == 0 && game->level == level + 1);
    CHECK(game->upgrades.locked & (UINT32_C(1) << banished) && !game->upgrades.level[banished]);
    CHECK(!view.banishing && view.choice == 0);

    // A run quit from a banish mode leaves nothing behind for the next.
    game->skips = 1;
    open_level_up(&view, game);
    choose_action(&view, game, ACTION_SKIP);
    tap(&view, SDLK_RETURN);
    CHECK(game->phase == COMBAT_PLAY && game->skips == 0 && game->level == level + 2 && view.choice == 0);
    game->health = 0;
    game->phase = COMBAT_DEFEAT;
    tap(&view, SDLK_RETURN);
    CHECK(game->phase == COMBAT_PLAY && game->refreshes == 2 && game->banishes == 1);
    CHECK(!game->actions_used[ACTION_REROLL] && !(game->upgrades.locked & (UINT32_C(1) << banished)));
}

// A completion is written when a menu opens or the run is paused, not on the frame that earned it.
static void check_quest_save_points(const char *save, Combat *game)
{
    for (unsigned quit = 0; quit < 2; ++quit) {
        store_flags(save, 0);
        CombatView view = {0};
        combat_view_load_progress(&view);
        tap(&view, SDLK_RETURN);
        tap(&view, SDLK_RETURN);
        CHECK(view.screen == SCREEN_RUN && game->map == PROGRESS_MAP_FOREST && game->stage == 0);
        game->quest_events = QUEST_EVENT_STAGE_BOSS;
        game->run_stats[RUN_STAT_CHESTS_BOUGHT] = 3;
        CHECK(desktop_step(&view, 17000));
        CHECK(game->phase == COMBAT_PLAY && (view.progress.unlocks & UNLOCK_CL4NK_QUEST));
        CHECK(!saved_clank_quest(save));
        if (quit) {
            tap(&view, SDLK_ESCAPE);
            CHECK(view.paused && saved_clank_quest(save));
            tap(&view, SDLK_DOWN);
            tap(&view, SDLK_RETURN);
        } else {
            game->xp = 1000;
            game->drops[0] = (CombatDrop){.position = game->player, .active = true};
            CHECK(desktop_step(&view, 17000));
            CHECK(game->phase == COMBAT_UPGRADE);
        }
        CHECK(saved_clank_quest(save) && !view.progress_dirty);
        CHECK(saved_stat(save, "chestsBought") == 3 && saved_stat(save, "runs") == 0);
    }
    store_flags(save, 0);
    CombatView view = {0};
    combat_view_load_progress(&view);
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_RETURN);
    lose_run(&view, game);
    CHECK(saved_stat(save, "runs") == 1);
}

static void check_desert_route(const char *save, Combat *game)
{
    store_flags(save, 0);
    CombatView locked = {0};
    combat_view_load_progress(&locked);
    tap(&locked, SDLK_RETURN);
    CHECK(locked.map == PROGRESS_MAP_FOREST);
    tap(&locked, SDLK_r);
    CHECK(locked.map == PROGRESS_MAP_DESERT);
#ifdef COMBAT_HARNESS
    tap(&locked, SDLK_r);
    CHECK(locked.map == PROGRESS_MAP_GRAVEYARD);
    tap(&locked, SDLK_RETURN);
    CHECK(locked.screen == SCREEN_RUN && game->map == PROGRESS_MAP_GRAVEYARD);
    quit_run(&locked);
    tap(&locked, SDLK_RETURN);
    tap(&locked, SDLK_DOWN);
    tap(&locked, SDLK_DOWN);
    tap(&locked, SDLK_q);
    CHECK(locked.map == PROGRESS_MAP_DESERT);
    tap(&locked, SDLK_RETURN);
    CHECK(locked.screen == SCREEN_RUN && game->map == PROGRESS_MAP_DESERT && game->tier == 2);
    quit_run(&locked);
#else
    tap(&locked, SDLK_RETURN);
    CHECK(locked.screen == SCREEN_CHARACTER);
    tap(&locked, SDLK_r);
    CHECK(locked.map == PROGRESS_MAP_GRAVEYARD);
    tap(&locked, SDLK_RETURN);
    CHECK(locked.screen == SCREEN_CHARACTER);
    tap(&locked, SDLK_r);
    CHECK(locked.map == PROGRESS_MAP_GRAVEYARD);
    tap(&locked, SDLK_q);
    CHECK(locked.map == PROGRESS_MAP_DESERT);
    tap(&locked, SDLK_q);
    CHECK(locked.map == PROGRESS_MAP_FOREST);
    tap(&locked, SDLK_q);
    CHECK(locked.map == PROGRESS_MAP_FOREST);
#endif

    store_flags(save, UNLOCK_DESERT);
    CombatView view = {0};
    combat_view_load_progress(&view);
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_r);
    tap(&view, SDLK_DOWN);
    CHECK(view.tier == 1);
#ifndef COMBAT_HARNESS
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_CHARACTER);
#endif
    tap(&view, SDLK_UP);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->map == PROGRESS_MAP_DESERT && game->tier == 0 && game->stage == 0);

    game->quest_events = QUEST_EVENT_GRAVE_BOSS;
    CHECK(desktop_step(&view, 17000));
    CHECK(!(view.progress.unlocks & UNLOCK_GRAVEYARD));
    lose_run(&view, game);
    CHECK(!view.progress.flags && view.progress.unlocks == UNLOCK_DESERT);
    tap(&view, SDLK_RETURN);
    CHECK(game->map == PROGRESS_MAP_DESERT && game->tier == 0);
    game->player = game->spawner;
    tap(&view, SDLK_e);
    CHECK(game->boss_spawned);
    defeat_boss(&view, game);
    CHECK(!(view.progress.unlocks & UNLOCK_CL4NK_QUEST));
    lose_run(&view, game);
    CHECK((view.progress.flags & DESERT_TIER_1_CLEAR) && !(view.progress.flags & FOREST_TIER_1_CLEAR));
    CombatView cleared = {0};
    combat_view_load_progress(&cleared);
    CHECK(cleared.progress.flags == DESERT_TIER_1_CLEAR && cleared.progress.unlocks == UNLOCK_DESERT);

    tap(&cleared, SDLK_RETURN);
    tap(&cleared, SDLK_r);
    tap(&cleared, SDLK_DOWN);
    tap(&cleared, SDLK_RETURN);
    CHECK(cleared.screen == SCREEN_RUN && game->map == PROGRESS_MAP_DESERT && game->tier == 1);
    game->quest_events = QUEST_EVENT_GRAVE_BOSS;
    CHECK(desktop_step(&cleared, 17000));
    CHECK(cleared.progress.unlocks & UNLOCK_GRAVEYARD);
    lose_run(&cleared, game);
    CombatView quest = {0};
    combat_view_load_progress(&quest);
    CHECK(quest.progress.unlocks & UNLOCK_GRAVEYARD);
}

static const CombatEnemyKind coffin_kinds[] = {
    COMBAT_ENEMY_GHOST, COMBAT_ENEMY_GREATER_GHOST, COMBAT_ENEMY_GHOST_PURPLE, COMBAT_ENEMY_GHOST_RED,
};

static void defeat_encounter_enemy(CombatView *view, Combat *game, CombatEnemyKind kind)
{
    CHECK(game->fight_active && game->enemies[game->fight_slot].kind == kind);
    const unsigned slot = game->fight_slot;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        game->enemies[i].hp = i == slot;
    game->enemies[slot].position = (CombatVec){game->player.x + 0.8f * game->aim.x, game->player.z + 0.8f * game->aim.z};
    game->live = 1;
    for (unsigned i = 0; i < game->weapon_count; ++i)
        game->weapons[i].cooldown = 0;
    for (unsigned remaining = COMBAT_HZ; remaining && game->enemies[slot].hp; --remaining)
        CHECK(desktop_step(view, 17000));
    CHECK(!game->enemies[slot].hp);
    while (game->phase == COMBAT_UPGRADE)
        CHECK(combat_choose(game, 0));
}

static void check_graveyard_route(const char *save, Combat *game)
{
    store_flags(save, UNLOCK_GRAVEYARD);
    CombatView view = {0};
    combat_view_load_progress(&view);
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_r);
    tap(&view, SDLK_r);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->map == PROGRESS_MAP_GRAVEYARD && game->tier == 0 && game->stage == 0);
    game->player = game->spawner;
    tap(&view, SDLK_e);
    CHECK(!game->boss_spawned);
    for (unsigned coffin = 0; coffin < COMBAT_COFFINS; ++coffin) {
        game->player = combat_encounter_position(game, coffin);
        tap(&view, SDLK_e);
        CHECK(game->fight_active);
        defeat_encounter_enemy(&view, game, coffin_kinds[coffin]);
        CHECK(game->keys == coffin + 1);
    }
    game->player = game->spawner;
    tap(&view, SDLK_e);
    CHECK(game->crypt.area == CRYPT_TIMED && !game->boss_spawned);
    lose_run(&view, game);
    CHECK(!(view.progress.flags & GRAVEYARD_CLEAR));

    tap(&view, SDLK_RETURN);
    CHECK(game->map == PROGRESS_MAP_GRAVEYARD && game->keys == 0);
    CHECK(game->crypt.area == CRYPT_NORMAL);
    game->player = game->spawner;
    tap(&view, SDLK_e);
    for (unsigned coffin = 0; coffin < COMBAT_COFFINS; ++coffin) {
        game->player = combat_encounter_position(game, coffin);
        tap(&view, SDLK_e);
        defeat_encounter_enemy(&view, game, coffin_kinds[coffin]);
    }
    game->player = game->spawner;
    tap(&view, SDLK_e);
    CHECK(game->crypt.area == CRYPT_TIMED);
    game->player = game->spawner;
    tap(&view, SDLK_e);
    CHECK(game->crypt.area == CRYPT_BOSS_ROOM && !game->boss_spawned);
    for (unsigned i = 0; i < 3 * COMBAT_HZ && !game->boss_spawned; ++i)
        CHECK(desktop_step(&view, 17000));
    CHECK(game->boss_spawned);
    for (unsigned i = 0; i < CRYPT_LAMPS; ++i)
        game->crypt.lamps[i].remaining = COMBAT_HZ;
    game->player = (CombatVec){60, 53};
    defeat_boss(&view, game);
    CHECK(game->portal_open);
    game->player = game->spawner;
    tap(&view, SDLK_e);
    CHECK(game->phase == COMBAT_EXITED);
    CHECK(view.progress.flags & GRAVEYARD_CLEAR);
    CombatView reloaded = {0};
    combat_view_load_progress(&reloaded);
    CHECK(reloaded.progress.flags == GRAVEYARD_CLEAR && reloaded.progress.unlocks == UNLOCK_GRAVEYARD);
}

static void check_grave_chain_route(const char *save, Combat *game)
{
    static const CombatEnemyKind CHAIN[] = {COMBAT_ENEMY_GHOST, COMBAT_ENEMY_GREATER_GHOST, COMBAT_ENEMY_GHOST_PURPLE,
                                            COMBAT_ENEMY_GHOST_RED, COMBAT_ENEMY_SKELETON_KING};
    store_flags(save, UNLOCK_DESERT | DESERT_TIER_1_CLEAR);
    CombatView view = {0};
    combat_view_load_progress(&view);
    tap(&view, SDLK_RETURN);
    tap(&view, SDLK_r);
    tap(&view, SDLK_DOWN);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->map == PROGRESS_MAP_DESERT && game->tier == 1);
    for (unsigned step = 0; step < COMBAT_GRAVE_STEPS; ++step) {
        CHECK(!(view.progress.unlocks & UNLOCK_GRAVEYARD));
        game->player = combat_encounter_position(game, step);
        game->weapons[0].cooldown = COMBAT_HZ;
        game->weapons[0].pending = 0;
        tap(&view, SDLK_e);
        CHECK(game->fight_active);
        defeat_encounter_enemy(&view, game, CHAIN[step]);
    }
    CHECK(desktop_step(&view, 17000));
    CHECK(view.progress.unlocks & UNLOCK_GRAVEYARD);
    lose_run(&view, game);
    CombatView reloaded = {0};
    combat_view_load_progress(&reloaded);
    CHECK(reloaded.progress.unlocks & UNLOCK_GRAVEYARD);
}
#endif

int main(int argc, char **argv)
{
#ifdef COMBAT_OFFLINE
    if (argc == 3 && strcmp(argv[1], "--manifest") == 0) {
        check_manifest(argv[2]);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--residency") == 0) {
        check_residency(argv[2]);
        return 0;
    }
#endif
    const bool sprite_mode = argc > 1 && strcmp(argv[1], "--sprite") == 0;
    char home[] = "forest-test-home.XXXXXX";
    CHECK(mkdtemp(home) && setenv("HOME", home, 1) == 0);
    unsetenv("MEGABONK_ASSET_DIR");
    unsetenv("MEGABONK_SPRITE");
    if (sprite_mode) {
        char fixture[128];
        snprintf(fixture, sizeof fixture, "%s/sprite-fixture.png", home);
        write_fixture(fixture);
        CHECK(setenv("MEGABONK_SPRITE", fixture, 1) == 0);
    }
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
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    CHECK(desktop_init());
    // The macOS press-and-hold accent menu needs an active text-input context.
    CHECK(!SDL_IsTextInputActive());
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
#ifdef COMBAT_HARNESS
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_RUN && game->character == &COMBAT_CL4NK);
    quit_run(&view);
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_CHARACTER);
#else
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_CHARACTER && !game->forest_active);
#endif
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
#ifndef COMBAT_HARNESS
    tap(&view, SDLK_RETURN);
    CHECK(view.screen == SCREEN_CHARACTER && !game->forest_active);
#endif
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
#ifdef COMBAT_FOREST_RUN
    if (sprite_mode) {
        int raised = -1;
        for (int cell = 0; cell < FOREST_CELLS; ++cell)
            if (game->forest.tiles[cell].height != 0) {
                raised = cell;
                break;
            }
        const CombatVec saved = game->player;
        if (raised >= 0) {
            game->player.x = forest_center_x(raised);
            game->player.z = forest_center_z(raised);
#ifdef COMBAT_OFFLINE
            game->player_height = forest_surface(&game->forest, game->player.x, game->player.z);
#endif
        }
        CHECK(desktop_step(&view, 0));
        const float base = forest_surface(&game->forest, game->player.x, game->player.z);
        CHECK(raised < 0 || base != 0);
#ifdef COMBAT_OFFLINE
        float feet_x, feet_y, head_y, left_x, right_x, ignored;
        CHECK(render_world_to_screen(game, &view, game->player.x, base, game->player.z, &feet_x, &feet_y));
        CHECK(render_world_to_screen(game, &view, game->player.x, base + 1.35f, game->player.z, &feet_x, &head_y));
        CHECK(render_world_to_screen(game, &view, game->player.x - 0.38f, base + 0.675f, game->player.z, &left_x, &ignored));
        CHECK(render_world_to_screen(game, &view, game->player.x + 0.38f, base + 0.675f, game->player.z, &right_x, &ignored));
        const int rx = (int)left_x, ry = (int)head_y, rw = (int)(right_x - left_x), rh = (int)(feet_y - head_y);
        CHECK(rw > 40 && rh > 40);
        // ABGR8888 words of the fixture texels: red, green, blue, yellow.
        CHECK(pixel(rx + rw / 4, ry + rh / 4) == 0xff0000ff);
        CHECK(pixel(rx + 3 * rw / 4, ry + rh / 4) == 0xff00ff00);
        CHECK(pixel(rx + rw / 4, ry + 3 * rh / 4) == 0xffff0000);
        CHECK(pixel(rx + 3 * rw / 4, ry + 3 * rh / 4) == 0xff00ffff);
        unsigned accent_hits = 0;
        for (int y = ry; y <= ry + rh; ++y)
            for (int x = rx; x <= rx + rw; ++x)
                if (pixel(x, y) == 0xff9bde81)
                    ++accent_hits;
        CHECK(accent_hits == 0);
#else
        // Box-basis billboard rect: camera centered on the player, zoom 23.
        const int rx = (int)(480.0f - 0.38f * 23.0f);
        const int ry = (int)(272.0f - 0.73f * 1.35f * 23.0f);
        // ABGR8888 words of the fixture texels: red, green, blue, yellow.
        CHECK(pixel(rx + 2, ry + 2) == 0xff0000ff);
        CHECK(pixel(rx + 12, ry + 2) == 0xff00ff00);
        CHECK(pixel(rx + 2, ry + 16) == 0xffff0000);
        CHECK(pixel(rx + 12, ry + 16) == 0xff00ffff);
        unsigned accent_hits = 0;
        for (int y = ry - 12; y <= ry + 32; ++y)
            for (int x = rx - 2; x <= rx + 20; ++x)
                if (pixel(x, y) == 0xff9bde81)
                    ++accent_hits;
        CHECK(accent_hits == 0);
#endif
        game->player = saved;
        CHECK(desktop_step(&view, 0));
    } else {
        unsigned accent_hits = 0;
#ifdef COMBAT_OFFLINE
        for (int y = 220; y <= 260; ++y)
            for (int x = 440; x <= 520; ++x)
#else
        for (int y = 237; y <= 280; ++y)
            for (int x = 469; x <= 491; ++x)
#endif
                if (pixel(x, y) == 0xff9bde81)
                    ++accent_hits;
        CHECK(accent_hits > 0);
    }
#endif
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
    CHECK(view.progress.unlocks & UNLOCK_CL4NK_QUEST);
    CHECK(!forest_progress_tier_unlocked(&view.progress, 1));
    tap(&view, SDLK_e);
    CHECK(game->phase == COMBAT_PLAY && view.progress.runs == previous_runs);
    CHECK(!game->final_swarm && game->ticks >= COMBAT_STAGE_TICKS - COMBAT_BOSS_GRACE_TICKS);
    game->ticks = COMBAT_STAGE_TICKS - 1;
    CHECK(desktop_step(&view, 17000));
    CHECK(game->final_swarm && game->phase == COMBAT_PLAY);
    game->health = 1;
    open_contact(game);
    game->enemies[0] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_GHOST};
    step_into_hit(&view, game, 17000);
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
    // The offline run opens without enemies.
    open_contact(game);
    game->enemies[0] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_NORMAL};
#else
    game->enemies[0].position = game->player;
#endif
    step_into_hit(&view, game, 50000);
    CHECK(game->phase == COMBAT_DEFEAT && view.progress.runs == previous_runs + 2 &&
          view.progress.clears == previous_clears + 1);
    CHECK(desktop_step(&view, 50000) && view.progress.runs == previous_runs + 2 && !view.save_failed);
    CombatView reloaded = {0};
    combat_view_load_progress(&reloaded);
    CHECK(reloaded.progress.runs == previous_runs + 2 && reloaded.progress.clears == previous_clears + 1 &&
          reloaded.progress.kills == view.progress.kills);
#ifdef COMBAT_OFFLINE
    CHECK(forest_progress_tier_unlocked(&reloaded.progress, 1));
    CHECK(reloaded.progress.silver >= 12 && reloaded.progress.silver < 14);
    tap(&reloaded, SDLK_RETURN);
    tap(&reloaded, SDLK_RIGHT);
    tap(&reloaded, SDLK_RIGHT);
    tap(&reloaded, SDLK_DOWN);
    tap(&reloaded, SDLK_e);
    tap(&reloaded, SDLK_RETURN);
#ifdef COMBAT_HARNESS
    CHECK(reloaded.screen == SCREEN_RUN && !(reloaded.progress.unlocks & UNLOCK_CL4NK_OWNED));
    quit_run(&reloaded);
    tap(&reloaded, SDLK_RETURN);
    CHECK(reloaded.screen == SCREEN_CHARACTER);
#else
    CHECK(reloaded.screen == SCREEN_CHARACTER && !(reloaded.progress.unlocks & UNLOCK_CL4NK_OWNED));
#endif
    // The character screen neither claims nor buys.
    const unsigned silver = reloaded.progress.silver;
    tap(&reloaded, SDLK_b);
    tap(&reloaded, SDLK_e);
    CHECK(reloaded.screen == SCREEN_CHARACTER && reloaded.progress.silver == silver);
    CHECK(!(reloaded.progress.unlocks & (UNLOCK_CL4NK_CLAIMED | UNLOCK_CL4NK_OWNED)));
    tap(&reloaded, SDLK_BACKSPACE);
    CHECK(reloaded.screen == SCREEN_TITLE);
    claim_quests_and_buy_clank(&reloaded);
    CombatView purchased = {0};
    combat_view_load_progress(&purchased);
    CHECK(purchased.progress.unlocks & UNLOCK_CL4NK_OWNED);
    CHECK(purchased.progress.silver == reloaded.progress.silver);
    CHECK(forest_progress_tier_unlocked(&purchased.progress, 1));
    tap(&purchased, SDLK_RETURN);
    tap(&purchased, SDLK_RIGHT);
    tap(&purchased, SDLK_RIGHT);
    tap(&purchased, SDLK_DOWN);
    tap(&purchased, SDLK_RETURN);
    CHECK(purchased.screen == SCREEN_RUN && game->character == &COMBAT_CL4NK && game->tier == 1);
    CHECK(game->upgrades.locked == (UINT32_C(1) << UPGRADE_TOME_XP | UINT32_C(1) << UPGRADE_REVOLVER |
                                       UINT32_C(1) << UPGRADE_AXE | (uint32_t)0xff << UPGRADE_TOME_ARMOR));
    CHECK(game->upgrades.weapon_slots == 2 && game->weapon_count == 1);
    CHECK(!game->portal_open && !(purchased.progress.unlocks & UNLOCK_DESERT));
    game->player = game->spawner;
    game->shield = game->max_shield; // Ent1's contact kills CL4NK outright
    tap(&purchased, SDLK_e);
    CHECK(game->boss_spawned);
    defeat_boss(&purchased, game);
    CHECK(game->portal_open && !(purchased.progress.unlocks & UNLOCK_DESERT));
    tap(&purchased, SDLK_e);
    CHECK(game->stage == 1 && game->phase == COMBAT_PLAY && !game->portal_open);
    CombatView after_portal = {0};
    combat_view_load_progress(&after_portal);
    CHECK(after_portal.progress.runs == previous_runs + 2 && after_portal.progress.clears == previous_clears + 1);

    ForestProgress preserved = {0};
    CHECK(forest_progress_load(forest_save, &preserved));
    CHECK(preserved.runs == previous.runs && preserved.clears == previous.clears &&
          preserved.kills == previous.kills && preserved.best_level == previous.best_level);

    game->health = 1;
    game->shield = 0;
    open_contact(game);
    game->enemies[0] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_GHOST};
    step_into_hit(&purchased, game, 17000);
    CHECK(game->phase == COMBAT_DEFEAT && !(purchased.progress.flags & FOREST_TIER_3_CLEAR));
    CombatView after_loss = {0};
    combat_view_load_progress(&after_loss);
    CHECK(after_loss.progress.unlocks & UNLOCK_DESERT);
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
    open_contact(game);
    game->enemies[free_enemy_slot(game)] = (CombatEnemy){game->player, 10, COMBAT_ENEMY_GHOST};
    step_into_hit(&finals, game, 17000);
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
    CHECK((finals.progress.flags & FOREST_TIER_3_CLEAR) && (finals.progress.unlocks & UNLOCK_CL4NK_QUEST));
    const unsigned winner_clears = finals.progress.clears, winner_runs = finals.progress.runs;
    CombatView winner = {0};
    combat_view_load_progress(&winner);
    CHECK((winner.progress.flags & FOREST_TIER_3_CLEAR) && winner.progress.clears == winner_clears &&
          winner.progress.runs == winner_runs);
    check_quest_save_points(offline_save, game);
    check_quit_banks_the_run_once_and_records_no_run(offline_save, game);
    check_shop_buys_refunds_and_feeds_the_run(offline_save, game);
    check_level_up_actions_on_the_controller(offline_save, game);
    check_desert_route(offline_save, game);
    check_graveyard_route(offline_save, game);
    check_grave_chain_route(offline_save, game);
#endif
#ifdef COMBAT_OFFLINE
    check_look_stick_tilts_within_pc_limits();
    check_run_start_resets_the_camera();
    check_aim_follows_the_move_direction();
    check_tilt_never_changes_the_simulation();
    check_cross_jumps_once_during_play();
    check_pause_stops_the_run_until_resume();
    check_pause_panel_buttons();
    check_pause_keeps_the_partial_tick();
    check_panel_presses_do_not_reach_the_run();
    check_start_is_ignored_over_menus_and_leaves_end_screens();
    check_forced_defeat_survives_an_evasion_roll();
#ifdef COMBAT_HARNESS
    check_harness_load_leaves_the_pause(home);
    check_timescale_speeds_up_the_frame_loop_only();
#endif
    check_run_start_press_does_not_jump();
    check_held_stick_walks_off_a_ledge_and_lands_below();
    check_desert_draws_its_heightfield();
    check_desert_fits_the_vertex_budget_everywhere();
    check_desert_detail_levels_leave_no_seams();
#endif
    desktop_end();
}
