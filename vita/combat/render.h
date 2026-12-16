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
#endif
    bool scattered;
#ifdef COMBAT_FOREST_RUN
    ForestProgress progress;
    bool save_failed;
#endif
} CombatView;

#ifdef COMBAT_FOREST_RUN
void combat_view_load_progress(CombatView *view);
#endif
#ifdef COMBAT_OFFLINE
bool combat_view_can_enter(const CombatView *view);
#endif

bool render_init(void);
bool render_frame(const Combat *game, const CombatView *view);
void render_end(void);

#endif
