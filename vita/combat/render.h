#ifndef COMBAT_RENDER_H
#define COMBAT_RENDER_H

#include "combat.h"

#ifdef COMBAT_FOREST_RUN
#include "forest_progress.h"
#ifdef COMBAT_OFFLINE
#include "unlocks.h"
#endif
#endif

typedef enum {
    SCREEN_TITLE,
    SCREEN_BENCHMARK,
    SCREEN_RUN,
#ifdef COMBAT_FOREST_RUN
    SCREEN_CHARACTER,
#endif
#ifdef COMBAT_OFFLINE
    SCREEN_QUESTS,
    SCREEN_UNLOCKS,
#endif
} CombatScreen;

#ifdef COMBAT_OFFLINE
enum { QUEST_PAGE_ROWS = 6, UNLOCK_PAGE_ROWS = 14 };
// The unlock screen's shop tab follows the content categories.
enum { SHOP_TAB = UNLOCK_TAB_COUNT, UNLOCK_SCREEN_TABS };
#endif

typedef struct {
    CombatScreen screen;
    unsigned count, choice;
#ifdef COMBAT_OFFLINE
    unsigned character, tier;
    ProgressMap map;
    float yaw;
    // Degrees away from CAMERA_PITCH_DEFAULT, so a zeroed view has the start pitch.
    float pitch_offset;
    bool paused;
    unsigned pause_choice;
    // The level-up menu is picking an offer to banish, or has just refused one.
    bool banishing, banish_refused;
    // The cursor on the quest and unlock screens, and the unlock screen's category.
    unsigned list_row, unlock_tab;
    // Seconds still to wait for silver; it outlives a run, as the stock game's clock does.
    float silver_wait;
#endif
    bool scattered;
#ifdef COMBAT_FOREST_RUN
    ForestProgress progress;
    bool save_failed;
#ifdef COMBAT_OFFLINE
    // Completed quests are waiting for the next save point.
    bool progress_dirty;
#endif
#endif
} CombatView;

#ifdef COMBAT_FOREST_RUN
void combat_view_load_progress(CombatView *view);
#endif
#ifdef COMBAT_OFFLINE
bool combat_view_can_enter(const CombatView *view);
bool render_world_to_screen(const Combat *game, const CombatView *view, float x, float y, float z, float *sx, float *sy);
#ifdef COMBAT_HARNESS
typedef struct {
    unsigned billboards, scenery, terrain_vertices, water_vertices;
    bool textured_surface;
} RenderDesertStats;

RenderDesertStats render_desert_stats(void);
#endif
#endif

bool render_init(void);
bool render_frame(const Combat *game, const CombatView *view);
void render_end(void);

#if defined(COMBAT_DESKTOP) && defined(COMBAT_OFFLINE)
// Fixture queries: which slots hold a texture, how many uploads there were, and the slot an enemy draws.
bool render_sprite_resident(const char *slot);
unsigned render_sprite_uploads(void);
const char *render_enemy_sprite(CombatEnemyKind kind);
#endif

#endif
