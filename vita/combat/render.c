#include "render.h"
#include "sprite_assets.h"
#include "camera.h"
#include "actor_scale.h"
#include "asset_loader.h"
#include "sweep.h"
#ifdef COMBAT_SPRITE_PROBE
#include "sprite_probe_vita.h"
#endif
#ifdef COMBAT_OFFLINE
#include "desert_scenery.h"
#include "sprite_budget.h"
#include "unlocks.h"
#include "shop.h"
#endif

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef COMBAT_RUNTIME
#include <vr/vr_platform.h>
#endif
#ifdef COMBAT_PROFILE_PHASES
#include "profile_timing.h"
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
#define SECONDARY "B"
#define CLAIM "B"
#define CANCEL "Backspace"
#else
#include <vita2d.h>
typedef vita2d_color_vertex Vertex;
#define CONFIRM "Cross"
#define BACK "Start"
#define ACTION "Square"
#define SECONDARY "Triangle"
#define CLAIM "Triangle"
#define CANCEL "Circle"
#endif

#ifdef COMBAT_OFFLINE
#include "desert_surface.h"
typedef DesertSurfacePoint Point;
#ifdef COMBAT_DESKTOP
typedef SDL_Vertex SurfaceVertex;
#else
typedef vita2d_texture_vertex SurfaceVertex;
#endif
#else
typedef struct { float x, y, z; } Point;
#endif
#ifdef COMBAT_OFFLINE
static const MapPalette *game_palette(const Combat *game)
{
    return map_palette(game->map);
}
#else
typedef struct {
    unsigned ground_a, ground_b, wall, sky;
} MapPalette;

static const MapPalette *game_palette(const Combat *game)
{
    static const MapPalette forest = {0xff506844, 0xff4c6240, 0xff454932, 0xff343529};
    (void)game;
    return &forest;
}
#endif

typedef struct {
    Vertex *vertices;
    unsigned count, capacity;
    float zoom;
    CombatVec center;
    bool overflow;
    float camera_height;
#ifdef COMBAT_OFFLINE
    bool perspective, clip;
    CameraPose pose;
    const DesertMap *desert;
#endif
#ifdef COMBAT_FOREST_RUN
    const ForestMap *forest;
    const MapPalette *palette;
#endif
} Scene;

typedef enum {
    SPRITE_TONY, SPRITE_OOFIE, SPRITE_FOX, SPRITE_CL4NK,
    SPRITE_NORMAL, SPRITE_BOSS, SPRITE_GHOST, SPRITE_GREATER_GHOST, SPRITE_PURPLE_GHOST, SPRITE_RED_GHOST,
    SPRITE_XP, SPRITE_DAGGER, SPRITE_PORTAL, SPRITE_FINAL_PORTAL, SPRITE_TREE,
    SPRITE_SWORD, SPRITE_REVOLVER, SPRITE_FIRESTAFF, SPRITE_SKELETON_KING, SPRITE_GHOSTHAM, SPRITE_MUMMY, SPRITE_SCORPION,
    SPRITE_ZOMBIE, SPRITE_HEAD, SPRITE_SKELETON, SPRITE_GHOUL, SPRITE_SKELETON_ARMORED,
    SPRITE_SLIME, SPRITE_BEE, SPRITE_BOOMER_SPIDER, SPRITE_GOLEM, SPRITE_GOBLIN_TANK, SPRITE_MINIBOSS_GOLEM, SPRITE_MINIBOSS_PIG,
#ifdef COMBAT_OFFLINE
    SPRITE_DESERT_SURFACE,
    SPRITE_DESERT_PROP_FIRST,
    SPRITE_DESERT_PROP_LAST = SPRITE_DESERT_PROP_FIRST + DESERT_PROP_KINDS - 1,
#endif
    SPRITE_COUNT,
} SpriteSlot;

static const char *const sprite_names[SPRITE_COUNT] = {
    [SPRITE_TONY] = "character.tony",
    [SPRITE_OOFIE] = "character.sir_oofie",
    [SPRITE_FOX] = "character.fox",
    [SPRITE_CL4NK] = "character.cl4nk",
    [SPRITE_NORMAL] = "enemy.normal",
    [SPRITE_BOSS] = "enemy.boss",
    [SPRITE_GHOST] = "enemy.ghost",
    [SPRITE_GREATER_GHOST] = "enemy.ghost_greater",
    [SPRITE_PURPLE_GHOST] = "enemy.ghost_purple",
    [SPRITE_RED_GHOST] = "enemy.ghost_red",
    [SPRITE_XP] = "drop.xp",
    [SPRITE_DAGGER] = "projectile.dagger",
    [SPRITE_PORTAL] = "portal.normal",
    [SPRITE_FINAL_PORTAL] = "portal.final",
    [SPRITE_TREE] = "deco.tree",
    [SPRITE_SWORD] = "weapon.sword",
    [SPRITE_REVOLVER] = "weapon.revolver",
    [SPRITE_FIRESTAFF] = "weapon.firestaff",
    [SPRITE_SKELETON_KING] = "enemy.skeleton_king",
    [SPRITE_GHOSTHAM] = "enemy.ghostham",
    [SPRITE_MUMMY] = "enemy.mummy",
    [SPRITE_SCORPION] = "enemy.scorpion",
    [SPRITE_ZOMBIE] = "enemy.zombie",
    [SPRITE_HEAD] = "enemy.head",
    [SPRITE_SKELETON] = "enemy.skeleton",
    [SPRITE_GHOUL] = "enemy.ghoul",
    [SPRITE_SKELETON_ARMORED] = "enemy.skeleton_armored",
    [SPRITE_SLIME] = "enemy.slime",
    [SPRITE_BEE] = "enemy.bee",
    [SPRITE_BOOMER_SPIDER] = "enemy.boomer_spider",
    [SPRITE_GOLEM] = "enemy.golem",
    [SPRITE_GOBLIN_TANK] = "enemy.goblin_tank",
    [SPRITE_MINIBOSS_GOLEM] = "enemy.miniboss_golem",
    [SPRITE_MINIBOSS_PIG] = "enemy.miniboss_pig",
#ifdef COMBAT_OFFLINE
    [SPRITE_DESERT_SURFACE] = "surface.desert",
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_BUSH] = "deco.desert_bush",
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_CACTUS_1] = "deco.desert_cactus_1",
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_CACTUS_2] = "deco.desert_cactus_2",
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_TREE_1] = "deco.desert_tree_1",
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_TREE_2] = "deco.desert_tree_2",
#endif
};

static const SpriteSlot enemy_sprites[] = {
    [COMBAT_ENEMY_NORMAL] = SPRITE_NORMAL,
    [COMBAT_ENEMY_BOSS] = SPRITE_BOSS,
    [COMBAT_ENEMY_GHOST] = SPRITE_GHOST,
    [COMBAT_ENEMY_GREATER_GHOST] = SPRITE_GREATER_GHOST,
    [COMBAT_ENEMY_GHOST_PURPLE] = SPRITE_PURPLE_GHOST,
    [COMBAT_ENEMY_GHOST_RED] = SPRITE_RED_GHOST,
    [COMBAT_ENEMY_MUMMY] = SPRITE_MUMMY,
    [COMBAT_ENEMY_SCORPION] = SPRITE_SCORPION,
    [COMBAT_ENEMY_SKELETON_KING] = SPRITE_SKELETON_KING,
    [COMBAT_ENEMY_GHOSTHAM] = SPRITE_GHOSTHAM,
    [COMBAT_ENEMY_ZOMBIE] = SPRITE_ZOMBIE,
    [COMBAT_ENEMY_HEAD] = SPRITE_HEAD,
    [COMBAT_ENEMY_SKELETON] = SPRITE_SKELETON,
    [COMBAT_ENEMY_GHOUL] = SPRITE_GHOUL,
    [COMBAT_ENEMY_SKELETON_ARMORED] = SPRITE_SKELETON_ARMORED,
    [COMBAT_ENEMY_OVERTIME_GHOST] = SPRITE_COUNT,
    [COMBAT_ENEMY_MINIBOSS_GOLEM_SAND] = SPRITE_COUNT,
    [COMBAT_ENEMY_MINIBOSS_SCORPION] = SPRITE_SCORPION,
    [COMBAT_ENEMY_GOBLIN_STRONG] = SPRITE_NORMAL,
    [COMBAT_ENEMY_SLIME] = SPRITE_SLIME,
    [COMBAT_ENEMY_BEE] = SPRITE_BEE,
    [COMBAT_ENEMY_BOOMER_SPIDER] = SPRITE_BOOMER_SPIDER,
    [COMBAT_ENEMY_GOLEM] = SPRITE_GOLEM,
    [COMBAT_ENEMY_GOBLIN_TANK] = SPRITE_GOBLIN_TANK,
    [COMBAT_ENEMY_MINIBOSS_GOLEM] = SPRITE_MINIBOSS_GOLEM,
    [COMBAT_ENEMY_MINIBOSS_PIG] = SPRITE_MINIBOSS_PIG,
};

static const struct {
    const CombatCharacter *character;
    SpriteSlot player, weapon;
} character_sprites[] = {
    {&COMBAT_TONY_MCZOOM, SPRITE_TONY, SPRITE_COUNT},
#ifdef COMBAT_OFFLINE
    {&COMBAT_SIR_OOFIE, SPRITE_OOFIE, SPRITE_SWORD},
    {&COMBAT_FOX, SPRITE_FOX, SPRITE_FIRESTAFF},
    {&COMBAT_CL4NK, SPRITE_CL4NK, SPRITE_REVOLVER},
#endif
};

#ifdef COMBAT_OFFLINE
// The maps each world sprite can appear on; 0 marks a character or weapon, which follows the loadout.
enum {
    ON_FOREST = 1 << PROGRESS_MAP_FOREST,
    ON_DESERT = 1 << PROGRESS_MAP_DESERT,
    ON_GRAVEYARD = 1 << PROGRESS_MAP_GRAVEYARD,
    ON_EVERY_MAP = ON_FOREST | ON_DESERT | ON_GRAVEYARD,
};
static const unsigned char sprite_maps[SPRITE_COUNT] = {
    [SPRITE_NORMAL] = ON_FOREST,
    [SPRITE_BOSS] = ON_EVERY_MAP,
    [SPRITE_GHOST] = ON_EVERY_MAP,
    [SPRITE_GREATER_GHOST] = ON_EVERY_MAP,
    [SPRITE_PURPLE_GHOST] = ON_EVERY_MAP,
    [SPRITE_RED_GHOST] = ON_EVERY_MAP,
    [SPRITE_XP] = ON_EVERY_MAP,
    [SPRITE_DAGGER] = ON_EVERY_MAP,
    [SPRITE_PORTAL] = ON_EVERY_MAP,
    [SPRITE_FINAL_PORTAL] = ON_EVERY_MAP,
    [SPRITE_TREE] = ON_FOREST,
    [SPRITE_SKELETON_KING] = ON_DESERT | ON_GRAVEYARD,
    [SPRITE_GHOSTHAM] = ON_GRAVEYARD,
    [SPRITE_MUMMY] = ON_DESERT,
    [SPRITE_SCORPION] = ON_DESERT,
    [SPRITE_ZOMBIE] = ON_GRAVEYARD,
    [SPRITE_HEAD] = ON_GRAVEYARD,
    [SPRITE_SKELETON] = ON_FOREST | ON_GRAVEYARD,
    [SPRITE_GHOUL] = ON_FOREST | ON_GRAVEYARD,
    [SPRITE_SKELETON_ARMORED] = ON_FOREST | ON_GRAVEYARD,
    [SPRITE_SLIME] = ON_FOREST,
    [SPRITE_BEE] = ON_FOREST,
    [SPRITE_BOOMER_SPIDER] = ON_FOREST,
    [SPRITE_GOLEM] = ON_FOREST,
    [SPRITE_GOBLIN_TANK] = ON_FOREST,
    [SPRITE_MINIBOSS_GOLEM] = ON_FOREST,
    [SPRITE_MINIBOSS_PIG] = ON_FOREST,
    [SPRITE_DESERT_SURFACE] = ON_DESERT,
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_BUSH] = ON_DESERT,
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_CACTUS_1] = ON_DESERT,
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_CACTUS_2] = ON_DESERT,
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_TREE_1] = ON_DESERT,
    [SPRITE_DESERT_PROP_FIRST + DESERT_PROP_TREE_2] = ON_DESERT,
};
#endif

#ifdef COMBAT_DESKTOP
enum { BOX_VERTICES = 12 };
#else
enum { BOX_VERTICES = 30, VITA2D_POOL_BYTES = 2 * 1024 * 1024 };
#endif
#ifdef COMBAT_OFFLINE
enum { CHEST_VERTICES = CHEST_CAPACITY * 36 };
#else
enum { CHEST_VERTICES = 0 };
#endif
enum {
    WIDTH = 960, HEIGHT = 544, GROUND_RADIUS = 5, TREE_COUNT = 28, QUAD_VERTICES = 6,
#ifdef COMBAT_FOREST_RUN
    FOREST_VERTICES = (FOREST_CELLS + 2 * FOREST_SIDE * (FOREST_SIDE - 1)) * QUAD_VERTICES,
    SHOT_VERTICES = COMBAT_SHOT_CAPACITY * BOX_VERTICES,
    FOREST_VERTEX_BOUND = FOREST_VERTICES + SHOT_VERTICES + (2 * COMBAT_CAPACITY + 3) * BOX_VERTICES,
#else
    FOREST_VERTICES = 0,
    SHOT_VERTICES = 0,
    FOREST_VERTEX_BOUND = 0,
#endif
#ifdef COMBAT_OFFLINE
    CLIP_VERTICES = FOREST_VERTICES / 2,
    // Cells per side of a Desert terrain block, and the blocks per side that cover the grid.
    DESERT_BLOCK = 16,
    DESERT_BLOCKS = (DESERT_SIDE - 1) / DESERT_BLOCK,
    DESERT_GROUND_VERTICES = 48000,
    DESERT_ATLAS_WIDTH = 384, DESERT_ATLAS_HEIGHT = 400,
#else
    CLIP_VERTICES = 0,
    DESERT_GROUND_VERTICES = 0,
#endif
    MAX_VERTICES = (2 * COMBAT_CAPACITY + 72) * 36 + FOREST_VERTICES + SHOT_VERTICES + CLIP_VERTICES +
                   DESERT_GROUND_VERTICES + CHEST_VERTICES,
    SCENE_VERTEX_BOUND = 4 * GROUND_RADIUS * GROUND_RADIUS * QUAD_VERTICES +
                         (3 * TREE_COUNT + 2 * COMBAT_CAPACITY + 3) * BOX_VERTICES + QUAD_VERTICES,
};
_Static_assert(SCENE_VERTEX_BOUND <= MAX_VERTICES, "scene exceeds vertex storage");
_Static_assert(FOREST_VERTEX_BOUND <= MAX_VERTICES, "Forest scene exceeds vertex storage");
#ifndef COMBAT_DESKTOP
_Static_assert(MAX_VERTICES * sizeof(Vertex) < VITA2D_POOL_BYTES, "vertices exceed GXM pool");
#ifdef COMBAT_OFFLINE
_Static_assert((MAX_VERTICES - DESERT_GROUND_VERTICES) * sizeof(Vertex) +
               DESERT_GROUND_VERTICES * sizeof(SurfaceVertex) < VITA2D_POOL_BYTES,
               "textured terrain and world vertices exceed GXM pool");
#endif
#endif
static const unsigned ink = 0xff24201a, paper = 0xffececde, accent = 0xff9bde81;

#if defined(COMBAT_RUNTIME) && !defined(COMBAT_DESKTOP)
#define sprite_log(...) vr_log(VR_LOG_INFO, __VA_ARGS__)
#else
#define sprite_log(...) printf(__VA_ARGS__)
#endif

typedef struct {
#ifdef COMBAT_DESKTOP
    SDL_Texture *texture;
#else
    vita2d_texture *texture;
#endif
    unsigned width, height;
#ifdef COMBAT_OFFLINE
    bool scenery;
#endif
} RenderSprite;

typedef struct {
    const RenderSprite *sprite;
    float x, y, w, h, depth;
} Billboard;

static RenderSprite sprites[SPRITE_COUNT];
static bool sprites_loaded;
#ifdef COMBAT_DESKTOP
static RenderSprite fixture_sprite;
#endif
enum {
    WORLD_BILLBOARD_CAPACITY = 2 * COMBAT_CAPACITY + SHOT_VERTICES / BOX_VERTICES + TREE_COUNT + 2
#ifdef COMBAT_OFFLINE
        + DESERT_PROP_CAPACITY
#endif
};
static Billboard world_sprites[WORLD_BILLBOARD_CAPACITY];
static unsigned world_sprite_count;
static bool world_sprites_perspective;

#if defined(COMBAT_OFFLINE) && !defined(COMBAT_DESKTOP)
_Static_assert((MAX_VERTICES - DESERT_GROUND_VERTICES) * sizeof(Vertex) +
               DESERT_GROUND_VERTICES * sizeof(SurfaceVertex) +
               WORLD_BILLBOARD_CAPACITY * 96u + 64u * 1024 < VITA2D_POOL_BYTES,
               "terrain, world billboards and HUD exceed GXM pool");
#endif

#if defined(COMBAT_OFFLINE) && defined(COMBAT_HARNESS)
static RenderDesertStats desert_stats;

RenderDesertStats render_desert_stats(void)
{
    return desert_stats;
}
#endif

static void sprite_free(RenderSprite *sprite)
{
    if (!sprite->texture)
        return;
#ifdef COMBAT_DESKTOP
    SDL_DestroyTexture(sprite->texture);
#else
    vita2d_free_texture(sprite->texture);
#endif
    *sprite = (RenderSprite){0};
}

static void sprite_upload(RenderSprite *sprite, const SpriteTexture *source)
{
    if (!source)
        return;
    sprite->width = source->width;
    sprite->height = source->height;
    const size_t row_bytes = (size_t)source->width * 4;
    bool visible = false;
    for (size_t i = 3; i < row_bytes * source->height && !visible; i += 4)
        visible = source->pixels[i] != 0;
    if (!visible)
        return;
#ifdef COMBAT_DESKTOP
    sprite->texture = SDL_CreateTexture(desktop_renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC,
                                       (int)source->width, (int)source->height);
    if (sprite->texture && (SDL_UpdateTexture(sprite->texture, NULL, source->pixels, (int)row_bytes) != 0 ||
                            SDL_SetTextureBlendMode(sprite->texture, SDL_BLENDMODE_BLEND) != 0))
        sprite_free(sprite);
#else
    // A8B8G8R8 (U8U8U8U8_ABGR) matches stb's little-endian R,G,B,A memory order.
    sprite->texture = vita2d_create_empty_texture_format(source->width, source->height, SCE_GXM_TEXTURE_FORMAT_A8B8G8R8);
    if (sprite->texture) {
        unsigned char *target = vita2d_texture_get_datap(sprite->texture);
        const size_t stride = vita2d_texture_get_stride(sprite->texture);
        for (unsigned row = 0; row < source->height; ++row)
            memcpy(target + row * stride, source->pixels + row * row_bytes, row_bytes);
    }
#endif
    if (!sprite->texture)
        sprite_log("sprite: upload failed for %s\n", source->slot);
}

#ifdef COMBAT_DESKTOP
// The single-file player sprite of the desktop fixture, used when no art directory is set.
static void fixture_load(const char *dir)
{
    const char *path = getenv("MEGABONK_SPRITE");
    SpriteTexture single = {0};
    if (!dir && path && asset_decode_file(path, &single)) {
        sprite_upload(&fixture_sprite, &single);
        free(single.pixels);
    }
}
#endif

#ifndef COMBAT_OFFLINE
static void sprites_load(void)
{
    if (sprites_loaded)
        return;
    sprites_loaded = true;
#ifdef COMBAT_DESKTOP
    const char *dir = getenv("MEGABONK_ASSET_DIR");
#else
    const char *dir = ASSET_DEFAULT_DIR;
#endif
    asset_loader_load(dir);
    for (unsigned i = 0; i < SPRITE_COUNT; ++i)
        sprite_upload(&sprites[i], asset_loader_find(sprite_names[i]));
    asset_loader_free();
#ifdef COMBAT_DESKTOP
    fixture_load(dir);
#endif
}
#endif

static SpriteSlot character_slot(const CombatCharacter *character, bool weapon)
{
    for (unsigned i = 0; i < sizeof character_sprites / sizeof character_sprites[0]; ++i)
        if (character_sprites[i].character == character)
            return weapon ? character_sprites[i].weapon : character_sprites[i].player;
    return SPRITE_COUNT;
}

#ifdef COMBAT_OFFLINE
static ProgressMap resident_map;
static const CombatCharacter *resident_character;
static unsigned sprite_uploads;

static bool sprite_resident(SpriteSlot slot)
{
    return (sprite_maps[slot] & (1u << resident_map)) || slot == character_slot(resident_character, false) ||
           slot == character_slot(resident_character, true);
}

static SpriteSlot sprite_named(const char *name)
{
    for (unsigned i = 0; i < SPRITE_COUNT; ++i)
        if (strcmp(sprite_names[i], name) == 0)
            return i;
    return SPRITE_COUNT;
}

static bool sprite_wanted(const char *name, void *context)
{
    (void)context;
    const SpriteSlot slot = sprite_named(name);
    return slot < SPRITE_COUNT && sprite_resident(slot) && !sprites[slot].texture;
}

static void sprite_receive(const SpriteTexture *source, void *context)
{
    (void)context;
    const SpriteSlot slot = sprite_named(source->slot);
    RenderSprite *sprite = &sprites[slot];
    sprite_upload(sprite, source);
    sprite->scenery = slot >= SPRITE_DESERT_PROP_FIRST && slot <= SPRITE_DESERT_PROP_LAST;
    sprite_uploads += sprite->texture != NULL;
}

// Swaps the resident art when the map or character changes. It must run outside a drawing scene.
static void sprites_sync(const Combat *game)
{
    if (sprites_loaded && game->map == resident_map && game->character == resident_character)
        return;
#ifdef COMBAT_DESKTOP
    const char *dir = getenv("MEGABONK_ASSET_DIR");
    if (!sprites_loaded)
        fixture_load(dir);
#else
    const char *dir = ASSET_DEFAULT_DIR;
    // The GPU may still be reading the textures that are about to be freed.
    vita2d_wait_rendering_done();
#endif
    sprites_loaded = true;
    resident_map = game->map;
    resident_character = game->character;
    for (unsigned i = 0; i < SPRITE_COUNT; ++i)
        if (!sprite_resident(i))
            sprite_free(&sprites[i]);
    asset_loader_stream(dir, sprite_wanted, sprite_receive, NULL);
    unsigned wanted = 0, resident = 0;
    size_t bytes = 0;
    for (unsigned i = 0; i < SPRITE_COUNT; ++i) {
        if (!sprite_resident(i))
            continue;
        ++wanted;
        if (!sprites[i].texture)
            continue;
        ++resident;
        bytes += sprite_texture_bytes(sprites[i].width, sprites[i].height);
    }
    for (unsigned i = 0; resident && i < SPRITE_COUNT; ++i)
        if (sprite_resident(i) && !sprites[i].texture)
            sprite_log("sprite: graybox for %s\n", sprite_names[i]);
    sprite_log("sprite: %u of %u resident for map %d, %s; %u texture bytes\n", resident, wanted, (int)resident_map,
               resident_character ? resident_character->name : "no character", (unsigned)bytes);
}

#ifdef COMBAT_DESKTOP
bool render_sprite_resident(const char *name)
{
    const SpriteSlot slot = sprite_named(name);
    return slot < SPRITE_COUNT && sprites[slot].texture;
}

unsigned render_sprite_uploads(void)
{
    return sprite_uploads;
}

const char *render_enemy_sprite(CombatEnemyKind kind)
{
    if ((unsigned)kind >= sizeof enemy_sprites / sizeof enemy_sprites[0] || enemy_sprites[kind] >= SPRITE_COUNT)
        return NULL;
    return sprite_names[enemy_sprites[kind]];
}
#endif

static const char *map_name(ProgressMap map)
{
    return map == PROGRESS_MAP_DESERT ? "Desert" : map == PROGRESS_MAP_GRAVEYARD ? "Graveyard" : "Forest";
}

static const char *map_tag(ProgressMap map)
{
    return map == PROGRESS_MAP_DESERT ? "D " : map == PROGRESS_MAP_GRAVEYARD ? "G " : "";
}
#endif

static float terrain_height(const Scene *scene, CombatVec p)
{
#ifdef COMBAT_OFFLINE
    if (scene->desert)
        return desert_surface(scene->desert, p.x, p.z);
#endif
#ifdef COMBAT_FOREST_RUN
    if (scene->forest)
        return forest_surface(scene->forest, p.x, p.z);
#else
    (void)scene;
    (void)p;
#endif
    return 0;
}

// Whether the ground is a map's own terrain, not the flat arena plane.
static bool has_terrain(const Scene *scene)
{
#ifdef COMBAT_OFFLINE
    if (scene->desert)
        return true;
#endif
#ifdef COMBAT_FOREST_RUN
    return scene->forest;
#else
    (void)scene;
    return false;
#endif
}

#ifdef COMBAT_OFFLINE
static void offline_pose(const Combat *game, const CombatView *view, CameraPose *pose)
{
    float ground = 0;
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active)
        ground = fmaxf(game->player_height, forest_surface(&game->forest, game->player.x, game->player.z));
#endif
    if (game->desert_active)
        ground = fmaxf(game->player_height, desert_surface(&game->desert, game->player.x, game->player.z));
    camera_pose((CameraVec){game->player.x, ground, game->player.z}, view->yaw, camera_pitch(view->pitch_offset),
        (float)game->run_ticks / COMBAT_HZ, CAMERA_PC_UNITS_PER_WORLD, pose);
    if (!game->desert_active)
        return;
    // Terrain between the head and the eye pulls the camera in front of it.
    const float head[3] = {game->player.x, ground + CAMERA_HEAD_HEIGHT / CAMERA_PC_UNITS_PER_WORLD, game->player.z};
    const float eye[3] = {pose->eye.x, pose->eye.y, pose->eye.z};
    const float clear = fmaxf(0.1f, desert_clear_fraction(&game->desert, head, eye, 1 / CAMERA_PC_UNITS_PER_WORLD));
    pose->eye = (CameraVec){head[0] + (eye[0] - head[0]) * clear, head[1] + (eye[1] - head[1]) * clear,
                            head[2] + (eye[2] - head[2]) * clear};
}

bool render_world_to_screen(const Combat *game, const CombatView *view, float x, float y, float z, float *sx, float *sy)
{
    CameraPose pose;
    float depth;
    offline_pose(game, view, &pose);
    return camera_project(&pose, (CameraVec){x, y, z}, sx, sy, &depth);
}
#endif

static bool queue_sprite(const Scene *scene, const RenderSprite *sprite, CombatVec p, float y, float w, float h)
{
    if (!sprite || !sprite->texture)
        return false;
    const float base_y = terrain_height(scene, p) + y;
#ifdef COMBAT_OFFLINE
    if (scene->perspective) {
        float feet_x, feet_y, feet_depth, head_x, head_y, head_depth;
        if (!camera_project(&scene->pose, (CameraVec){p.x, base_y, p.z}, &feet_x, &feet_y, &feet_depth) ||
            !camera_project(&scene->pose, (CameraVec){p.x, base_y + h, p.z}, &head_x, &head_y, &head_depth))
            return true;
        const float half_width = w * scene->pose.focal / ((feet_depth + head_depth) * 0.5f);
        const Billboard billboard = {
            sprite, feet_x - half_width, fminf(head_y, feet_y), 2 * half_width, fabsf(feet_y - head_y), feet_depth,
        };
        if (sprite->scenery &&
            !desert_scenery_visible(billboard.x, billboard.y, billboard.w, billboard.h))
            return true;
        world_sprites[world_sprite_count++] = billboard;
        return true;
    }
#endif
    float head_x, head_y, feet_x, feet_y;
    sprite_project(p.x - w, base_y + h, p.z, scene->center.x, scene->center.z,
        scene->zoom, scene->camera_height, &head_x, &head_y);
    sprite_project(p.x + w, base_y, p.z, scene->center.x, scene->center.z, scene->zoom,
        scene->camera_height, &feet_x, &feet_y);
    world_sprites[world_sprite_count++] = (Billboard){
        sprite, fminf(head_x, feet_x), fminf(head_y, feet_y), fabsf(feet_x - head_x), fabsf(feet_y - head_y), 0,
    };
    return true;
}

static void draw_sprite(const RenderSprite *sprite, float x, float y, float w, float h)
{
#ifdef COMBAT_DESKTOP
    const SDL_Rect dest = {(int)x, (int)y, (int)w, (int)h};
    SDL_RenderCopy(desktop_renderer, sprite->texture, NULL, &dest);
#else
    vita2d_draw_texture_part_scale(sprite->texture, x, y, 0, 0, (float)sprite->width, (float)sprite->height,
        w / (float)sprite->width, h / (float)sprite->height);
#endif
}

#ifdef COMBAT_SPRITE_PROBE
static RenderSprite probe_sprites[PROBE_TEXTURE_LIMIT];

void render_probe_textures(unsigned count)
{
    static unsigned char pixels[PROBE_TEXTURE_BYTES];
    for (unsigned i = 0; i < count; ++i) {
        probe_texture(pixels, i);
        const SpriteTexture source = {"probe", PROBE_TEXTURE_SIDE, PROBE_TEXTURE_SIDE, pixels};
        sprite_upload(&probe_sprites[i], &source);
    }
}

void render_probe_sprites(unsigned count, unsigned size, unsigned textures, bool textured)
{
    for (unsigned i = 0; i < count; ++i) {
        float x, y;
        probe_place(i, size, &x, &y);
        const RenderSprite *sprite = &probe_sprites[i % textures];
        if (!textured)
            vita2d_draw_rectangle(x, y, (float)size, (float)size, accent);
        else if (sprite->texture)
            draw_sprite(sprite, x, y, (float)size, (float)size);
    }
}
#endif

static void sprites_free(void)
{
    for (unsigned i = 0; i < SPRITE_COUNT; ++i)
        sprite_free(&sprites[i]);
#ifdef COMBAT_DESKTOP
    sprite_free(&fixture_sprite);
#endif
    sprites_loaded = false;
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
#ifndef COMBAT_OFFLINE
    sprites_load();
#endif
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

#ifdef COMBAT_OFFLINE
typedef struct { float side, rise, depth, u, v; } ViewPoint;

static ViewPoint view_point(const CameraPose *pose, Point p)
{
    const CameraVec d = {p.x - pose->eye.x, p.y - pose->eye.y, p.z - pose->eye.z};
    return (ViewPoint){
        .side = d.x * pose->right.x + d.y * pose->right.y + d.z * pose->right.z,
        .rise = d.x * pose->up.x + d.y * pose->up.y + d.z * pose->up.z,
        .depth = d.x * pose->forward.x + d.y * pose->forward.y + d.z * pose->forward.z,
    };
}

static Vertex project_view_vertex(const CameraPose *pose, ViewPoint p, unsigned color)
{
    const float depth = p.depth < pose->near ? pose->near : p.depth;
    float z = 0.95f - depth / 120.0f;
    return (Vertex){
        CAMERA_WIDTH / 2.0f + p.side / depth * pose->focal,
        CAMERA_HEIGHT / 2.0f - p.rise / depth * pose->focal,
        z < 0.05f ? 0.05f : z,
        color,
    };
}

static void view_vertex(Scene *scene, ViewPoint p, unsigned color)
{
    scene->vertices[scene->count++] = project_view_vertex(&scene->pose, p, color);
}

static ViewPoint near_crossing(ViewPoint a, ViewPoint b, float near)
{
    const float t = (near - a.depth) / (b.depth - a.depth);
    return (ViewPoint){a.side + (b.side - a.side) * t, a.rise + (b.rise - a.rise) * t, near,
                       a.u + (b.u - a.u) * t, a.v + (b.v - a.v) * t};
}

static unsigned clip_near(const ViewPoint *polygon, unsigned count, float near, ViewPoint clipped[6])
{
    unsigned size = 0;
    for (unsigned i = 0; i < count; ++i) {
        const ViewPoint current = polygon[i], next = polygon[(i + 1) % count];
        const bool inside = current.depth >= near, next_inside = next.depth >= near;
        if (inside)
            clipped[size++] = current;
        if (inside != next_inside)
            clipped[size++] = near_crossing(current, next, near);
    }
    return size;
}

// Clipped quads emit a variable triangle fan; unclipped quads always emit six vertices so box blocks keep their size.
static void quad_perspective(Scene *scene, const Point corners[4], unsigned color)
{
    ViewPoint polygon[4], clipped[6];
    for (unsigned i = 0; i < 4; ++i)
        polygon[i] = view_point(&scene->pose, corners[i]);
    const float near = scene->pose.near;
    if (scene->clip) {
        const unsigned count = clip_near(polygon, 4, near, clipped);
        if (count < 3)
            return;
        for (unsigned i = 1; i + 1 < count; ++i) {
            view_vertex(scene, clipped[0], color);
            view_vertex(scene, clipped[i], color);
            view_vertex(scene, clipped[i + 1], color);
        }
        return;
    }
    for (unsigned i = 0; i < 4; ++i) {
        if (polygon[i].depth < near) {
            for (unsigned j = 0; j < QUAD_VERTICES; ++j)
                scene->vertices[scene->count++] = (Vertex){0, 0, 0, color};
            return;
        }
    }
    static const unsigned order[QUAD_VERTICES] = {0, 1, 2, 0, 2, 3};
    for (unsigned i = 0; i < QUAD_VERTICES; ++i)
        view_vertex(scene, polygon[order[i]], color);
}
#endif

static void quad(Scene *scene, Point a, Point b, Point c, Point d, unsigned color)
{
#ifdef COMBAT_OFFLINE
    const unsigned limit = scene->perspective ? 3 * QUAD_VERTICES : QUAD_VERTICES;
#else
    const unsigned limit = QUAD_VERTICES;
#endif
    if (scene->count > scene->capacity || scene->capacity - scene->count < limit) {
        scene->overflow = true;
        return;
    }
#ifdef COMBAT_OFFLINE
    if (scene->perspective) {
        const Point corners[4] = {a, b, c, d};
        quad_perspective(scene, corners, color);
        return;
    }
#endif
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
    y += terrain_height(scene, p);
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
        quad(scene, a, b, c, d, scene->palette->wall);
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
        quad(scene, a, b, c, d, (x + z) % 2 ? scene->palette->ground_b : scene->palette->ground_a);
        if (x < FOREST_SIDE - 1)
            forest_wall(scene, b, c, cell + FOREST_SIDE);
        if (z < FOREST_SIDE - 1)
            forest_wall(scene, c, d, cell + 1);
    }
}
#endif

#ifdef COMBAT_OFFLINE
typedef struct {
    int column, row, stride;
    float distance;
} DesertBlock;

typedef struct {
    unsigned count, water_count;
    bool overflow;
} SurfaceBatch;

static SurfaceVertex surface_vertices[DESERT_GROUND_VERTICES];

static void surface_vertex(SurfaceBatch *batch, const CameraPose *pose, ViewPoint p)
{
    const Vertex screen = project_view_vertex(pose, p, 0);
#ifdef COMBAT_DESKTOP
    surface_vertices[batch->count++] = (SDL_Vertex){{screen.x, screen.y}, {255, 255, 255, 255}, {p.u, p.v}};
#else
    surface_vertices[batch->count++] = (SurfaceVertex){screen.x, screen.y, screen.z, p.u, p.v};
#endif
}

static void surface_polygon(SurfaceBatch *batch, const CameraPose *pose, const Point *points, unsigned count,
                            float left, float top, float span, bool water)
{
    ViewPoint polygon[4], clipped[6];
    for (unsigned i = 0; i < count; ++i) {
        polygon[i] = view_point(pose, points[i]);
        const float u = fminf(1, fmaxf(0, (points[i].x - left) / span));
        const float v = fminf(1, fmaxf(0, (points[i].z - top) / span));
        // One block spans the three sand repeats; the atlas's last 16 rows hold the water swatch.
        polygon[i].u = water ? 0.5f : (0.5f + (DESERT_ATLAS_WIDTH - 1) * u) / DESERT_ATLAS_WIDTH;
        const float water_row = (DESERT_ATLAS_WIDTH + DESERT_ATLAS_HEIGHT) / 2.0f;
        polygon[i].v = (0.5f + (water ? water_row : (DESERT_ATLAS_WIDTH - 1) * v)) / DESERT_ATLAS_HEIGHT;
    }
    count = clip_near(polygon, count, pose->near, clipped);
    if (count < 3)
        return;
    const unsigned added = 3 * (count - 2);
    if (added > DESERT_GROUND_VERTICES - batch->count) {
        batch->overflow = true;
        return;
    }
    for (unsigned i = 1; i + 1 < count; ++i) {
        surface_vertex(batch, pose, clipped[0]);
        surface_vertex(batch, pose, clipped[i]);
        surface_vertex(batch, pose, clipped[i + 1]);
    }
    if (water)
        batch->water_count += added;
}

static void desert_surface_cell(SurfaceBatch *batch, const CameraPose *pose, const Point corners[4],
                                float left, float top, float span)
{
    const float waterline = DESERT_WATER_PC_Y / CAMERA_PC_UNITS_PER_WORLD;
    const Point triangles[2][3] = {{corners[0], corners[1], corners[2]}, {corners[0], corners[2], corners[3]}};
    for (unsigned i = 0; i < 2; ++i) {
        Point shore[4];
        unsigned count = desert_shore_polygon(triangles[i], waterline, false, shore);
        surface_polygon(batch, pose, shore, count, left, top, span, false);
        count = desert_shore_polygon(triangles[i], waterline, true, shore);
        surface_polygon(batch, pose, shore, count, left, top, span, true);
    }
}

static bool draw_desert_surface(const RenderSprite *atlas, const SurfaceBatch *batch)
{
    if (batch->overflow || !batch->count)
        return false;
#ifdef COMBAT_DESKTOP
    if (SDL_RenderGeometry(desktop_renderer, atlas->texture, surface_vertices, batch->count, NULL, 0) != 0)
        return false;
#else
    const size_t bytes = batch->count * sizeof(SurfaceVertex);
    SurfaceVertex *vertices = vita2d_pool_memalign(bytes, 16);
    if (!vertices)
        return false;
    memcpy(vertices, surface_vertices, bytes);
    vita2d_draw_array_textured(atlas->texture, SCE_GXM_PRIMITIVE_TRIANGLES, vertices, batch->count, 0xffffffff);
#endif
#ifdef COMBAT_HARNESS
    static unsigned peak, water_peak;
    if (batch->count > peak || batch->water_count > water_peak) {
        if (batch->count > peak)
            peak = batch->count;
        if (batch->water_count > water_peak)
            water_peak = batch->water_count;
        sprite_log("desert surface: 1 batch, %u vertices (%u water)\n", batch->count, batch->water_count);
    }
#endif
    return true;
}

// Full detail around the player, halving with distance from the block's nearest point.
static int desert_stride(const DesertMap *map, CombatVec player, int block_column, int block_row)
{
    const float left = desert_column_x(map, block_column * DESERT_BLOCK);
    const float right = desert_column_x(map, (block_column + 1) * DESERT_BLOCK);
    const float top = desert_row_z(map, block_row * DESERT_BLOCK);
    const float bottom = desert_row_z(map, (block_row + 1) * DESERT_BLOCK);
    const float dx = fmaxf(0, fmaxf(left - player.x, player.x - right));
    const float dz = fmaxf(0, fmaxf(top - player.z, player.z - bottom));
    const float distance = sqrtf(dx * dx + dz * dz);
    return distance < 8 ? 1 : distance < 40 ? 2 : distance < 90 ? 4 : 8;
}

static int snap(int along, int coarse)
{
    const int back = along % coarse;
    return back * 2 < coarse ? along - back : along + coarse - back;
}

// A vertex on an edge shared with a coarser block moves onto that block's nearest vertex, so no crack opens.
static Point desert_vertex(const DesertMap *map, const DesertBlock *block, const int neighbors[4], int column, int row)
{
    int u = column - block->column * DESERT_BLOCK, v = row - block->row * DESERT_BLOCK;
    if ((u == 0 || u == DESERT_BLOCK) && neighbors[u ? 1 : 0] > block->stride)
        v = snap(v, neighbors[u ? 1 : 0]);
    if ((v == 0 || v == DESERT_BLOCK) && neighbors[v ? 3 : 2] > block->stride)
        u = snap(u, neighbors[v ? 3 : 2]);
    column = block->column * DESERT_BLOCK + u;
    row = block->row * DESERT_BLOCK + v;
    return (Point){desert_column_x(map, column), map->height[column + row * DESERT_SIDE] / CAMERA_PC_UNITS_PER_WORLD,
                   desert_row_z(map, row)};
}

static unsigned desert_color(const Scene *scene, Point a, Point b, Point c, Point d, int column, int row, int stride)
{
    const float run = desert_column_x(scene->desert, column + stride) - desert_column_x(scene->desert, column);
    const float slope_x = (b.y - a.y + c.y - d.y) / (2 * run), slope_z = (d.y - a.y + c.y - b.y) / (2 * run);
    // Light from the upper west, so faces read apart without textures.
    const float lit = (0.5f * slope_x + 0.75f + 0.43f * slope_z) / sqrtf(slope_x * slope_x + slope_z * slope_z + 1);
    const bool checker = stride < 8 && ((column / 4 + row / 4) & 1);
    return shade(checker ? scene->palette->ground_b : scene->palette->ground_a,
                 (unsigned)(140 + 115 * fmaxf(0, fminf(1, lit))));
}

static void desert_block_ground(Scene *scene, const DesertBlock *block, const int neighbors[4], SurfaceBatch *batch)
{
    const DesertMap *map = scene->desert;
    const int stride = block->stride, cells = DESERT_BLOCK / stride;
    const float left = desert_column_x(map, block->column * DESERT_BLOCK);
    const float top = desert_row_z(map, block->row * DESERT_BLOCK);
    const float span = desert_column_x(map, (block->column + 1) * DESERT_BLOCK) - left;
    // Cells are emitted far to near along the view, for renderers without a depth test.
    const bool by_row = fabsf(scene->pose.forward.z) >= fabsf(scene->pose.forward.x);
    for (int i = 0; i < cells; ++i) {
        for (int j = 0; j < cells; ++j) {
            int u = by_row ? j : i, v = by_row ? i : j;
            u = scene->pose.forward.x > 0 ? cells - 1 - u : u;
            v = scene->pose.forward.z > 0 ? cells - 1 - v : v;
            const int column = block->column * DESERT_BLOCK + u * stride, row = block->row * DESERT_BLOCK + v * stride;
            Point corners[4];
            for (int k = 0; k < 4; ++k) {
                const int c = column + (k == 1 || k == 2 ? stride : 0), r = row + (k >= 2 ? stride : 0);
                corners[k] = desert_vertex(map, block, neighbors, c, r);
            }
            // The first and third corners are the mesh's own diagonal.
            if (batch)
                desert_surface_cell(batch, &scene->pose, corners, left, top, span);
            else
                quad(scene, corners[0], corners[1], corners[2], corners[3],
                     desert_color(scene, corners[0], corners[1], corners[2], corners[3], column, row, stride));
        }
    }
}

static bool desert_block_in_view(const Scene *scene, int block_column, int block_row)
{
    const DesertMap *map = scene->desert;
    float low = INFINITY, high = -INFINITY;
    for (int row = block_row * DESERT_BLOCK; row <= (block_row + 1) * DESERT_BLOCK; ++row) {
        for (int column = block_column * DESERT_BLOCK; column <= (block_column + 1) * DESERT_BLOCK; ++column) {
            const float height = map->height[column + row * DESERT_SIDE];
            low = fminf(low, height);
            high = fmaxf(high, height);
        }
    }
    const float left = desert_column_x(map, block_column * DESERT_BLOCK);
    const float top = desert_row_z(map, block_row * DESERT_BLOCK);
    const float half = (desert_column_x(map, (block_column + 1) * DESERT_BLOCK) - left) / 2;
    const float rise = (high - low) / (2 * CAMERA_PC_UNITS_PER_WORLD);
    const float radius = sqrtf(2 * half * half + rise * rise);
    const ViewPoint center =
        view_point(&scene->pose, (Point){left + half, low / CAMERA_PC_UNITS_PER_WORLD + rise, top + half});
    const float spread = CAMERA_WIDTH / 2.0f / scene->pose.focal;
    return center.depth + radius >= scene->pose.near &&
           fabsf(center.side) - radius <= (center.depth + radius) * spread;
}

static int compare_block_distance(const void *a, const void *b)
{
    const DesertBlock *left = a, *right = b;
    return (left->distance < right->distance) - (left->distance > right->distance);
}

static void desert_ground(Scene *scene, CombatVec player, SurfaceBatch *batch)
{
    static DesertBlock blocks[DESERT_BLOCKS * DESERT_BLOCKS];
    const DesertMap *map = scene->desert;
    unsigned count = 0;
    for (int row = 0; row < DESERT_BLOCKS; ++row) {
        for (int column = 0; column < DESERT_BLOCKS; ++column) {
            if (scene->perspective && !desert_block_in_view(scene, column, row))
                continue;
            const float x = desert_column_x(map, column * DESERT_BLOCK + DESERT_BLOCK / 2) - scene->pose.eye.x;
            const float z = desert_row_z(map, row * DESERT_BLOCK + DESERT_BLOCK / 2) - scene->pose.eye.z;
            blocks[count++] = (DesertBlock){column, row, desert_stride(map, player, column, row), x * x + z * z};
        }
    }
    qsort(blocks, count, sizeof blocks[0], compare_block_distance);
    static const int sides[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (unsigned i = 0; i < count; ++i) {
        int neighbors[4] = {0};
        for (unsigned side = 0; side < 4; ++side) {
            const int column = blocks[i].column + sides[side][0], row = blocks[i].row + sides[side][1];
            if (column >= 0 && column < DESERT_BLOCKS && row >= 0 && row < DESERT_BLOCKS)
                neighbors[side] = desert_stride(map, player, column, row);
        }
        desert_block_ground(scene, &blocks[i], neighbors, batch);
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
        if (queue_sprite(scene, &sprites[SPRITE_TREE], p, 0, 0.9f, 4.1f))
            continue;
        box(scene, p, 0, 0.22f, 2.5f, 0.22f, 0xff42749a);
        box(scene, p, 2, 0.9f, 1.4f, 0.9f, i % 2 ? 0xff416933 : 0xff507b42);
        box(scene, p, 3.4f, 0.52f, 0.7f, 0.52f, 0xff59824a);
    }
}

#ifdef COMBAT_OFFLINE
static void draw_desert_scenery(const Scene *scene, const Combat *game)
{
    static DesertProp props[DESERT_PROP_CAPACITY];
    static unsigned count, stage;
    static uint32_t seed;
    static bool placed;
    static const float heights[DESERT_PROP_KINDS] = {1.24f, 5.83f, 6.18f, 23.02f, 21.87f};
    unsigned resident = 0;
    for (unsigned kind = 0; kind < DESERT_PROP_KINDS; ++kind)
        resident += sprites[SPRITE_DESERT_PROP_FIRST + kind].texture != NULL;
    if (!resident)
        return;
    if (!placed || seed != game->forest_seed || stage != game->stage) {
        seed = game->forest_seed;
        stage = game->stage;
        count = desert_scenery_place(scene->desert, seed, stage, props);
        placed = true;
    }
    for (unsigned i = 0; i < count; ++i) {
        const DesertProp p = props[i];
        const RenderSprite *sprite = &sprites[SPRITE_DESERT_PROP_FIRST + p.kind];
        if (!sprite->texture)
            continue;
        const float height = heights[p.kind] * p.scale / CAMERA_PC_UNITS_PER_WORLD;
        queue_sprite(scene, sprite, (CombatVec){p.x, p.z}, 0,
            height * 0.5f * sprite->width / sprite->height, height);
    }
}
#endif

static unsigned enemy_color(const CombatEnemy *enemy)
{
    switch (enemy->kind) {
    case COMBAT_ENEMY_BOSS: return 0xffc84bd8;
    case COMBAT_ENEMY_GHOST: return 0xfff0f0f0;
    case COMBAT_ENEMY_GREATER_GHOST: return 0xffe8d6b0;
    case COMBAT_ENEMY_GHOST_PURPLE: return 0xffc8508c;
    case COMBAT_ENEMY_GHOST_RED: return 0xff3030e0;
    case COMBAT_ENEMY_SKELETON_KING: return 0xffa0a0a8;
    case COMBAT_ENEMY_GHOSTHAM: return 0xff70d0a0;
    case COMBAT_ENEMY_ZOMBIE: return 0xff607c55;
    case COMBAT_ENEMY_HEAD: return 0xff707ec3;
    case COMBAT_ENEMY_SKELETON: return 0xffd0dedc;
    case COMBAT_ENEMY_GHOUL: return 0xff775ca0;
    case COMBAT_ENEMY_SKELETON_ARMORED: return 0xff9b8a70;
    case COMBAT_ENEMY_MINIBOSS_GOLEM_SAND: return 0xffbc905b;
    case COMBAT_ENEMY_MINIBOSS_SCORPION: return 0xffaf5744;
    case COMBAT_ENEMY_OVERTIME_GHOST: return 0xffde68ed;
#ifdef COMBAT_OFFLINE
    case COMBAT_ENEMY_NORMAL: return 0xff4642f5;
    case COMBAT_ENEMY_GOBLIN_STRONG: return 0xff6137d8;
    case COMBAT_ENEMY_SLIME: return 0xff62d86a;
    case COMBAT_ENEMY_BEE: return 0xff30c8f0;
    case COMBAT_ENEMY_BOOMER_SPIDER: return 0xff3a4a9a;
    case COMBAT_ENEMY_GOLEM: return 0xff8a8f94;
    case COMBAT_ENEMY_GOBLIN_TANK: return 0xff2f6b3c;
    case COMBAT_ENEMY_MINIBOSS_GOLEM: return 0xff6f7a80;
    case COMBAT_ENEMY_MINIBOSS_PIG: return 0xffa08cf0;
#endif
    default: return enemy->hp > 1 ? 0xff6137d8 : 0xff4642f5;
    }
}

#ifdef COMBAT_OFFLINE
static void draw_crypt(Scene *scene, const Combat *game)
{
    const GraveyardCrypt *crypt = &game->crypt;
    const bool door_open = crypt->area == CRYPT_OUTDOOR ? game->keys >= COMBAT_COFFINS :
                           crypt->area != CRYPT_BOSS_ROOM || game->boss_defeated;
    box(scene, game->spawner, 0, 1.3f, 3.4f, 0.3f, 0xff5e5861);
    box(scene, (CombatVec){game->spawner.x, game->spawner.z + 0.32f}, 0.2f, 0.92f, 2.8f, 0.05f,
        door_open ? 0xff509e78 : 0xff343049);
    if (crypt->area == CRYPT_OUTDOOR) {
        for (unsigned i = 0; i < COMBAT_COFFINS; ++i)
            if (!(game->coffins_done & (1u << i)))
                box(scene, combat_encounter_position(game, i), 0, 0.5f, 0.45f, 1, 0xff75614b);
    } else if (crypt->area == CRYPT_TIMED) {
        box(scene, crypt->trigger, 0.01f, 3.9f, 0.04f, 0.25f, crypt->timer_started ? 0xff76665a : 0xff83daeb);
    } else if (crypt->area == CRYPT_BOSS_ROOM) {
        for (unsigned i = 0; i < CRYPT_LAMPS; ++i) {
            const CombatVec at = combat_crypt_lamp_position(i);
            const float charge = (float)crypt->lamps[i].charge / CRYPT_LAMP_CHARGE_TICKS;
            box(scene, at, 0, 0.65f, 1.2f, 0.65f, 0xff71615b);
            box(scene, at, 1.2f, 0.48f, 0.55f + charge, 0.48f, crypt->lamps[i].remaining ? 0xff67dbff : 0xff525675);
        }
        const float lava = combat_crypt_hazard_height(game, CRYPT_LAVA) - 1;
        if (lava > 0)
            box(scene, (CombatVec){60, 60}, 0, 9, lava, 9, 0xff267def);
        const float pillars = combat_crypt_hazard_height(game, CRYPT_PILLARS);
        const float objects = combat_crypt_hazard_height(game, CRYPT_RISING_OBJECTS);
        for (unsigned i = 0; i < 4; ++i) {
            const float x = i & 1 ? 70 : 50;
            const float z = i & 2 ? 70 : 50;
            box(scene, (CombatVec){x, z}, 0, 0.75f, 0.25f + pillars, 0.75f, 0xff8c8282);
            box(scene, (CombatVec){x, z + 4}, 0, 0.38f, 0.18f + objects, 0.38f, 0xff6d605c);
        }
        if (!combat_crypt_gate_open(game))
            for (int bar = -3; bar <= 3; ++bar)
                box(scene, (CombatVec){60 + bar * 0.55f, 26}, 0, 0.1f, 3.8f, 0.1f, 0xff898b91);
    }
}
#endif

#ifdef COMBAT_OFFLINE
static void draw_chests(Scene *scene, const Combat *game)
{
    if (game->crypt.area != CRYPT_OUTDOOR)
        return;
    for (unsigned i = 0; i < game->chest_count; ++i) {
        const CombatChest *chest = &game->chests[i];
        if (!chest->opened)
            box(scene, chest->position, 0, 0.6f, 0.7f, 0.45f, chest->free ? 0xff78d25a : 0xff2aa8e8);
    }
}

// A brown jar, taller when big; the Luck Tome's drop is a green cube.
static void draw_pots(Scene *scene, const Combat *game)
{
    if (game->crypt.area != CRYPT_OUTDOOR)
        return;
    for (unsigned i = 0; i < game->pot_count; ++i) {
        const CombatPot *pot = &game->pots[i];
        if (!pot->broken)
            box(scene, pot->position, 0, pot->big ? 0.45f : 0.28f, pot->big ? 0.8f : 0.45f, pot->big ? 0.45f : 0.28f, 0xff3a6aa8);
    }
    for (unsigned i = 0; i < game->pot_count; ++i)
        if (game->pots[i].health_at && game->ticks >= game->pots[i].health_at)
            box(scene, game->pots[i].position, 0.1f, 0.22f, 0.3f, 0.22f, 0xffb070ff);
    if (game->luck_drop_active)
        box(scene, game->luck_drop, 0.4f, 0.4f, 0.4f, 0.4f, 0xff50e070);
}

// A pillar over its zone; a spent shrine is left as a stump, green if it heals.
static void draw_shrines(Scene *scene, const Combat *game)
{
    if (game->crypt.area != CRYPT_OUTDOOR)
        return;
    for (unsigned i = 0; i < game->shrine_count; ++i) {
        const CombatShrine *shrine = &game->shrines[i];
        if (shrine->completed)
            box(scene, shrine->position, 0, 0.45f, 0.45f, 0.3f, shrine->heals ? 0xff5ac850 : 0xff6a6a6a);
        else
            box(scene, shrine->position, 0, 0.45f, 2.2f, 0.45f, shrine->golden ? 0xff30d0ff : 0xffd08c50);
    }
}

// A short post a kind; a used one is a stump.
static void draw_altars(Scene *scene, const Combat *game)
{
    static const uint32_t COLORS[ALTAR_KINDS] = {0xffe0a040, 0xffc0c0b0, 0xffb050d0, 0xff3030c0};
    for (unsigned i = 0; i < game->altar_count; ++i) {
        const CombatAltar *altar = &game->altars[i];
        box(scene, altar->position, 0, 0.6f, altar->used ? 0.3f : 1.4f, 0.6f, altar->used ? 0xff6a6a6a : COLORS[altar->kind]);
    }
}

// The charge of the shrine furthest along.
static void draw_charge(const Combat *game)
{
    float charge = 0;
    for (unsigned i = 0; i < game->shrine_count; ++i)
        if (!game->shrines[i].completed && game->shrines[i].progress > charge)
            charge = game->shrines[i].progress;
    if (charge <= 0)
        return;
    vita2d_draw_rectangle(330, 430, 300, 38, ink);
    vita2d_pgf_draw_text(font, 346, 456, paper, 0.8f, "Charging shrine");
    vita2d_draw_rectangle(500, 443, 114, 12, 0xff505050);
    vita2d_draw_rectangle(500, 443, 114 * charge, 12, accent);
}

static void draw_burgers(Scene *scene, const Combat *game)
{
    for (unsigned i = 0; i < BURGER_CAPACITY; ++i)
        if (game->burgers[i].until)
            box(scene, game->burgers[i].position, 0.1f, 0.3f, 0.3f, 0.25f, 0xff2a6ec8);
}

// Gold and the held items sit under the clock.
static void draw_loot(const Combat *game)
{
    enum { ROWS = 12 };
    vita2d_draw_rectangle(742, 66, 200, 32, ink);
    vita2d_pgf_draw_textf(font, 754, 88, paper, 0.8f, "Gold  %u", (unsigned)game->gold);
    unsigned held = 0;
    for (unsigned item = 0; item < ITEM_COUNT; ++item)
        held += game->items[item] != 0;
    if (!held)
        return;
    const unsigned rows = held > ROWS ? ROWS : held;
    vita2d_draw_rectangle(742, 102, 200, rows * 22 + 8, ink);
    unsigned row = 0;
    for (unsigned item = 0; item < ITEM_COUNT && row < rows; ++item) {
        if (!game->items[item])
            continue;
        const int y = 122 + (int)row * 22;
        if (row == ROWS - 1 && held > ROWS)
            vita2d_pgf_draw_textf(font, 754, y, paper, 0.7f, "+%u more", held - row);
        else
            vita2d_pgf_draw_textf(font, 754, y, paper, 0.7f, "%s x%u", loot_item(item)->name, game->items[item]);
        ++row;
    }
}
#endif

static void draw_spawner(Scene *scene, const Combat *game)
{
#ifdef COMBAT_OFFLINE
    if (game->map == PROGRESS_MAP_GRAVEYARD) {
        draw_crypt(scene, game);
        return;
    }
#endif
    if (game->portal_open) {
        const SpriteSlot slot = game->final_boss ? SPRITE_FINAL_PORTAL : SPRITE_PORTAL;
        if (queue_sprite(scene, &sprites[slot], game->spawner, 0, 1.1f, 3.5f))
            return;
        box(scene, game->spawner, 0, 1.1f, 0.3f, 1.1f, 0xff4a4a4a);
        box(scene, game->spawner, 0.3f, 0.8f, 3.2f, 0.12f, 0xfff0c040);
    } else if (!game->boss_spawned) {
#ifdef COMBAT_OFFLINE
        if (combat_has_final_portal(game) &&
            queue_sprite(scene, &sprites[SPRITE_FINAL_PORTAL], game->spawner, 0, 1.1f, 3.5f))
            return;
#endif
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

#ifdef COMBAT_OFFLINE
static void raised_ring(Scene *scene, CombatVec center, float outer, float floor, unsigned color)
{
    const float y = floor + 0.15f, inner = outer * 0.94f, step = 6.2831853f / 12;
    for (unsigned i = 0; i < 12; ++i) {
        const float ax = cosf(i * step), az = sinf(i * step);
        const float bx = cosf((i + 1) * step), bz = sinf((i + 1) * step);
        Point ring[4] = {{center.x + ax * outer, y, center.z + az * outer},
                         {center.x + ax * inner, y, center.z + az * inner},
                         {center.x + bx * inner, y, center.z + bz * inner},
                         {center.x + bx * outer, y, center.z + bz * outer}};
        // Forest keeps the ring at a fixed height; Desert lays it on the slope.
        for (unsigned k = 0; scene->desert && k < 4; ++k)
            ring[k].y += desert_surface(scene->desert, ring[k].x, ring[k].z);
        quad(scene, ring[0], ring[1], ring[2], ring[3], color);
    }
}

static void ground_ring(Scene *scene, CombatVec center, float outer, unsigned color)
{
    raised_ring(scene, center, outer, 0, color);
}
#endif

static bool draw_world(const Combat *game, const CombatView *view)
{
#ifndef COMBAT_OFFLINE
    sprites_load();
#endif
    world_sprite_count = 0;
#if defined(COMBAT_OFFLINE) && defined(COMBAT_HARNESS)
    desert_stats = (RenderDesertStats){0};
#endif
#ifdef COMBAT_DESKTOP
    static Vertex vertices[MAX_VERTICES];
#endif
    Scene scene = {
        .capacity = MAX_VERTICES,
        .zoom = game->benchmark ? 10.5f : 23,
        .center = game->player,
    };
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active)
        scene.camera_height = forest_surface(&game->forest, game->player.x, game->player.z);
#endif
#ifdef COMBAT_OFFLINE
    if (game->desert_active) {
        scene.desert = &game->desert;
        scene.camera_height = desert_surface(&game->desert, game->player.x, game->player.z);
    }
    scene.perspective = !game->benchmark;
    scene.clip = true;
    world_sprites_perspective = scene.perspective;
    if (scene.perspective)
        offline_pose(game, view, &scene.pose);
#else
    (void)view;
#endif
#ifdef COMBAT_OFFLINE
    bool textured_ground = false;
    const RenderSprite *atlas = &sprites[SPRITE_DESERT_SURFACE];
    if (scene.desert && scene.perspective && atlas->texture &&
        atlas->width == DESERT_ATLAS_WIDTH && atlas->height == DESERT_ATLAS_HEIGHT) {
        SurfaceBatch batch = {0};
        desert_ground(&scene, game->player, &batch);
        textured_ground = draw_desert_surface(atlas, &batch);
        if (textured_ground)
            scene.capacity -= DESERT_GROUND_VERTICES;
#ifdef COMBAT_HARNESS
        if (textured_ground) {
            desert_stats.textured_surface = true;
            desert_stats.terrain_vertices = batch.count - batch.water_count;
            desert_stats.water_vertices = batch.water_count;
        }
#endif
    }
#endif
#ifdef COMBAT_DESKTOP
    scene.vertices = vertices;
#else
    scene.vertices = vita2d_pool_memalign(scene.capacity * sizeof(Vertex), 16);
#endif
    if (!scene.vertices)
        return false;
#ifdef COMBAT_OFFLINE
    if (scene.desert) {
        scene.palette = game_palette(game);
        if (!textured_ground) {
            desert_ground(&scene, game->player, NULL);
#ifdef COMBAT_HARNESS
            desert_stats.terrain_vertices = scene.count;
#endif
        }
        if (scene.perspective && !game->final_boss)
            draw_desert_scenery(&scene, game);
    } else
#endif
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active) {
        scene.forest = &game->forest;
        scene.palette = game_palette(game);
        forest_ground(&scene);
    } else
#endif
        ground(&scene);
#ifdef COMBAT_OFFLINE
    scene.clip = false;
#endif
#ifdef COMBAT_DESKTOP
    unsigned first_box = scene.count;
#endif
    if (!has_terrain(&scene))
        trees(&scene);
    if (!game->benchmark)
        draw_spawner(&scene, game);
#ifdef COMBAT_OFFLINE
    if (!game->benchmark) {
        draw_chests(&scene, game);
        draw_pots(&scene, game);
        draw_altars(&scene, game);
        draw_shrines(&scene, game);
    }
    draw_burgers(&scene, game);
#endif
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->drops[i].active &&
            !queue_sprite(&scene, &sprites[SPRITE_XP], game->drops[i].position, 0.12f, 0.17f, 0.25f))
            box(&scene, game->drops[i].position, 0.12f, 0.17f, 0.25f, 0.17f, 0xfff0e243);
        if (!game->enemies[i].hp)
            continue;
        const bool boss = game->enemies[i].kind == COMBAT_ENEMY_BOSS;
        const unsigned kind = game->enemies[i].kind;
        const ActorSpriteSize legacy = {boss ? 1.1f : 0.31f, boss ? 3.2f : 0.95f};
#ifdef COMBAT_OFFLINE
        const ActorSpriteSize sprite_size = actor_sprite_size_enemy(game->enemies[i].kind);
        // A box as tall as a boss sprite is dropped whole at the camera's near plane, so boxes use the capped size.
        const ActorSpriteSize box_size = boss ? legacy : actor_graybox_size_enemy(game->enemies[i].kind);
#else
        const ActorSpriteSize sprite_size = legacy, box_size = legacy;
#endif
        if (kind >= sizeof enemy_sprites / sizeof enemy_sprites[0] || enemy_sprites[kind] >= SPRITE_COUNT ||
            !queue_sprite(&scene, &sprites[enemy_sprites[kind]], game->enemies[i].position, 0, sprite_size.half_width,
                sprite_size.height))
            box(&scene, game->enemies[i].position, 0, box_size.half_width, box_size.height,
                fminf(box_size.half_width, box_size.height), enemy_color(&game->enemies[i]));
    }
#ifdef COMBAT_FOREST_RUN
    if (has_terrain(&scene)) {
        for (unsigned i = 0; i < COMBAT_SHOT_CAPACITY; ++i) {
            const CombatShot *shot = &game->shots[i];
            if (!shot->ticks_left)
                continue;
            static const uint32_t shot_colors[WEAPON_COUNT] = {
                [WEAPON_FIRESTAFF] = 0xff2a7aff, [WEAPON_REVOLVER] = 0xff2bd7ff, [WEAPON_AXE] = 0xffb4b4b4,
                [WEAPON_BONE] = 0xffe6f4ff,      [WEAPON_BOW] = 0xff3ac06a,
            };
            const float size = shot->weapon == WEAPON_AXE ? 0.3f : 0.13f;
            if (shot->weapon != WEAPON_DAGGER)
                box(&scene, shot->position, 0.55f, size, 0.20f, size, shot_colors[shot->weapon]);
            else if (!queue_sprite(&scene, &sprites[SPRITE_DAGGER], shot->position, 0.55f, 0.13f, 0.20f))
                box(&scene, shot->position, 0.55f, 0.13f, 0.20f, 0.13f, 0xff8eeaff);
        }
    }
#endif
    const SpriteSlot slot = character_slot(game->character, false);
    const RenderSprite *player = slot < SPRITE_COUNT ? &sprites[slot] : NULL;
#ifdef COMBAT_DESKTOP
    if (fixture_sprite.texture)
        player = &fixture_sprite;
#endif
    const ActorSpriteSize player_size = actor_sprite_size_character(game->character ? game->character->name : NULL);
#ifdef COMBAT_OFFLINE
    const float lift = has_terrain(&scene) ? fmaxf(0, game->player_height - terrain_height(&scene, game->player)) : 0;
#else
    const float lift = 0;
#endif
    if (!queue_sprite(&scene, player, game->player, lift, player_size.half_width, player_size.height))
        box(&scene, game->player, lift, 0.38f, 1.35f, 0.38f, accent);
    if (scene.overflow)
        return false;
#ifdef COMBAT_DESKTOP
    // SDL draws back to front. Each box contributes a top and a front quad.
    qsort(vertices + first_box, (scene.count - first_box) / BOX_VERTICES, BOX_VERTICES * sizeof(Vertex), compare_depth);
#endif
#ifdef COMBAT_OFFLINE
    if (has_terrain(&scene) && game->shot_ticks && game->sword_radius > 0)
        ground_ring(&scene, game->shot_end, game->sword_radius, 0xff8eeaff);
    if (has_terrain(&scene) && game->blast_ticks)
        ground_ring(&scene, game->blast, game->blast_radius, 0xff2a7aff);
    for (unsigned i = 0; has_terrain(&scene) && game->cone.ticks && i < game->cone.count; ++i)
        raised_ring(&scene, game->cone.center[i], game->cone.radius[i],
                    scene.desert ? 0 : terrain_height(&scene, game->cone.center[i]), 0xff40c8ff);
#endif
    if (!has_terrain(&scene)) {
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
    return submitted;
}

static int compare_billboard_depth(const void *a, const void *b)
{
    const Billboard *left = a, *right = b;
    return (left->depth < right->depth) - (left->depth > right->depth);
}

static void draw_billboards(void)
{
    if (world_sprites_perspective)
        qsort(world_sprites, world_sprite_count, sizeof world_sprites[0], compare_billboard_depth);
    for (unsigned i = 0; i < world_sprite_count; ++i) {
        const Billboard *billboard = &world_sprites[i];
        draw_sprite(billboard->sprite, billboard->x, billboard->y, billboard->w, billboard->h);
#if defined(COMBAT_OFFLINE) && defined(COMBAT_HARNESS)
        ++desert_stats.billboards;
        desert_stats.scenery += billboard->sprite->scenery;
#endif
    }
}

static void panel_at(int x, int y, int width, int height, const char *title)
{
    vita2d_draw_rectangle(x, y, width, height, ink);
    vita2d_draw_rectangle(x, y, width, 4, accent);
    vita2d_pgf_draw_text(font, x + 32, y + 55, paper, 1.43f, title);
}

static void panel(const char *title)
{
    panel_at(196, 145, 568, 249, title);
}

#ifdef COMBAT_OFFLINE
// Each button shows its remaining charges and the gold the next use costs.
static void draw_level_up_actions(const Combat *game, const CombatView *view, int y)
{
    static const char *const names[LEVELUP_ACTIONS] = {"Reroll", "Skip", "Banish"};
    static const unsigned spent = 0xff77776e;
    for (unsigned i = 0; i < LEVELUP_ACTIONS; ++i) {
        const LevelupAction action = (LevelupAction)i;
        if (!combat_action_shown(game, action))
            continue;
        const unsigned color = view->choice == game->offer_count + i ? accent
                             : combat_action_ready(game, action) ? paper : spent;
        if (view->choice == game->offer_count + i)
            vita2d_draw_rectangle(214 + (int)i * 180, y - 14, 4, 18, accent);
        vita2d_pgf_draw_textf(font, 228 + (int)i * 180, y, color, 0.90f, "%s %u / %dg", names[i],
                              combat_action_charges(game, action), combat_action_price(game, action));
    }
}
#endif

#ifdef COMBAT_OFFLINE
static void list_footer(const CombatView *view, const char *hint)
{
    vita2d_pgf_draw_text(font, 72, 478, paper, 0.86f, hint);
    if (view->save_failed)
        vita2d_pgf_draw_text(font, 72, 500, accent, 0.82f, "Progress could not be saved");
}

static void draw_quests(const CombatView *view)
{
    panel_at(40, 32, 880, 480, "QUESTS");
    vita2d_pgf_draw_textf(font, 600, 87, paper, 0.90f, "%u / %u     Silver %u", view->list_row + 1, quest_count(),
                          view->progress.silver);
    const unsigned first = view->list_row - view->list_row % QUEST_PAGE_ROWS;
    for (unsigned i = first; i < first + QUEST_PAGE_ROWS && i < quest_count(); ++i) {
        const QuestRow quest = quest_row(&view->progress, i);
        const int y = 130 + (int)(i - first) * 54;
        const unsigned color = i == view->list_row ? accent : paper;
        char status[32] = "";
        if (quest.state == QUEST_CLAIMABLE)
            snprintf(status, sizeof status, "Ready to claim");
        else if (quest.state == QUEST_CLAIMED)
            snprintf(status, sizeof status, "Claimed");
        else if (quest.target)
            snprintf(status, sizeof status, "%u / %u", quest.value, quest.target);
        if (i == view->list_row)
            vita2d_draw_rectangle(56, y - 16, 4, 42, accent);
        vita2d_pgf_draw_text(font, 72, y, color, 0.82f, quest.description);
        vita2d_pgf_draw_textf(font, 72, y + 22, color, 0.76f, "%s: %s     %u silver", quest.reward_kind, quest.reward,
                              quest.silver);
        vita2d_pgf_draw_text(font, 720, y + 22, color, 0.76f, status);
    }
    list_footer(view, "Up / Down: Choose     Left / Right: Page     " CONFIRM ": Claim     " BACK ": Title");
}

static void draw_shop(const CombatView *view)
{
    for (unsigned i = 0; i < SHOP_ENTRY_COUNT; ++i) {
        const ShopRow row = shop_row(&view->progress, (ShopEntry)i);
        const int y = 144 + (int)i * 34;
        const unsigned color = i == view->list_row ? accent : paper;
        if (i == view->list_row)
            vita2d_draw_rectangle(56, y - 14, 4, 18, accent);
        vita2d_pgf_draw_text(font, 72, y, color, 0.80f, row.name);
        vita2d_pgf_draw_textf(font, 280, y, color, 0.80f, "Level %u / %u", row.level, row.max_level);
        if (row.state == SHOP_BUYABLE)
            vita2d_pgf_draw_textf(font, 460, y, color, 0.80f, "%u silver", row.price);
        else
            // A level the next quest still holds back reads as locked, not as the maximum.
            vita2d_pgf_draw_text(font, 460, y, color, 0.80f, row.level >= row.max_level ? "Max" : "Locked");
        if (row.refund)
            vita2d_pgf_draw_textf(font, 600, y, color, 0.80f, "Refund %u", row.refund);
        if (row.pending)
            vita2d_pgf_draw_text(font, 760, y, color, 0.80f, "Pending");
    }
    const ShopEntry entry = (ShopEntry)view->list_row;
    const ShopRow chosen = shop_row(&view->progress, entry);
    char prices[160];
    int length = snprintf(prices, sizeof prices, "Prices:");
    for (unsigned level = 0; level < chosen.max_level && length < (int)sizeof prices; ++level)
        length += snprintf(prices + length, sizeof prices - (size_t)length, " %u", shop_level_price(entry, level));
    vita2d_pgf_draw_text(font, 72, 410, paper, 0.76f, prices);
    const char *quest = chosen.requirement ? chosen.requirement : chosen.gate;
    vita2d_pgf_draw_textf(font, 72, 430, paper, 0.76f, "%s%s     %s", quest ? "Quest: " : "No quest",
                          quest ? quest : "", chosen.refundable ? "Refunds the last price" : "No refunds");
    if (chosen.pending)
        vita2d_pgf_draw_text(font, 72, 450, paper, 0.76f, chosen.pending);
}

static void draw_unlocks(const CombatView *view)
{
    static const char *const tabs[UNLOCK_SCREEN_TABS] = {"Characters", "Weapons", "Tomes", "Shop"};
    panel_at(40, 32, 880, 480, "UNLOCKS");
    vita2d_pgf_draw_textf(font, 720, 87, paper, 0.90f, "Silver %u", view->progress.silver);
    for (unsigned i = 0; i < UNLOCK_SCREEN_TABS; ++i)
        vita2d_pgf_draw_text(font, 72 + (int)i * 180, 114, view->unlock_tab == i ? accent : paper, 0.90f, tabs[i]);
    if (view->unlock_tab == SHOP_TAB) {
        draw_shop(view);
        list_footer(view, "Up / Down: Choose     Left / Right: Category     " CONFIRM ": Buy     " CLAIM
                          ": Refund     " BACK ": Title");
        return;
    }
    const UnlockTab tab = (UnlockTab)view->unlock_tab;
    const unsigned count = unlock_count(tab);
    const unsigned first = view->list_row - view->list_row % UNLOCK_PAGE_ROWS;
    if (count > UNLOCK_PAGE_ROWS)
        vita2d_pgf_draw_textf(font, 720, 114, paper, 0.80f, "Page %u / %u", first / UNLOCK_PAGE_ROWS + 1,
                              (count + UNLOCK_PAGE_ROWS - 1) / UNLOCK_PAGE_ROWS);
    for (unsigned i = first; i < first + UNLOCK_PAGE_ROWS && i < count; ++i) {
        const UnlockRow row = unlock_row(&view->progress, tab, i);
        const int y = 144 + (int)(i - first) * 21;
        const unsigned color = i == view->list_row ? accent : paper;
        if (i == view->list_row)
            vita2d_draw_rectangle(56, y - 14, 4, 18, accent);
        vita2d_pgf_draw_text(font, 72, y, color, 0.80f, row.name);
        if (row.state == CONTENT_BUYABLE)
            vita2d_pgf_draw_textf(font, 420, y, color, 0.80f, "%u silver", row.price);
        else
            vita2d_pgf_draw_text(font, 420, y, color, 0.80f, row.state == CONTENT_OWNED ? "Owned" : "Locked");
    }
    const UnlockRow chosen = unlock_row(&view->progress, tab, view->list_row);
    if (chosen.state == CONTENT_LOCKED && chosen.requirement)
        vita2d_pgf_draw_textf(font, 72, 448, paper, 0.80f, "Quest: %s", chosen.requirement);
    list_footer(view, "Up / Down: Choose     Left / Right: Category     " CONFIRM ": Buy     " BACK ": Title");
}
#endif

#ifdef COMBAT_OFFLINE
static void draw_weapons(const Combat *game)
{
    for (unsigned i = 0; game->weapon_count > 1 && i < game->weapon_count; ++i) {
        const WeaponKind kind = game->weapons[i].kind;
        const int y = HEIGHT - 28 - 26 * (int)(game->weapon_count - 1 - i);
        vita2d_draw_rectangle(18, y, 200, 24, ink);
        vita2d_pgf_draw_textf(font, 28, y + 18, paper, 0.7f, "%s  LV %u", combat_weapon(kind)->name,
                              game->upgrades.level[upgrade_for_weapon(kind)]);
    }
}
#endif

static void draw_ui(const Combat *game, const CombatView *view)
{
    if (view->screen == SCREEN_TITLE) {
#ifdef COMBAT_OFFLINE
        panel("MEGABONK OFFLINE PREVIEW");
        vita2d_pgf_draw_text(font, 228, 249, accent, 1, CONFIRM ": Play     " BACK ": Quit");
        vita2d_pgf_draw_text(font, 228, 271, accent, 0.90f, CLAIM ": Quests     " ACTION ": Unlocks");
#else
        panel("FOREST COMBAT");
#ifdef COMBAT_DESKTOP
        desktop_text(228, 249, accent, 1, "Enter: Play     B: Benchmark     Esc: Quit");
#else
        vita2d_pgf_draw_text(font, 228, 249, accent, 1, "Cross: Play     Triangle: Benchmark");
#endif
#endif
#ifdef COMBAT_DESKTOP
#ifdef COMBAT_OFFLINE
        desktop_text(228, 292, paper, 0.86f, "WASD: Move     Arrows: Look     Q/R: Turn");
        desktop_text(228, 310, paper, 0.86f, "Enter: Jump     E: Interact");
#else
        desktop_text(228, 292, paper, 0.86f, "WASD: Move     Arrows: Aim     E: Interact");
#endif
#else
#ifdef COMBAT_OFFLINE
        vita2d_pgf_draw_text(font, 228, 292, paper, 0.86f, "Left stick: Move     Right stick: Look     L / R: Turn");
        vita2d_pgf_draw_text(font, 228, 310, paper, 0.86f, "Cross: Jump     Square: Interact");
#else
        vita2d_pgf_draw_text(font, 228, 292, paper, 0.86f, "Left stick: Move     Right stick: Aim");
#endif
#endif
        vita2d_pgf_draw_text(font, 228, 328, paper, 0.86f, "Weapon fires automatically. Collect XP to upgrade.");
#ifdef COMBAT_FOREST_RUN
    } else if (view->screen == SCREEN_CHARACTER) {
        panel("CHOOSE CHARACTER");
#ifdef COMBAT_OFFLINE
        const CombatCharacter *character = COMBAT_CHARACTERS[view->character];
#ifdef COMBAT_HARNESS
        const bool tier_unlocked = true;
#else
        const bool tier_unlocked = forest_progress_slice_unlocked(&view->progress, view->map, view->tier);
#endif
        vita2d_pgf_draw_textf(font, 228, 235, accent, 1, "< %s >  /  %s", character->name, character->weapon.name);
        vita2d_pgf_draw_textf(font, 228, 261, paper, 0.86f, "%s Tier %u%s (L/R map, Up/Down)   Silver %u",
                             map_name(view->map), view->tier + 1, tier_unlocked ? "" : " locked", view->progress.silver);
        const UnlockRow gate = unlock_row(&view->progress, UNLOCK_TAB_CHARACTERS, view->character);
        if (gate.requirement && gate.state == CONTENT_OWNED)
            vita2d_pgf_draw_textf(font, 228, 286, paper, 0.86f, "%s owned", gate.name);
        else if (gate.state == CONTENT_BUYABLE)
            vita2d_pgf_draw_textf(font, 228, 286, accent, 0.86f, "%s locked: buy in Unlocks (%u silver)", gate.name,
                                  gate.price);
        else if (gate.state == CONTENT_LOCKED)
            vita2d_pgf_draw_textf(font, 228, 286, paper, 0.86f, "%s locked: %s", gate.name, gate.requirement);
        if (view->progress.unlocks & UNLOCK_DESERT)
            vita2d_pgf_draw_text(font, 228, 311, paper, 0.86f, "Desert quest complete");
        if (combat_view_can_enter(view))
            vita2d_pgf_draw_textf(font, 228, 335, paper, 0.86f, CONFIRM ": Enter %s     " BACK ": Title",
                                 map_name(view->map));
        else
            vita2d_pgf_draw_text(font, 228, 335, paper, 0.86f, BACK ": Title");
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
#ifdef COMBAT_OFFLINE
    } else if (view->screen == SCREEN_QUESTS) {
        draw_quests(view);
    } else if (view->screen == SCREEN_UNLOCKS) {
        draw_unlocks(view);
    } else if (view->paused) {
        panel("PAUSED");
        static const char *const choices[] = {"Resume", "Quit run"};
        for (unsigned i = 0; i < 2; ++i)
            vita2d_pgf_draw_text(font, 228, 249 + i * 40, view->pause_choice == i ? accent : paper, 1, choices[i]);
        vita2d_pgf_draw_text(font, 228, 352, paper, 0.90f, "Up / Down: Choose     " CONFIRM ": Confirm");
#endif
    } else if (game->phase == COMBAT_UPGRADE) {
        int hint_y = 436;
        bool banishing = false;
#ifdef COMBAT_OFFLINE
        banishing = view->banishing;
        bool actions = false;
        for (unsigned i = 0; i < LEVELUP_ACTIONS; ++i)
            actions |= combat_action_shown(game, (LevelupAction)i);
        if (actions)
            hint_y = 466;
#endif
        panel(banishing ? "BANISH AN UPGRADE" : "CHOOSE AN UPGRADE");
        vita2d_draw_rectangle(196, 394, 568, hint_y - 370, ink);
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
        const char *hint = "Up / Down: Choose     " CONFIRM ": Confirm";
#ifdef COMBAT_OFFLINE
        if (actions && !banishing)
            draw_level_up_actions(game, view, 430);
        if (banishing)
            hint = CONFIRM ": Banish     " CANCEL ": Cancel";
        else if (view->banish_refused)
            hint = "You cannot banish an upgrade you already have";
#endif
        vita2d_pgf_draw_text(font, 228, hint_y, paper, 0.90f, hint);
#ifdef COMBAT_OFFLINE
    } else if (game->phase == COMBAT_CHEST) {
        const ItemInfo *item = loot_item(game->offered_item);
        static const char *const rarity_names[ITEM_RARITIES] = {"Common", "Rare", "Epic", "Legendary"};
        panel("CHEST");
        vita2d_pgf_draw_textf(font, 228, 250, accent, 1, "%s   /   %s", item->name, rarity_names[item->rarity]);
        vita2d_pgf_draw_textf(font, 228, 290, paper, 0.90f, "Held: %u", game->items[game->offered_item]);
        vita2d_pgf_draw_text(font, 228, 340, paper, 0.90f, CONFIRM ": Take     " SECONDARY ": Leave");
    } else if (game->phase == COMBAT_SHRINE) {
        static const char *const rarity_names[RARITY_COUNT] = {"NEW", "Common", "Uncommon", "Rare", "Epic", "Legendary"};
        static const char *const titles[] = {"CHARGE SHRINE", "MOAI SHRINE", "BALANCE SHRINE"};
        static const char *const item_rarity_names[ITEM_RARITIES] = {"Common", "Rare", "Epic", "Legendary"};
        panel(titles[game->reward]);
        vita2d_draw_rectangle(196, 394, 568, 66, ink);
        for (unsigned i = 0; i < game->offer_count; ++i) {
            const CombatShrineOffer *offer = &game->shrine_offers[i];
            char reward[64];
            shrines_describe(game, i, reward, sizeof reward);
            const unsigned y = 242 + i * 62;
            const char *detail = game->reward == REWARD_BALANCE ? "Trade" :
                game->reward == REWARD_MOAI ? item_rarity_names[loot_item(offer->item)->rarity] : rarity_names[offer->rarity];
            vita2d_pgf_draw_text(font, 228, y, view->choice == i ? accent : paper, 1, reward);
            vita2d_pgf_draw_text(font, 228, y + 24, view->choice == i ? accent : paper, 0.82f, detail);
        }
        vita2d_pgf_draw_text(font, 228, 436, paper, 0.90f, "Up / Down: Choose     " CONFIRM ": Confirm");
#endif
    } else if (game->phase == COMBAT_EXITED) {
        panel("RUN COMPLETE");
        vita2d_pgf_draw_textf(font, 228, 250, accent, 1, "Level %u   /   %u defeated", game->level, game->kills);
        vita2d_pgf_draw_text(font, 228, 302, paper, 0.90f, CONFIRM ": Play again     " BACK ": Title");
    } else if (game->phase == COMBAT_DEFEAT) {
#ifdef COMBAT_OFFLINE
        if (game->boss_defeated && game->stage == game->tier) {
            char title[32];
            snprintf(title, sizeof title, "%s TIER %u CLEAR", map_name(game->map), game->tier + 1);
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
        {
            const SpriteSlot weapon = character_slot(game->character, true);
            if (weapon < SPRITE_COUNT && sprites[weapon].texture)
                draw_sprite(&sprites[weapon], 550, 26, 24, 24);
            vita2d_pgf_draw_textf(font, 30, 45, paper, 0.86f,
                                 "HP %u  SH %u   XP %d/%u   LV %u   %s   %sT%u-%u%s   Silver %u",
                                 game->health, (unsigned)game->shield, game->xp, combat_xp_to_next(game), game->level,
                                 game->character->weapon.name,
                                 game->map == PROGRESS_MAP_FOREST ? "" : map_tag(game->map), game->tier + 1, game->stage + 1,
                                 game->final_boss ? " FINAL" : "", game->silver);
            draw_weapons(game);
        }
#else
            vita2d_pgf_draw_textf(font, 30, 45, paper, 0.90f, "HP %u   XP %d/%u   LV %u   WIRELESS DAGGER",
                                 game->health, game->xp, combat_xp_to_next(game), game->level);
#endif
        else
#endif
            vita2d_pgf_draw_textf(font, 30, 45, paper, 0.90f, "HP %u   XP %d/%u   LV %u   DMG %u   SHOT %u TICKS",
                                 game->health, game->xp, combat_xp_to_next(game), game->level, game->damage, game->interval);
        char clock[16];
        combat_format_clock(combat_timer_ticks(game), clock, sizeof clock);
        vita2d_draw_rectangle(792, 16, 150, 44, ink);
        vita2d_pgf_draw_textf(font, 804, 45, game->final_swarm ? 0xff3030e0 : paper, 1, "%s%s",
                             game->final_swarm ? "SWARM " : "", clock);
        const char *prompt = combat_can_interact(game) ? ACTION ": Summon boss" :
            combat_can_exit(game) ? ACTION ": Enter portal" :
            game->portal_open ? "Boss defeated - portal open" :
            game->boss_defeated ? "Boss defeated - survive" : NULL;
#ifdef COMBAT_OFFLINE
        if (game->map == PROGRESS_MAP_GRAVEYARD && game->phase == COMBAT_PLAY) {
            if (game->crypt.area == CRYPT_OUTDOOR) {
                if (combat_near_coffin(game))
                    prompt = ACTION ": Open coffin";
                else if (combat_can_interact(game))
                    prompt = ACTION ": Enter DungeonDoor";
                else {
                    vita2d_draw_rectangle(18, 70, 190, 32, ink);
                    vita2d_pgf_draw_textf(font, 30, 92, paper, 0.8f, "Coffin keys  %u / %u", game->keys, COMBAT_COFFINS);
                    prompt = NULL;
                }
            } else if (combat_can_exit(game)) {
                prompt = game->crypt.area == CRYPT_BOSS_ROOM ? ACTION ": Leave boss room" : ACTION ": Leave crypt";
            } else if (game->crypt.area == CRYPT_BOSS_ROOM && !game->boss_defeated) {
                vita2d_draw_rectangle(18, 70, 230, 32, ink);
                vita2d_pgf_draw_textf(font, 30, 92, paper, 0.8f, "Ghost King shields  %u", combat_crypt_shields(game));
                prompt = "Stand by lamps to charge";
            } else {
                prompt = game->boss_defeated ? "Ghost King defeated" : NULL;
            }
        }
#endif
#ifdef COMBAT_OFFLINE
        if (game->forest_active)
            draw_loot(game);
        if (game->phase == COMBAT_PLAY && game->crypt.area == CRYPT_OUTDOOR)
            draw_charge(game);
        static const char *const ALTAR_PROMPTS[ALTAR_KINDS] = {
            ACTION ": Magnet shrine", ACTION ": Moai shrine", ACTION ": Balance shrine", ACTION ": Cursed shrine"};
        // A press pays the first of these in reach, so the prompt is set from the last.
        if (combat_near_luck_drop(game))
            prompt = ACTION ": Take the Luck Tome";
        if (combat_nearby_pot(game) >= 0)
            prompt = ACTION ": Break pot";
        const int altar = combat_nearby_altar(game);
        if (altar >= 0)
            prompt = ALTAR_PROMPTS[game->altars[altar].kind];
        const int chest = combat_nearby_chest(game);
        char chest_prompt[48];
        if (chest >= 0) {
            const int price = combat_chest_price(game, (unsigned)chest);
            if (price)
                snprintf(chest_prompt, sizeof chest_prompt, ACTION ": Open chest (%d gold)", price);
            else
                snprintf(chest_prompt, sizeof chest_prompt, ACTION ": Open free chest");
            prompt = chest_prompt;
        }
#endif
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
#ifdef COMBAT_OFFLINE
    sprites_sync(game);
#endif
#ifdef COMBAT_DESKTOP
    desktop_clear(game_palette(game)->sky);
    bool rendered = draw_world(game, view);
    if (rendered)
        draw_billboards();
    draw_ui(game, view);
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.submission_end = vr_time_us();
#endif
    return rendered;
}

void render_end(void)
{
    sprites_free();
}
#else
    SceGxmContext *ctx = vita2d_get_context();
#ifdef COMBAT_SPRITE_PROBE
    sprite_probe_submit_begin();
#endif
    vita2d_start_drawing();
    sceGxmSetFrontDepthFunc(ctx, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(ctx, SCE_GXM_DEPTH_WRITE_ENABLED);
    vita2d_set_clear_color(game_palette(game)->sky);
    vita2d_clear_screen();
    sceGxmSetFrontDepthFunc(ctx, SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    bool rendered = draw_world(game, view);
    sceGxmSetFrontDepthFunc(ctx, SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(ctx, SCE_GXM_DEPTH_WRITE_DISABLED);
    if (rendered)
        draw_billboards();
#ifdef COMBAT_SPRITE_PROBE
    sprite_probe_draw();
#endif
    draw_ui(game, view);
    vita2d_end_drawing();
#ifdef COMBAT_SPRITE_PROBE
    sprite_probe_submit_end();
#endif
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.submission_end = profile_timing.present_start = vr_time_us();
#endif
    vita2d_swap_buffers();
#ifdef COMBAT_SPRITE_PROBE
    sprite_probe_frame_end();
#endif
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
    sprites_free();
    vita2d_fini();
}
#endif
