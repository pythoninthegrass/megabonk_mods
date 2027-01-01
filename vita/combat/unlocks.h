#ifndef COMBAT_UNLOCKS_H
#define COMBAT_UNLOCKS_H

#include "forest_progress.h"

typedef enum { UNLOCK_TAB_CHARACTERS, UNLOCK_TAB_WEAPONS, UNLOCK_TAB_TOMES, UNLOCK_TAB_COUNT } UnlockTab;
typedef enum { CONTENT_LOCKED, CONTENT_BUYABLE, CONTENT_OWNED } ContentState;

typedef struct {
    const char *name;
    // The quest that gates the content, described; NULL for free content.
    const char *requirement;
    unsigned price;
    ContentState state;
} UnlockRow;

// In list order.
typedef enum { QUEST_CLAIMABLE, QUEST_OPEN, QUEST_CLAIMED } QuestState;

typedef struct {
    const char *id, *description, *reward_kind, *reward;
    QuestState state;
    // Counter quests only; a zero target has nothing to count.
    unsigned value, target, silver;
} QuestRow;

unsigned unlock_count(UnlockTab tab);
UnlockRow unlock_row(const ForestProgress *progress, UnlockTab tab, unsigned index);
bool unlock_buy(ForestProgress *progress, UnlockTab tab, unsigned index);
// Bit per UpgradeId that an offer may not introduce.
unsigned unlock_weapon_slots(const ForestProgress *progress);
uint32_t unlock_locked_upgrades(const ForestProgress *progress);

// The catalog text of a quest, or NULL for an unknown ID.
const char *quest_description(const char *id);
unsigned quest_count(void);
QuestRow quest_row(const ForestProgress *progress, unsigned index);
bool quest_claim(ForestProgress *progress, const char *id);

#endif
