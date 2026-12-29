#ifndef COMBAT_QUESTS_H
#define COMBAT_QUESTS_H

#include "combat.h"

// The ID of each quest the preview can complete, NULL past the last.
const char *quests_recorded(unsigned index);
// Completes the quests the run's pending events satisfy and clears them; true if any completed.
bool quests_apply(ForestProgress *progress, Combat *game);
// Moves the run's counts into the saved stats and completes what they reach; true if the record changed.
bool quests_flush(ForestProgress *progress, Combat *game);

#endif
