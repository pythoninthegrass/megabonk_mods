#include "quests.h"

#include <stddef.h>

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
    CHONKPLATE_HEALTH = 500,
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

static bool tome(const Combat *game, UpgradeId id, unsigned level)
{
    return game->upgrades.level[id] >= level;
}

static bool turbo_socks(const Combat *game)
{
    return tome(game, UPGRADE_TOME_AGILITY, 5);
}

static bool battery(const Combat *game)
{
    return tome(game, UPGRADE_TOME_COOLDOWN, 5);
}

static bool leeching_crystal(const Combat *game)
{
    return tome(game, UPGRADE_TOME_REGEN, 8);
}

static bool echo_shard(const Combat *game)
{
    return tome(game, UPGRADE_TOME_XP, 8);
}

static bool turbo_skates(const Combat *game)
{
    return turbo_socks(game) && battery(game);
}

static bool sniper_rifle(const Combat *game)
{
    return tome(game, UPGRADE_TOME_PRECISION, 10);
}

static bool black_hole(const Combat *game)
{
    return tome(game, UPGRADE_TOME_KNOCKBACK, 10);
}

static bool megachad(const Combat *game)
{
    return tome(game, UPGRADE_TOME_DAMAGE, 7);
}

static bool chonkplate(const Combat *game)
{
    return game->max_health >= CHONKPLATE_HEALTH;
}

static bool always(const Combat *game)
{
    (void)game;
    return true;
}

static bool axe_at_ten(const Combat *game)
{
    return game->upgrades.level[UPGRADE_AXE] >= 10;
}

static bool twenty_pots(const Combat *game)
{
    return game->pots_broken >= 20;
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
    {"a_turboSocks", QUEST_EVENT_BUILD, turbo_socks},
    {"a_battery", QUEST_EVENT_BUILD, battery},
    {"a_leechingCrystal", QUEST_EVENT_BUILD, leeching_crystal},
    {"a_echoShard", QUEST_EVENT_BUILD, echo_shard},
    {"a_turboSkates", QUEST_EVENT_BUILD, turbo_skates},
    {"a_sniperRifle", QUEST_EVENT_BUILD, sniper_rifle},
    {"a_blackHole", QUEST_EVENT_BUILD, black_hole},
    {"a_megachad", QUEST_EVENT_BUILD, megachad},
    {"a_chonkplate", QUEST_EVENT_BUILD, chonkplate},
    {"a_durationTome", QUEST_EVENT_BUILD, axe_at_ten},
    {"a_xpTome", QUEST_EVENT_POT_BROKEN, twenty_pots},
    {"a_luckTome", QUEST_EVENT_LUCK_PICKUP, always},
};

static const char *const STAT_NAMES[RUN_STAT_COUNT] = {
    [RUN_STAT_KILLS] = "kills",
    [RUN_STAT_SKELETON_KILLS] = "skeletonKills",
    [RUN_STAT_GOBLIN_KILLS] = "goblinKills",
    [RUN_STAT_SIR_OOFIE_KILLS] = "sirOofieKills",
    [RUN_STAT_CL4NK_KILLS] = "cl4nkKills",
    [RUN_STAT_FINAL_BOSS_KILLS] = "finalBossKills",
    [RUN_STAT_STANDING_STILL_KILLS] = "standingStillKills",
    [RUN_STAT_SCORPION_MINIBOSS_KILLS] = "minibossScorpionKills",
    [RUN_STAT_CRITS] = "crits",
    [RUN_STAT_LIFESTEAL_HEALING] = "lifestealHealing",
    [RUN_STAT_ICE_CUBE_FREEZES] = "icecubeFreezes",
    [RUN_STAT_MOLDY_CHEESE_PROCS] = "moldyCheeseProcs",
    [RUN_STAT_KNIGHT_ARMOR_BLOCKED] = "damageReductionArmorAsKnight",
    [RUN_STAT_CHESTS_BOUGHT] = "chestsBought",
    [RUN_STAT_MAGNET_SHRINES] = "shrineSucc",
    [RUN_STAT_DEATHS] = "runs",
    [RUN_STAT_PROJECTILES] = "projectilesFired",
    [RUN_STAT_SWORD_KILLS] = "swordKills",
    [RUN_STAT_FIRE_KILLS] = "fireKills",
    [RUN_STAT_POISON_KILLS] = "poisonKills",
};

typedef struct {
    const char *id, *stat;
    unsigned target;
} CounterQuest;

static const CounterQuest COUNTERS[] = {
    {"a_bloodTome", "kills", 12500},
    {"a_revolver", "kills", 7500},
    {"a_calcium", "skeletonKills", 1000},
    {"a_ogre", "goblinKills", 15000},
    {"a_armorTome", "sirOofieKills", 5000},
    {"a_sluttyRocket", "cl4nkKills", 15000},
    {"a_energyCore", "finalBossKills", 2},
    {"a_idleJuice", "standingStillKills", 500},
    {"a_forbiddenJuice", "crits", 100},
    {"a_demonicBlade", "lifestealHealing", 350},
    {"a_frostwalker", "icecubeFreezes", 1000},
    {"a_amog", "moldyCheeseProcs", 50000},
    {"a_aegis", "damageReductionArmorAsKnight", 500},
    {"a_key", "chestsBought", 25},
    {"a_attractionTome", "shrineSucc", 8},
    {"a_cursedDoll", "runs", 10},
    {"a_quantityTome", "projectilesFired", 5000},
    {"a_poisonFlask", "minibossScorpionKills", 3},
    {"a_axe", "swordKills", 2000},
    {"a_brassKnuckles", "swordKills", 5000},
    {"a_dexecutioner", "swordKills", 12500},
    {"a_dragonfire", "fireKills", 4000},
    {"a_toxicBarrel", "poisonKills", 2000},
};

// These read the number of completed quests, their own included.
static const CounterQuest QUEST_COUNTS[] = {
    {"a_refresh", "questsCompleted", 20},    {"a_weaponSlots", "questsCompleted", 25},
    {"a_skip", "questsCompleted", 30},       {"a_tomeSlots", "questsCompleted", 35},
    {"a_banish", "questsCompleted", 40},     {"a_weaponSlots2", "questsCompleted", 45},
    {"a_tomeSlots2", "questsCompleted", 55},
};

const char *quests_recorded(unsigned index)
{
    const unsigned events = sizeof QUESTS / sizeof *QUESTS, counters = sizeof COUNTERS / sizeof *COUNTERS;
    if (index < events)
        return QUESTS[index].id;
    index -= events;
    if (index < counters)
        return COUNTERS[index].id;
    index -= counters;
    return index < sizeof QUEST_COUNTS / sizeof *QUEST_COUNTS ? QUEST_COUNTS[index].id : NULL;
}

static bool complete(ForestProgress *progress, const char *id)
{
    const uint32_t value = forest_progress_value(progress, PROGRESS_QUEST, id);
    return !(value & PROGRESS_QUEST_DONE) &&
           forest_progress_set_value(progress, PROGRESS_QUEST, id, value | PROGRESS_QUEST_DONE);
}

static bool reach(ForestProgress *progress, const CounterQuest *quests, unsigned count)
{
    bool completed = false;
    for (unsigned i = 0; i < count; ++i)
        if (forest_progress_stat(progress, quests[i].stat) >= (float)quests[i].target)
            completed |= complete(progress, quests[i].id);
    return completed;
}

static unsigned completed_quests(const ForestProgress *progress)
{
    unsigned count = 0;
    for (unsigned i = 0; i < progress->entry_count; ++i)
        count += progress->entries[i].kind == PROGRESS_QUEST && (progress->entries[i].value & PROGRESS_QUEST_DONE);
    return count;
}

bool quests_flush(ForestProgress *progress, Combat *game)
{
    if (!game->forest_active)
        return false;
    bool changed = false;
    for (unsigned i = 0; i < RUN_STAT_COUNT; ++i) {
        if (!game->run_stats[i])
            continue;
        const float total = forest_progress_stat(progress, STAT_NAMES[i]) + (float)game->run_stats[i];
        changed |= forest_progress_set_stat(progress, STAT_NAMES[i], total);
        game->run_stats[i] = 0;
    }
    changed |= reach(progress, COUNTERS, sizeof COUNTERS / sizeof *COUNTERS);
    // A quest count quest raises the count, so it can complete the next one.
    do {
        const float count = (float)completed_quests(progress);
        if (count != forest_progress_stat(progress, "questsCompleted"))
            changed |= forest_progress_set_stat(progress, "questsCompleted", count);
    } while (reach(progress, QUEST_COUNTS, sizeof QUEST_COUNTS / sizeof *QUEST_COUNTS));
    return changed;
}

bool quests_apply(ForestProgress *progress, Combat *game)
{
    const unsigned events = game->forest_active ? game->quest_events : 0;
    bool completed = false;
    game->quest_events = 0;
    for (unsigned i = 0; i < sizeof QUESTS / sizeof *QUESTS; ++i)
        if ((events & QUESTS[i].event) && QUESTS[i].met(game))
            completed |= complete(progress, QUESTS[i].id);
    return completed;
}
