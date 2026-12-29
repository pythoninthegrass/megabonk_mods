#ifndef COMBAT_RENDER_H
#define COMBAT_RENDER_H

#include "combat.h"

#ifdef COMBAT_FOREST_RUN
#include "forest_progress.h"
#endif

typedef enum {
    SCREEN_TITLE,
    SCREEN_BENCHMARK,
    SCREEN_RUN,
#ifdef COMBAT_FOREST_RUN
    SCREEN_CHARACTER,
#endif
} CombatScreen;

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
