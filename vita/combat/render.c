#include "render.h"
#include "sprite_assets.h"
#include "sweep.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef COMBAT_PROFILE_PHASES
#include "profile_timing.h"
#include <vr/vr_platform.h>
#endif
#ifdef COMBAT_DESKTOP
#include "desktop.h"
typedef struct { float x, y, z; unsigned color; } Vertex;
#define vita2d_draw_rectangle desktop_rectangle
#define vita2d_pgf_draw_text(f, x, y, c, s, text) desktop_text(x, y, c, s, "%s", text)
#define vita2d_pgf_draw_textf(f, ...) desktop_text(__VA_ARGS__)
#define CONFIRM "Enter"
#define BACK "Esc"
#define ACTION "E"
#define CLAIM "B"
#else
#include <vr/vr_platform.h>
#include <vita2d.h>
typedef vita2d_color_vertex Vertex;
#define CONFIRM "Cross"
#define BACK "Start"
#define ACTION "Square"
#define CLAIM "Triangle"
#endif

typedef struct { float x, y, z; } Point;
typedef struct {
    Vertex *vertices;
    unsigned count;
    float zoom;
    CombatVec center;
    bool overflow;
#ifdef COMBAT_FOREST_RUN
    const ForestMap *forest;
    float camera_height;
#endif
} Scene;

#ifdef COMBAT_DESKTOP
enum { BOX_VERTICES = 12 };
#else
enum { BOX_VERTICES = 30, VITA2D_POOL_BYTES = 2 * 1024 * 1024 };
#endif
enum {
    WIDTH = 960, HEIGHT = 544, GROUND_RADIUS = 5, TREE_COUNT = 28, QUAD_VERTICES = 6,
#ifdef COMBAT_FOREST_RUN
    FOREST_VERTICES = (FOREST_CELLS + 2 * FOREST_SIDE * (FOREST_SIDE - 1)) * QUAD_VERTICES,
    DAGGER_VERTICES = COMBAT_DAGGER_CAPACITY * BOX_VERTICES,
    FOREST_VERTEX_BOUND = FOREST_VERTICES + DAGGER_VERTICES + (2 * COMBAT_CAPACITY + 3) * BOX_VERTICES,
#else
    FOREST_VERTICES = 0,
    DAGGER_VERTICES = 0,
    FOREST_VERTEX_BOUND = 0,
#endif
    MAX_VERTICES = (2 * COMBAT_CAPACITY + 72) * 36 + FOREST_VERTICES + DAGGER_VERTICES,
    SCENE_VERTEX_BOUND = 4 * GROUND_RADIUS * GROUND_RADIUS * QUAD_VERTICES +
                         (3 * TREE_COUNT + 2 * COMBAT_CAPACITY + 3) * BOX_VERTICES + QUAD_VERTICES,
};
_Static_assert(SCENE_VERTEX_BOUND <= MAX_VERTICES, "scene exceeds vertex storage");
_Static_assert(FOREST_VERTEX_BOUND <= MAX_VERTICES, "Forest scene exceeds vertex storage");
#ifndef COMBAT_DESKTOP
_Static_assert(MAX_VERTICES * sizeof(Vertex) < VITA2D_POOL_BYTES, "vertices exceed GXM pool");
#endif
static const unsigned ink = 0xff24201a, paper = 0xffececde, accent = 0xff9bde81;

static unsigned char *sprite_pixels;
static unsigned sprite_tex_w, sprite_tex_h;
static bool sprite_loaded = false;
#ifdef COMBAT_DESKTOP
#define sprite_log(...) printf(__VA_ARGS__)
#else
#define sprite_log(...) vr_log(VR_LOG_INFO, __VA_ARGS__)
#endif
#ifdef COMBAT_DESKTOP
static SDL_Texture *sprite_texture;
#else
static vita2d_texture *sprite_texture;
#endif

static unsigned char *sprite_read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;
    fseek(file, 0, SEEK_END);
    const long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (length <= 0) {
        fclose(file);
        return NULL;
    }
    unsigned char *data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return data;
}

// Prototype scope is one user-supplied sprite: desktop reads MEGABONK_SPRITE,
// Vita loads the fixed ux0 path the asset loader will later generalize.
static void sprite_upload(void)
{
    if (sprite_loaded)
        return;
    sprite_loaded = true;
#ifdef COMBAT_DESKTOP
    const char *path = getenv("MEGABONK_SPRITE");
#else
    const char *path = "ux0:data/megabonk-vita-offline/sprites/fox.png";
#endif
    if (!path)
        return;
    size_t size = 0;
    unsigned char *data = sprite_read_file(path, &size);
    if (!data) {
        sprite_log("sprite: read failed %s\n", path);
        return;
    }
    unsigned width = 0, height = 0;
    if (!sprite_png_decode_rgba(data, size, &width, &height, &sprite_pixels)) {
        sprite_log("sprite: decode failed %s\n", path);
        free(data);
        return;
    }
    free(data);
    sprite_tex_w = width;
    sprite_tex_h = height;
#ifdef COMBAT_DESKTOP
    sprite_texture = SDL_CreateTexture(
        desktop_renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, (int)width, (int)height);
    if (sprite_texture)
        SDL_UpdateTexture(sprite_texture, NULL, sprite_pixels, (int)width * 4);
#else
    // A8B8G8R8 (U8U8U8U8_ABGR) matches stb's little-endian R,G,B,A memory order.
    sprite_texture = vita2d_create_empty_texture_format(width, height, SCE_GXM_TEXTURE_FORMAT_A8B8G8R8);
    if (sprite_texture) {
        unsigned char *target = vita2d_texture_get_datap(sprite_texture);
        for (unsigned row = 0; row < height; ++row)
            memcpy(target + (size_t)row * width * 4, sprite_pixels + (size_t)row * width * 4, (size_t)width * 4);
    }
    sprite_log("sprite: decoded=%ux%u texture=%p\n", sprite_tex_w, sprite_tex_h, (void *)sprite_texture);
#endif
}

static void draw_player_sprite(const Combat *game, const Scene *scene)
{
    if (!sprite_texture)
        return;
    float head_x, head_y, feet_x, feet_y;
    sprite_project(game->player.x - 0.38f, 1.35f, game->player.z, scene->center.x, scene->center.z, scene->zoom,
        scene->camera_height, &head_x, &head_y);
    sprite_project(game->player.x + 0.38f, 0, game->player.z, scene->center.x, scene->center.z, scene->zoom,
        scene->camera_height, &feet_x, &feet_y);
    const float x = head_x < feet_x ? head_x : feet_x;
    const float y = head_y < feet_y ? head_y : feet_y;
    const float w = feet_x - head_x;
    const float h = feet_y - head_y;
#ifdef COMBAT_DESKTOP
    const SDL_Rect dest = {(int)x, (int)y, (int)w, (int)h};
    SDL_RenderCopy(desktop_renderer, sprite_texture, NULL, &dest);
#else
    vita2d_draw_texture_part_scale(sprite_texture, x, y, 0, 0, (float)sprite_tex_w, (float)sprite_tex_h,
        w / (float)sprite_tex_w, h / (float)sprite_tex_h);
#endif
}

#ifndef COMBAT_DESKTOP
#ifdef COMBAT_RUNTIME
static vita2d_font *font;
#define vita2d_pgf_draw_text(f, x, y, c, s, text) vita2d_font_draw_text(f, x, y, c, (unsigned)(20 * (s)), text)
#define vita2d_pgf_draw_textf(f, x, y, c, s, ...) vita2d_font_draw_textf(f, x, y, c, (unsigned)(20 * (s)), __VA_ARGS__)
#else
static vita2d_pgf *font;
#endif

bool render_init(void)
{
    if (vita2d_init_advanced_with_msaa(VITA2D_POOL_BYTES, SCE_GXM_MULTISAMPLE_NONE) < 0)
        return false;
#ifdef COMBAT_RUNTIME
    font = vita2d_load_font_file("app0:font.ttf");
#else
    font = vita2d_load_default_pgf();
#endif
    if (!font) {
        vita2d_fini();
        return false;
    }
    vita2d_set_vblank_wait(1);
    vita2d_set_clear_color(0xff343529);
    sprite_upload();
    return true;
}
#endif

static void vertex(Scene *scene, Point p, unsigned color)
{
    float sx, sy;
    sprite_project(p.x, p.y, p.z, scene->center.x, scene->center.z, scene->zoom, scene->camera_height, &sx, &sy);
    const float z = p.z - scene->center.z;
    const float y = p.y - scene->camera_height;
    scene->vertices[scene->count++] = (Vertex){
        sx,
        sy,
        0.25f + (0.73f * z + 0.68f * y) / 384,
        color,
    };
}

static void quad(Scene *scene, Point a, Point b, Point c, Point d, unsigned color)
{
    if (scene->count > MAX_VERTICES - QUAD_VERTICES) {
        scene->overflow = true;
        return;
    }
    vertex(scene, a, color);
    vertex(scene, b, color);
    vertex(scene, c, color);
    vertex(scene, a, color);
    vertex(scene, c, color);
    vertex(scene, d, color);
}

static unsigned shade(unsigned color, unsigned factor)
{
    unsigned r = (color & 255) * factor / 255;
    unsigned g = ((color >> 8) & 255) * factor / 255;
    unsigned b = ((color >> 16) & 255) * factor / 255;
    return 0xff000000 | b << 16 | g << 8 | r;
}

static void box(Scene *scene, CombatVec p, float y, float w, float h, float d, unsigned color)
{
#ifdef COMBAT_FOREST_RUN
    if (scene->forest)
        y += forest_surface(scene->forest, p.x, p.z);
#endif
    Point a = {p.x - w, y, p.z - d}, b = {p.x + w, y, p.z - d};
    Point c = {p.x + w, y, p.z + d}, e = {p.x - w, y, p.z + d};
    Point at = {a.x, y + h, a.z}, bt = {b.x, y + h, b.z};
    Point ct = {c.x, y + h, c.z}, et = {e.x, y + h, e.z};
    quad(scene, at, bt, ct, et, color);
#ifndef COMBAT_DESKTOP
    quad(scene, a, at, et, e, shade(color, 170));
    quad(scene, b, bt, ct, c, shade(color, 210));
    quad(scene, a, b, bt, at, shade(color, 155));
#else
    (void)a;
    (void)b;
#endif
    quad(scene, e, c, ct, et, shade(color, 195));
}

#ifdef COMBAT_FOREST_RUN
static Point forest_corner(const ForestMap *forest, int cell, float x, float z)
{
    return (Point){x, forest_tile_surface(forest, cell, x, z), z};
}

static void forest_wall(Scene *scene, Point a, Point b, int adjacent)
{
    Point c = forest_corner(scene->forest, adjacent, b.x, b.z);
    Point d = forest_corner(scene->forest, adjacent, a.x, a.z);
    if (a.y != d.y || b.y != c.y)
        quad(scene, a, b, c, d, 0xff454932);
}

static void forest_ground(Scene *scene)
{
    for (int cell = 0; cell < FOREST_CELLS; ++cell) {
        int x = cell / FOREST_SIDE, z = cell % FOREST_SIDE;
        float left = x * FOREST_TILE_WIDTH, top = z * FOREST_TILE_WIDTH;
        float right = left + FOREST_TILE_WIDTH, bottom = top + FOREST_TILE_WIDTH;
        Point a = forest_corner(scene->forest, cell, left, top);
        Point b = forest_corner(scene->forest, cell, right, top);
        Point c = forest_corner(scene->forest, cell, right, bottom);
        Point d = forest_corner(scene->forest, cell, left, bottom);
        quad(scene, a, b, c, d, (x + z) % 2 ? 0xff4c6240 : 0xff506844);
        if (x < FOREST_SIDE - 1)
            forest_wall(scene, b, c, cell + FOREST_SIDE);
        if (z < FOREST_SIDE - 1)
            forest_wall(scene, c, d, cell + 1);
    }
}
#endif

static void ground(Scene *scene)
{
    for (int z = -GROUND_RADIUS; z < GROUND_RADIUS; ++z) {
        for (int x = -GROUND_RADIUS; x < GROUND_RADIUS; ++x) {
            float a = x * 8, b = z * 8;
            quad(scene, (Point){a, 0, b}, (Point){a + 8, 0, b},
                 (Point){a + 8, 0, b + 8}, (Point){a, 0, b + 8},
                 (x + z) % 2 ? 0xff4c6240 : 0xff506844);
        }
    }
}

static void trees(Scene *scene)
{
    for (int i = 0; i < TREE_COUNT; ++i) {
        float angle = i * 2.399963f, radius = 14 + (i * 7 % 23);
        CombatVec p = {cosf(angle) * radius, sinf(angle) * radius};
        box(scene, p, 0, 0.22f, 2.5f, 0.22f, 0xff42749a);
        box(scene, p, 2, 0.9f, 1.4f, 0.9f, i % 2 ? 0xff416933 : 0xff507b42);
        box(scene, p, 3.4f, 0.52f, 0.7f, 0.52f, 0xff59824a);
    }
}

static unsigned enemy_color(const CombatEnemy *enemy)
{
    switch (enemy->kind) {
    case COMBAT_ENEMY_BOSS: return 0xffc84bd8;
    case COMBAT_ENEMY_GHOST: return 0xfff0f0f0;
    case COMBAT_ENEMY_GREATER_GHOST: return 0xffe8d6b0;
    case COMBAT_ENEMY_GHOST_PURPLE: return 0xffc8508c;
    case COMBAT_ENEMY_GHOST_RED: return 0xff3030e0;
    default: return enemy->hp > 1 ? 0xff6137d8 : 0xff4642f5;
    }
}

static void draw_spawner(Scene *scene, const Combat *game)
{
    if (game->portal_open) {
        box(scene, game->spawner, 0, 1.1f, 0.3f, 1.1f, 0xff4a4a4a);
        box(scene, game->spawner, 0.3f, 0.8f, 3.2f, 0.12f, 0xfff0c040);
    } else if (!game->boss_spawned) {
        box(scene, game->spawner, 0, 0.7f, 1.2f, 0.7f, 0xffc84bd8);
    }
}

#ifdef COMBAT_DESKTOP
static int compare_depth(const void *a, const void *b)
{
    const Vertex *left = a, *right = b;
    return (left[6].z > right[6].z) - (left[6].z < right[6].z);
}
#endif

static bool draw_world(const Combat *game)
{
    sprite_upload();
#ifdef COMBAT_DESKTOP
    static Vertex vertices[MAX_VERTICES];
#endif
    Scene scene = {
#ifdef COMBAT_DESKTOP
        .vertices = vertices,
#else
        .vertices = vita2d_pool_memalign(MAX_VERTICES * sizeof(Vertex), 16),
#endif
        .zoom = game->benchmark ? 10.5f : 23,
        .center = game->player,
    };
    if (!scene.vertices)
        return false;
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active) {
        scene.forest = &game->forest;
        scene.camera_height = forest_surface(scene.forest, game->player.x, game->player.z);
        forest_ground(&scene);
    } else
#endif
        ground(&scene);
#ifdef COMBAT_DESKTOP
    unsigned first_box = scene.count;
#endif
#ifdef COMBAT_FOREST_RUN
    if (!scene.forest)
#endif
        trees(&scene);
    if (!game->benchmark)
        draw_spawner(&scene, game);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->drops[i].active)
            box(&scene, game->drops[i].position, 0.12f, 0.17f, 0.25f, 0.17f, 0xfff0e243);
        if (!game->enemies[i].hp)
            continue;
        const bool boss = game->enemies[i].kind == COMBAT_ENEMY_BOSS;
        box(&scene, game->enemies[i].position, 0, boss ? 1.1f : 0.31f, boss ? 3.2f : 0.95f,
            boss ? 1.1f : 0.31f, enemy_color(&game->enemies[i]));
    }
#ifdef COMBAT_FOREST_RUN
    if (scene.forest) {
        for (unsigned i = 0; i < COMBAT_DAGGER_CAPACITY; ++i) {
            if (game->daggers[i].ticks_left)
                box(&scene, game->daggers[i].position, 0.55f, 0.13f, 0.20f, 0.13f, 0xff8eeaff);
        }
    }
#endif
    if (!sprite_texture)
        box(&scene, game->player, 0, 0.38f, 1.35f, 0.38f, accent);
    if (scene.overflow)
        return false;
#ifdef COMBAT_DESKTOP
    // SDL draws back to front. Each box contributes a top and a front quad.
    qsort(vertices + first_box, (scene.count - first_box) / BOX_VERTICES, BOX_VERTICES * sizeof(Vertex), compare_depth);
#endif
#ifdef COMBAT_OFFLINE
    if (scene.forest && game->shot_ticks && game->sword_radius > 0) {
        const CombatVec center = game->shot_end;
        const float y = 0.15f;
        const float outer = game->sword_radius, inner = outer * 0.94f;
        const float step = 6.2831853f / 12;
        for (unsigned i = 0; i < 12; ++i) {
            const float ax = cosf(i * step), az = sinf(i * step);
            const float bx = cosf((i + 1) * step), bz = sinf((i + 1) * step);
            quad(&scene, (Point){center.x + ax * outer, y, center.z + az * outer},
                 (Point){center.x + ax * inner, y, center.z + az * inner},
                 (Point){center.x + bx * inner, y, center.z + bz * inner},
                 (Point){center.x + bx * outer, y, center.z + bz * outer}, 0xff8eeaff);
        }
    }
#endif
#ifdef COMBAT_FOREST_RUN
    if (!scene.forest)
#endif
    {
        CombatVec end = game->shot_ticks ? game->shot_end :
            (CombatVec){game->player.x + 1.55f * game->aim.x, game->player.z + 1.55f * game->aim.z};
        const float y = 0.72f, w = game->shot_ticks ? 0.047f : 0.025f;
        float dx = game->aim.z * w, dz = -game->aim.x * w;
        quad(&scene, (Point){game->player.x - dx, y, game->player.z - dz},
             (Point){game->player.x + dx, y, game->player.z + dz},
             (Point){end.x + dx, y, end.z + dz}, (Point){end.x - dx, y, end.z - dz},
             game->shot_ticks ? 0xff8eeaff : paper);
    }
    if (scene.overflow)
        return false;
#ifdef COMBAT_DESKTOP
    static SDL_Vertex triangles[MAX_VERTICES];
    for (unsigned i = 0; i < scene.count; ++i) {
        Vertex v = vertices[i];
        triangles[i].position = (SDL_FPoint){v.x, v.y};
        triangles[i].color = (SDL_Color){v.color, v.color >> 8, v.color >> 16, 255};
    }
    const bool submitted = SDL_RenderGeometry(desktop_renderer, NULL, triangles, scene.count, NULL, 0) == 0;
#else
    vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES, scene.vertices, scene.count);
    const bool submitted = true;
#endif
    draw_player_sprite(game, &scene);
    return submitted;
}

static void panel(const char *title)
{
    vita2d_draw_rectangle(196, 145, 568, 249, ink);
    vita2d_draw_rectangle(196, 145, 568, 4, accent);
    vita2d_pgf_draw_text(font, 228, 200, paper, 1.43f, title);
}

static void draw_ui(const Combat *game, const CombatView *view)
{
    if (view->screen == SCREEN_TITLE) {
#ifdef COMBAT_OFFLINE
        panel("MEGABONK OFFLINE PREVIEW");
        vita2d_pgf_draw_text(font, 228, 249, accent, 1, CONFIRM ": Play     " BACK ": Quit");
#else
        panel("FOREST COMBAT");
#ifdef COMBAT_DESKTOP
        desktop_text(228, 249, accent, 1, "Enter: Play     B: Benchmark     Esc: Quit");
#else
        vita2d_pgf_draw_text(font, 228, 249, accent, 1, "Cross: Play     Triangle: Benchmark");
#endif
#endif
#ifdef COMBAT_DESKTOP
        desktop_text(228, 292, paper, 0.86f, "WASD: Move     Arrows: Aim     E: Interact");
#else
        vita2d_pgf_draw_text(font, 228, 292, paper, 0.86f, "Left stick: Move     Right stick: Aim");
#endif
        vita2d_pgf_draw_text(font, 228, 328, paper, 0.86f, "Weapon fires automatically. Collect XP to upgrade.");
#ifdef COMBAT_FOREST_RUN
    } else if (view->screen == SCREEN_CHARACTER) {
        panel("CHOOSE CHARACTER");
#ifdef COMBAT_OFFLINE
        const CombatCharacter *character = COMBAT_CHARACTERS[view->character];
        const bool tier_unlocked = forest_progress_tier_unlocked(&view->progress, view->tier);
        vita2d_pgf_draw_textf(font, 228, 235, accent, 1, "< %s >  /  %s", character->name, character->weapon.name);
        vita2d_pgf_draw_textf(font, 228, 261, paper, 0.86f, "Forest Tier %u%s (Up/Down)     Silver %u",
                             view->tier + 1, tier_unlocked ? "" : " locked", view->progress.silver);
        if (view->character == COMBAT_CHARACTER_CL4NK) {
            if (view->progress.flags & FOREST_CL4NK_OWNED)
                vita2d_pgf_draw_text(font, 228, 286, paper, 0.86f, "CL4NK owned");
            else if (view->progress.flags & FOREST_CL4NK_QUEST)
                vita2d_pgf_draw_textf(font, 228, 286, accent, 0.86f, ACTION ": Buy CL4NK for %u silver",
                                     FOREST_CL4NK_PRICE);
            else
                vita2d_pgf_draw_text(font, 228, 286, paper, 0.86f, "CL4NK locked: defeat the Forest Stage 1 boss");
        }
        if ((view->progress.flags & FOREST_CL4NK_QUEST) && !(view->progress.flags & FOREST_CL4NK_CLAIMED))
            vita2d_pgf_draw_text(font, 228, 311, accent, 0.86f, CLAIM ": Claim CL4NK quest (2 silver)");
        else if (view->progress.flags & FOREST_DESERT_QUEST)
            vita2d_pgf_draw_text(font, 228, 311, paper, 0.86f, "Desert quest complete");
        vita2d_pgf_draw_text(font, 228, 335, paper, 0.86f,
                            combat_view_can_enter(view) ? CONFIRM ": Enter Forest     " BACK ": Title" :
                            BACK ": Title");
        vita2d_pgf_draw_textf(font, 228, 361, paper, 0.86f, "Runs %u   Clears %u   Best level %u",
                             view->progress.runs, view->progress.clears, view->progress.best_level);
        if (view->save_failed)
            vita2d_pgf_draw_text(font, 228, 383, accent, 0.82f, "Progress could not be saved");
#else
        vita2d_pgf_draw_text(font, 228, 248, accent, 1, COMBAT_TONY_MCZOOM.name);
        vita2d_pgf_draw_text(font, 228, 292, paper, 0.90f, CONFIRM ": Enter Forest     " BACK ": Title");
        vita2d_pgf_draw_textf(font, 228, 330, paper, 0.86f, "Runs %u   Clears %u   Best level %u",
                             view->progress.runs, view->progress.clears, view->progress.best_level);
#endif
#endif
    } else if (view->screen == SCREEN_BENCHMARK) {
        panel("BENCHMARK SETUP");
        vita2d_pgf_draw_textf(font, 228, 249, accent, 1, "%u enemies   /   %s", view->count,
                             view->scattered ? "Scattered" : "Gathered");
        vita2d_pgf_draw_text(font, 228, 290, paper, 0.90f, "Left / Right: Count     Up / Down: Layout");
#ifdef COMBAT_DESKTOP
        desktop_text(228, 322, paper, 0.85f, "Enter: Run     Esc: Title");
#else
        vita2d_pgf_draw_text(font, 228, 322, paper, 0.85f, "Cross: Run     Triangle: Full sweep     Square: Gate check");
#endif
        if (*sweep_status())
            vita2d_pgf_draw_text(font, 228, 362, paper, 0.86f, sweep_status());
    } else if (game->phase == COMBAT_UPGRADE) {
        panel("CHOOSE AN UPGRADE");
        vita2d_draw_rectangle(196, 394, 568, 66, ink);
        static const char *const rarity_names[RARITY_COUNT] = {"NEW", "Common", "Uncommon", "Rare", "Epic", "Legendary"};
        for (unsigned i = 0; i < game->offer_count; ++i) {
            const UpgradeOffer *offer = &game->offers[i];
            char effect[96];
            upgrades_describe(offer, effect, sizeof effect);
            const unsigned y = 242 + i * 62;
            vita2d_pgf_draw_textf(font, 228, y, view->choice == i ? accent : paper, 1, "%s   /   %s",
                                  upgrade_name(offer->id), rarity_names[offer->rarity]);
            vita2d_pgf_draw_text(font, 228, y + 24, view->choice == i ? accent : paper, 0.82f, effect);
        }
        vita2d_pgf_draw_text(font, 228, 436, paper, 0.90f, "Up / Down: Choose     " CONFIRM ": Confirm");
    } else if (game->phase == COMBAT_EXITED) {
        panel("RUN COMPLETE");
        vita2d_pgf_draw_textf(font, 228, 250, accent, 1, "Level %u   /   %u defeated", game->level, game->kills);
        vita2d_pgf_draw_text(font, 228, 302, paper, 0.90f, CONFIRM ": Play again     " BACK ": Title");
    } else if (game->phase == COMBAT_DEFEAT) {
#ifdef COMBAT_OFFLINE
        if (game->boss_defeated && game->stage == game->tier) {
            char title[32];
            snprintf(title, sizeof title, "FOREST TIER %u CLEAR", game->tier + 1);
            panel(title);
        } else {
            panel("RUN OVER");
        }
#else
        panel("RUN OVER");
#endif
        vita2d_pgf_draw_textf(font, 228, 250, accent, 1, "Level %u   /   %u defeated", game->level, game->kills);
        vita2d_pgf_draw_text(font, 228, 302, paper, 0.90f, CONFIRM ": Retry     " BACK ": Title");
    }
    if (view->screen != SCREEN_RUN)
        return;
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active && view->save_failed && (game->phase == COMBAT_DEFEAT || game->phase == COMBAT_EXITED))
        vita2d_pgf_draw_text(font, 228, 340, accent, 0.86f, "Run record could not be saved");
#endif
    vita2d_draw_rectangle(18, 16, 560, 44, ink);
    if (game->benchmark) {
        vita2d_pgf_draw_textf(font, 30, 45, paper, 0.90f, "BENCHMARK  %s   /   %u live   /   %s",
                             game->scattered ? "Scattered" : "Gathered", game->live,
                             *sweep_status() ? sweep_status() : ACTION ": Reset");
    } else {
#ifdef COMBAT_FOREST_RUN
        if (game->forest_active)
#ifdef COMBAT_OFFLINE
            vita2d_pgf_draw_textf(font, 30, 45, paper, 0.86f,
                                 "HP %u  SH %u   XP %d/%d   LV %u   %s   T%u-%u%s   Silver %u",
                                 game->health, game->shield, game->xp, COMBAT_XP_PER_LEVEL, game->level,
                                 game->character->weapon.name, game->tier + 1, game->stage + 1,
                                 game->final_boss ? " FINAL" : "", game->silver);
#else
            vita2d_pgf_draw_textf(font, 30, 45, paper, 0.90f, "HP %u   XP %d/%d   LV %u   WIRELESS DAGGER",
                                 game->health, game->xp, COMBAT_XP_PER_LEVEL, game->level);
#endif
        else
#endif
            vita2d_pgf_draw_textf(font, 30, 45, paper, 0.90f, "HP %u   XP %d/%d   LV %u   DMG %u   SHOT %u TICKS",
                                 game->health, game->xp, COMBAT_XP_PER_LEVEL, game->level, game->damage, game->interval);
        char clock[16];
        combat_format_clock(combat_timer_ticks(game), clock, sizeof clock);
        vita2d_draw_rectangle(792, 16, 150, 44, ink);
        vita2d_pgf_draw_textf(font, 804, 45, game->final_swarm ? 0xff3030e0 : paper, 1, "%s%s",
                             game->final_swarm ? "SWARM " : "", clock);
        const char *prompt = combat_can_interact(game) ? ACTION ": Summon boss" :
            combat_can_exit(game) ? ACTION ": Enter portal" :
            game->portal_open ? "Boss defeated - portal open" :
            game->boss_defeated ? "Boss defeated - survive" : NULL;
        if (prompt && game->phase == COMBAT_PLAY) {
            vita2d_draw_rectangle(330, 480, 300, 40, ink);
            vita2d_pgf_draw_text(font, 346, 508, accent, 0.95f, prompt);
        }
    }
}

bool render_frame(const Combat *game, const CombatView *view)
{
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.submission_start = vr_time_us();
#endif
#ifdef COMBAT_DESKTOP
    desktop_clear();
    bool rendered = draw_world(game);
    draw_ui(game, view);
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.submission_end = vr_time_us();
#endif
    return rendered;
}
#else
    SceGxmContext *ctx = vita2d_get_context();
    vita2d_start_drawing();
    sceGxmSetFrontDepthFunc(ctx, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(ctx, SCE_GXM_DEPTH_WRITE_ENABLED);
    vita2d_clear_screen();
    sceGxmSetFrontDepthFunc(ctx, SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    bool rendered = draw_world(game);
    sceGxmSetFrontDepthFunc(ctx, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(ctx, SCE_GXM_DEPTH_WRITE_DISABLED);
    draw_ui(game, view);
    vita2d_end_drawing();
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.submission_end = profile_timing.present_start = vr_time_us();
#endif
    vita2d_swap_buffers();
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.present_end = vr_time_us();
#endif
    return rendered;
}

void render_end(void)
{
    vita2d_wait_rendering_done();
#ifdef COMBAT_RUNTIME
    vita2d_free_font(font);
#else
    vita2d_free_pgf(font);
#endif
    if (sprite_texture)
        vita2d_free_texture(sprite_texture);
    free(sprite_pixels);
    vita2d_fini();
}
#endif
