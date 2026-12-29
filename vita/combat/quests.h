#ifndef COMBAT_QUESTS_H
#define COMBAT_QUESTS_H

#include "combat.h"

// Completes the quests the run's pending events satisfy and clears them; true if any completed.
bool quests_apply(ForestProgress *progress, Combat *game);

#endif
