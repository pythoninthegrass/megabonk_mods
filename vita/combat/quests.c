#include "quests.h"

static bool clank(const Combat *game)
{
    return game->map == PROGRESS_MAP_FOREST && game->stage == 0;
}

static bool desert(const Combat *game)
{
    return game->map == PROGRESS_MAP_FOREST && game->stage == 1 && game->character == &COMBAT_CL4NK;
}

static bool graveyard(const Combat *game)
{
    return game->map == PROGRESS_MAP_DESERT && game->tier == 1;
}

// Each quest is checked only when the event that can complete it was raised.
static const struct {
    const char *id;
    unsigned event;
    bool (*met)(const Combat *);
} QUESTS[] = {
    {"a_clank", QUEST_EVENT_STAGE_BOSS, clank},
    {"a_desert", QUEST_EVENT_STAGE_ENTERED, desert},
    {"a_graveyard", QUEST_EVENT_GRAVE_BOSS, graveyard},
};

bool quests_apply(ForestProgress *progress, Combat *game)
{
    const unsigned events = game->forest_active ? game->quest_events : 0;
    bool completed = false;
    game->quest_events = 0;
    for (unsigned i = 0; i < sizeof QUESTS / sizeof *QUESTS; ++i) {
        if (!(events & QUESTS[i].event) || !QUESTS[i].met(game))
            continue;
        const uint32_t value = forest_progress_value(progress, PROGRESS_QUEST, QUESTS[i].id);
        if (!(value & PROGRESS_QUEST_DONE) &&
            forest_progress_set_value(progress, PROGRESS_QUEST, QUESTS[i].id, value | PROGRESS_QUEST_DONE))
            completed = true;
    }
    return completed;
}
