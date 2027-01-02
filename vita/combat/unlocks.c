#include "unlocks.h"

#include "content_data.h"
#include "quests.h"
#include "upgrades.h"

#include <string.h>

// Content IDs in the preview's own order: by character index, and by upgrade for tomes.
static const char *const CHARACTER_IDS[COMBAT_CHARACTER_COUNT] = {"SirOofie", "Fox", "Cl4nk"};
static const struct {
    const char *id;
    UpgradeId upgrade;
} WEAPONS[] = {
    {"Sword", UPGRADE_SWORD},
    {"FireStaff", UPGRADE_FIRESTAFF},
    {"Revolver", UPGRADE_REVOLVER},
    {"Axe", UPGRADE_AXE},
    {"Bone", UPGRADE_BONE},
    {"Bow", UPGRADE_BOW},
}, TOMES[] = {
    {"Agility", UPGRADE_TOME_AGILITY},       {"Cooldown", UPGRADE_TOME_COOLDOWN},
    {"Damage", UPGRADE_TOME_DAMAGE},         {"Evasion", UPGRADE_TOME_EVASION},
    {"Golden", UPGRADE_TOME_GOLDEN},         {"Health", UPGRADE_TOME_HEALTH},
    {"Knockback", UPGRADE_TOME_KNOCKBACK},   {"Precision", UPGRADE_TOME_PRECISION},
    {"ProjectileSpeed", UPGRADE_TOME_PROJECTILE_SPEED},
    {"Regeneration", UPGRADE_TOME_REGEN},    {"Shield", UPGRADE_TOME_SHIELD},
    {"Silver", UPGRADE_TOME_SILVER},         {"Size", UPGRADE_TOME_SIZE},
    {"Xp", UPGRADE_TOME_XP},                 {"Armor", UPGRADE_TOME_ARMOR},
    {"Attraction", UPGRADE_TOME_ATTRACTION}, {"Blood", UPGRADE_TOME_BLOOD},
    {"Chaos", UPGRADE_TOME_CHAOS},           {"Duration", UPGRADE_TOME_DURATION},
    {"Luck", UPGRADE_TOME_LUCK},             {"Quantity", UPGRADE_TOME_QUANTITY},
    {"Thorns", UPGRADE_TOME_THORNS},
};

// What a catalog entry says about buying it.
typedef struct {
    ProgressKind kind;
    const char *id, *name, *quest;
    int price;
    bool enabled;
} Content;

#define FIND(table, wanted, out)                                        \
    for (unsigned i = 0; i < table##_COUNT; ++i)                        \
        if (!strcmp(table[i].id, wanted)) {                             \
            (out).quest = table[i].quest;                               \
            (out).price = table[i].price;                               \
            (out).enabled = table[i].enabled;                           \
        }

static const ContentQuest *find_quest(const char *id)
{
    for (unsigned i = 0; i < CONTENT_QUESTS_COUNT; ++i)
        if (!strcmp(CONTENT_QUESTS[i].id, id))
            return &CONTENT_QUESTS[i];
    return NULL;
}

const char *quest_description(const char *id)
{
    const ContentQuest *quest = find_quest(id);
    return quest ? quest->description : NULL;
}

static Content content(UnlockTab tab, unsigned index)
{
    Content found = {0};
    if (tab == UNLOCK_TAB_CHARACTERS) {
        found = (Content){.kind = PROGRESS_CHARACTER, .id = CHARACTER_IDS[index],
                          .name = COMBAT_CHARACTERS[index]->name};
        FIND(CONTENT_CHARACTERS, found.id, found)
    } else if (tab == UNLOCK_TAB_WEAPONS) {
        found = (Content){.kind = PROGRESS_WEAPON, .id = WEAPONS[index].id,
                          .name = upgrade_name(WEAPONS[index].upgrade)};
        FIND(CONTENT_WEAPONS, found.id, found)
    } else {
        found = (Content){.kind = PROGRESS_TOME, .id = TOMES[index].id, .name = upgrade_name(TOMES[index].upgrade)};
        FIND(CONTENT_TOMES, found.id, found)
    }
    return found;
}

unsigned unlock_count(UnlockTab tab)
{
    if (tab == UNLOCK_TAB_CHARACTERS)
        return COMBAT_CHARACTER_COUNT;
    return tab == UNLOCK_TAB_WEAPONS ? sizeof WEAPONS / sizeof *WEAPONS : sizeof TOMES / sizeof *TOMES;
}

// The shipped price is the serialized one times 1.75, rounded half to even.
static unsigned shop_price(int serialized)
{
    const unsigned quarters = (unsigned)serialized * 7, whole = quarters / 4, rest = quarters % 4;
    return whole + (rest > 2 || (rest == 2 && (whole & 1)));
}

UnlockRow unlock_row(const ForestProgress *progress, UnlockTab tab, unsigned index)
{
    const Content item = content(tab, index);
    const ContentQuest *quest = item.quest ? find_quest(item.quest) : NULL;
    UnlockRow row = {.name = item.name, .price = shop_price(item.price),
                     .requirement = quest ? quest->description : NULL};
    if (!item.enabled ||
        (item.quest && !(forest_progress_value(progress, PROGRESS_QUEST, item.quest) & PROGRESS_QUEST_DONE)))
        row.state = CONTENT_LOCKED;
    else if (!row.price || (forest_progress_value(progress, item.kind, item.id) & PROGRESS_OWNED))
        row.state = CONTENT_OWNED;
    else
        row.state = CONTENT_BUYABLE;
    return row;
}

bool unlock_buy(ForestProgress *progress, UnlockTab tab, unsigned index)
{
    if (index >= unlock_count(tab))
        return false;
    const UnlockRow row = unlock_row(progress, tab, index);
    const Content item = content(tab, index);
    if (row.state != CONTENT_BUYABLE || progress->silver < row.price ||
        !forest_progress_set_value(progress, item.kind, item.id,
                                   forest_progress_value(progress, item.kind, item.id) | PROGRESS_OWNED))
        return false;
    progress->silver -= row.price;
    return true;
}

unsigned unlock_weapon_slots(const ForestProgress *progress)
{
    const uint32_t level = forest_progress_value(progress, PROGRESS_SHOP, "Weapons");
    const unsigned extra = UPGRADE_WEAPON_SLOTS - UPGRADE_WEAPON_BASE_SLOTS;
    return UPGRADE_WEAPON_BASE_SLOTS + (level < extra ? level : extra);
}

// The Dagger and Shotgun have no row: the preview cannot complete their quests, so it always offers them.
uint32_t unlock_locked_upgrades(const ForestProgress *progress)
{
    uint32_t locked = 0;
    for (unsigned i = 0; i < unlock_count(UNLOCK_TAB_WEAPONS); ++i)
        if (unlock_row(progress, UNLOCK_TAB_WEAPONS, i).state != CONTENT_OWNED)
            locked |= UINT32_C(1) << WEAPONS[i].upgrade;
    for (unsigned i = 0; i < unlock_count(UNLOCK_TAB_TOMES); ++i)
        if (unlock_row(progress, UNLOCK_TAB_TOMES, i).state != CONTENT_OWNED)
            locked |= UINT32_C(1) << TOMES[i].upgrade;
    return locked;
}

static QuestState quest_state(const ForestProgress *progress, const char *id)
{
    const uint32_t value = forest_progress_value(progress, PROGRESS_QUEST, id);
    if (value & PROGRESS_QUEST_CLAIMED)
        return QUEST_CLAIMED;
    return value & PROGRESS_QUEST_DONE ? QUEST_CLAIMABLE : QUEST_OPEN;
}

// The reward the pinned build pays by difficulty.
static unsigned quest_silver(const ContentQuest *quest)
{
    return 1u << (quest->difficulty & 3);
}

unsigned quest_count(void)
{
    unsigned count = 0;
    while (quests_recorded(count))
        ++count;
    return count;
}

QuestRow quest_row(const ForestProgress *progress, unsigned index)
{
    const ContentQuest *quest = NULL;
    QuestState state = QUEST_CLAIMABLE;
    for (; !quest && state <= QUEST_CLAIMED; ++state)
        for (unsigned i = 0; quests_recorded(i); ++i)
            if (quest_state(progress, quests_recorded(i)) == state && !index--) {
                quest = find_quest(quests_recorded(i));
                break;
            }
    if (!quest)
        return (QuestRow){.id = "", .description = "", .reward_kind = "", .reward = ""};
    QuestRow row = {.id = quest->id, .description = quest->description, .reward_kind = quest->reward_kind,
                    .reward = quest->reward_name, .state = quest_state(progress, quest->id),
                    .silver = quest_silver(quest)};
    if (*quest->stat && quest->target > 0) {
        const float value = forest_progress_stat(progress, quest->stat);
        row.target = (unsigned)quest->target;
        row.value = row.state != QUEST_OPEN || value >= (float)row.target ? row.target : (unsigned)value;
    }
    return row;
}

bool quest_claim(ForestProgress *progress, const char *id)
{
    const ContentQuest *quest = find_quest(id);
    if (!quest || quest_state(progress, id) != QUEST_CLAIMABLE ||
        !forest_progress_set_value(progress, PROGRESS_QUEST, id, PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED))
        return false;
    forest_progress_add_silver(progress, quest_silver(quest));
    return true;
}
