#ifndef COMBAT_SWEEP_H
#define COMBAT_SWEEP_H

#include "combat.h"

#ifdef COMBAT_DESKTOP
static inline bool sweep_active(void) { return false; }
static inline void sweep_cancel(void) {}
static inline const char *sweep_status(void) { return ""; }
#else
void sweep_memory_baseline(void);
bool sweep_start(Combat *game, bool gate);
bool sweep_active(void);
void sweep_cancel(void);
void sweep_update(Combat *game);
#ifdef COMBAT_FOREST_RUN
void sweep_forest_begin(void);
void sweep_forest_sample(void);
void sweep_forest_end(const Combat *game);
#endif
const char *sweep_status(void);
#endif

#endif
