#include "quests.h"

// Each condition matches the pinned build's AchievementTracker.
enum {
    CURSED_TOME_TICKS = 5 * 60 * COMBAT_HZ,
    SPEED_BOI_CURSES = 2,
    GAMER_GOGGLES_PERCENT = 10,
    BOSS_BUSTER_TICKS = 30 * COMBAT_HZ,
    TACTICAL_GLASSES_TICKS = 25 * COMBAT_HZ,
    AURA_TICKS = 2 * 60 * COMBAT_HZ,
    GHOST_TICKS = 60 * COMBAT_HZ,
    BOB_TICKS = 2 * 60 * COMBAT_HZ,
    SOUL_HARVESTER_TICKS = 6 * 60 * COMBAT_HZ,
};

static bool on(const Combat *game, ProgressMap map, unsigned stage)
{
    return game->map == map && game->stage == stage;
}

static bool forest_one(const Combat *game)
{
    return on(game, PROGRESS_MAP_FOREST, 0);
}

static bool forest_two(const Combat *game)
{
    return on(game, PROGRESS_MAP_FOREST, 1);
}

static bool forest_three(const Combat *game)
{
    return on(game, PROGRESS_MAP_FOREST, 2);
}

static bool desert_one(const Combat *game)
{
    return on(game, PROGRESS_MAP_DESERT, 0);
}

static bool desert_two(const Combat *game)
{
    return on(game, PROGRESS_MAP_DESERT, 1);
}

static bool cl4nk_on_forest_two(const Combat *game)
{
    return forest_two(game) && game->character == &COMBAT_CL4NK;
}

static bool desert_tier_two(const Combat *game)
{
    return game->map == PROGRESS_MAP_DESERT && game->tier == 1;
}

static bool quick_run(const Combat *game)
{
    return game->run_ticks <= CURSED_TOME_TICKS;
}

static bool unhurt(const Combat *game)
{
    return !game->hurt;
}

static bool cursed(const Combat *game)
{
    return game->boss_curses >= SPEED_BOI_CURSES;
}

static bool low_health(const Combat *game)
{
    return game->health * 100 <= game->max_health * GAMER_GOGGLES_PERCENT;
}

static bool bare(const Combat *game)
{
    unsigned items = 0;
    for (unsigned i = 0; i < ITEM_COUNT; ++i)
        items += game->items[i];
    return !items && !game->shrines_charged;
}

static bool quick_boss(const Combat *game)
{
    return game->run_ticks - game->boss_spawn_tick <= BOSS_BUSTER_TICKS;
}

static bool quick_miniboss(const Combat *game)
{
    return game->miniboss_kill_age <= TACTICAL_GLASSES_TICKS;
}

static bool untouched(const Combat *game)
{
    return game->run_ticks - game->hurt_tick > AURA_TICKS;
}

static bool swarm_ghost(const Combat *game)
{
    return game->swarm_ticks >= GHOST_TICKS;
}

static bool swarm_bob(const Combat *game)
{
    return game->swarm_ticks >= BOB_TICKS;
}

static bool swarm_soul(const Combat *game)
{
    return game->swarm_ticks >= SOUL_HARVESTER_TICKS;
}

static bool every_shrine(const Combat *game)
{
    return game->shrines_charged >= game->shrines_spawned;
}

static bool perfect_third_stage(const Combat *game)
{
    return game->stage > 1 && game->shrines_perfect >= game->shrines_spawned;
}

static bool always(const Combat *game)
{
    (void)game;
    return true;
}

// Each quest is checked only when the event that can complete it was raised.
static const struct {
    const char *id;
    unsigned event;
    bool (*met)(const Combat *);
} QUESTS[] = {
    {"a_clank", QUEST_EVENT_STAGE_BOSS, forest_one},
    {"a_robinette", QUEST_EVENT_STAGE_BOSS, forest_two},
    {"a_chadwell", QUEST_EVENT_STAGE_BOSS, forest_three},
    {"a_ninja", QUEST_EVENT_STAGE_BOSS, desert_one},
    {"a_vlad", QUEST_EVENT_STAGE_BOSS, desert_two},
    {"a_cursedTome", QUEST_EVENT_STAGE_BOSS, quick_run},
    {"a_holyBook", QUEST_EVENT_STAGE_BOSS, unhurt},
    {"a_speedBoi", QUEST_EVENT_STAGE_BOSS, cursed},
    {"a_gamerGoggles", QUEST_EVENT_STAGE_BOSS, low_health},
    {"a_heroSword", QUEST_EVENT_STAGE_BOSS, bare},
    {"a_desert", QUEST_EVENT_STAGE_ENTERED, cl4nk_on_forest_two},
    {"a_graveyard", QUEST_EVENT_GRAVE_BOSS, desert_tier_two},
    {"a_scythe", QUEST_EVENT_GHOST_BOSS, always},
    {"a_bossBuster", QUEST_EVENT_BOSS_KILLED, quick_boss},
    {"a_tacticalGlasses", QUEST_EVENT_MINIBOSS_KILLED, quick_miniboss},
    {"a_aura", QUEST_EVENT_TIMER, untouched},
    {"a_ghost", QUEST_EVENT_TIMER, swarm_ghost},
    {"a_bob", QUEST_EVENT_TIMER, swarm_bob},
    {"a_soulHarvester", QUEST_EVENT_TIMER, swarm_soul},
    {"a_suckyMagnet", QUEST_EVENT_SHRINE_CHARGED, every_shrine},
    {"a_chaosTome", QUEST_EVENT_SHRINE_CHARGED, perfect_third_stage},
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
