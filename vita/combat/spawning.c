#include "combat_internal.h"

#include "content_tables.h"

#include <math.h>

// The pinned build's summoners; see "Ordinary enemy spawning" in docs/vita-offline.md.
enum { SPEND_TICKS = 2 * COMBAT_HZ, SWARM_SPEND_TICKS = COMBAT_HZ / 2, CYCLE_LIMIT = 200, SECOND_LIMIT = 500,
       DRAW_SECONDS = 60, WAVE_SECONDS = DRAW_SECONDS / 2, MINIBOSS_SLOW_SECONDS = 20, SWARM_TARGET = 240,
       SWARM_TARGET_PER_STAGE = 65, CRYPT_LIVE_LIMIT = 60 };
static const float ELITE_WEIGHT = 0.04f, ELITE_COST = 2, ELITE_CHANCE = 0.006f;

typedef struct {
    float cost, after, speed;
} EnemyCard;

#define CARD(id) {CONTENT_ENEMY_##id##_CREDIT_COST, CONTENT_ENEMY_##id##_SPAWN_AFTER, CONTENT_ENEMY_##id##_SPEED}
static const EnemyCard CARDS[COMBAT_ENEMY_KIND_COUNT] = {
    [COMBAT_ENEMY_NORMAL] = CARD(Goblin),
    [COMBAT_ENEMY_GOBLIN_STRONG] = CARD(GoblinStrong),
    [COMBAT_ENEMY_SLIME] = CARD(Slime),
    [COMBAT_ENEMY_BEE] = CARD(Bee),
    [COMBAT_ENEMY_BOOMER_SPIDER] = CARD(BoomerSpider),
    [COMBAT_ENEMY_GHOUL] = CARD(Ghoul),
    [COMBAT_ENEMY_SKELETON] = CARD(Skeleton),
    [COMBAT_ENEMY_SKELETON_ARMORED] = CARD(ArmoredSkeleton),
    [COMBAT_ENEMY_GOLEM] = CARD(Golem),
    [COMBAT_ENEMY_GOBLIN_TANK] = CARD(GoblinTank),
    [COMBAT_ENEMY_MINIBOSS_GOLEM] = CARD(MinibossGolem),
    [COMBAT_ENEMY_MINIBOSS_PIG] = CARD(MinibossPig),
    [COMBAT_ENEMY_MUMMY] = CARD(Mummy),
    [COMBAT_ENEMY_SCORPION] = CARD(Scorpion),
    [COMBAT_ENEMY_MINIBOSS_GOLEM_SAND] = CARD(MinibossGolemSand),
    [COMBAT_ENEMY_MINIBOSS_SCORPION] = CARD(MinibossScorpion),
    [COMBAT_ENEMY_GHOST] = CARD(Ghost),
    [COMBAT_ENEMY_ZOMBIE] = CARD(Zombie),
    [COMBAT_ENEMY_HEAD] = CARD(Head),
    [COMBAT_ENEMY_GREATER_GHOST] = CARD(GreaterGhost),
    [COMBAT_ENEMY_GHOST_PURPLE] = CARD(GhostPurple),
    [COMBAT_ENEMY_GHOST_RED] = CARD(GhostRed),
    [COMBAT_ENEMY_SKELETON_KING] = CARD(CalciumDad),
    [COMBAT_ENEMY_GHOSTHAM] = CARD(Ghostham),
};
#undef CARD

#define KIND(name) (1u << COMBAT_ENEMY_##name)
_Static_assert(COMBAT_ENEMY_KIND_COUNT <= 32, "kinds are kept as bits");
// The kinds still to draw when a stage starts, without its start card.
static const unsigned POOLS[] = {
    [PROGRESS_MAP_FOREST] = KIND(GOBLIN_STRONG) | KIND(SLIME) | KIND(BEE) | KIND(BOOMER_SPIDER) | KIND(GHOUL) |
                            KIND(SKELETON) | KIND(SKELETON_ARMORED) | KIND(GOLEM) | KIND(GOBLIN_TANK) |
                            KIND(MINIBOSS_GOLEM) | KIND(MINIBOSS_PIG),
    [PROGRESS_MAP_DESERT] = KIND(SCORPION) | KIND(MINIBOSS_GOLEM_SAND) | KIND(MINIBOSS_SCORPION),
    [PROGRESS_MAP_GRAVEYARD] = KIND(ZOMBIE) | KIND(HEAD) | KIND(SKELETON) | KIND(GHOUL) | KIND(SKELETON_ARMORED) |
                               KIND(GREATER_GHOST) | KIND(GHOST_PURPLE) | KIND(GHOST_RED) | KIND(SKELETON_KING) |
                               KIND(GHOSTHAM),
};
static const unsigned START_CARDS[] = {
    [PROGRESS_MAP_FOREST] = KIND(NORMAL),
    [PROGRESS_MAP_DESERT] = KIND(MUMMY),
    [PROGRESS_MAP_GRAVEYARD] = KIND(GHOST),
};

typedef struct {
    unsigned start, duration;
    CombatEnemyKind kind;
} TimedSwarm;

#define SWARM(stage, id, name) \
    {CONTENT_STAGE_##stage##_SWARM_##id##_SECONDS, CONTENT_STAGE_##stage##_SWARM_##id##_DURATION, COMBAT_ENEMY_##name}
static const TimedSwarm FOREST_SWARMS[3][2] = {
    {SWARM(Forest_1, Goblin, NORMAL), SWARM(Forest_1, GoblinStrong, GOBLIN_STRONG)},
    {SWARM(Forest_2, Goblin, NORMAL), SWARM(Forest_2, GoblinStrong, GOBLIN_STRONG)},
    {SWARM(Forest_3, Goblin, NORMAL), SWARM(Forest_3, GoblinStrong, GOBLIN_STRONG)},
};
static const TimedSwarm GRAVEYARD_SWARMS[] = {
    SWARM(Graveyard_1, Ghost, GHOST),
    SWARM(Graveyard_1, GreaterGhost, GREATER_GHOST),
    SWARM(Graveyard_1, GhostPurple, GHOST_PURPLE),
    SWARM(Graveyard_1, GhostRed, GHOST_RED),
};
#undef SWARM

float spawning_speed(CombatEnemyKind kind)
{
    return CARDS[kind].speed;
}

void spawning_start(Combat *game)
{
    game->spawning = (SpawnEconomy){.active = START_CARDS[game->map], .pool = POOLS[game->map], .pace = 1};
}

// BaseSummoner.GetMultiplier at Difficulty 0.
static float stage_multiplier(const Combat *game)
{
    return 1 + 0.4f * game->stage;
}

static float stage_seconds(const Combat *game)
{
    return (float)game->ticks / COMBAT_HZ;
}

// StageSummoner.GetNumTargetEnemies; MapData.stageDuration is 600 s on every map. Mathf.RoundToInt rounds half to even.
unsigned combat_target_enemies(const Combat *game)
{
    return (unsigned)lrintf((5 + 200 * fminf(stage_seconds(game) / 600, 1)) * stage_multiplier(game));
}

float combat_credit_rate(const Combat *game)
{
    unsigned live = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        live += game->enemies[i].hp && (game->spawn_flags[i] & SPAWN_ORDINARY);
    const float rate = (1 + 0.5f * stage_seconds(game) / 60) * stage_multiplier(game);
    return live >= combat_target_enemies(game) ? rate * 0.25f : rate;
}

// BaseSummoner.GetRandomCard: each kind has a normal card and an elite one; false when none is affordable.
static bool draw_card(Combat *game, unsigned kinds, float credits, CombatEnemyKind *kind, bool *elite)
{
    float total = 0;
    for (unsigned i = 0; i < COMBAT_ENEMY_KIND_COUNT; ++i)
        if (kinds & (1u << i))
            total += (CARDS[i].cost <= credits ? 1 : 0) + (CARDS[i].cost * ELITE_COST <= credits ? ELITE_WEIGHT : 0);
    if (total <= 0)
        return false;
    float roll = upgrades_rng_unit(&game->spawn_rng) * total;
    for (unsigned i = 0; i < COMBAT_ENEMY_KIND_COUNT; ++i) {
        if (!(kinds & (1u << i)) || CARDS[i].cost > credits)
            continue;
        // The last affordable card stands if rounding carries the roll past the sum.
        *kind = i;
        *elite = false;
        if (roll < 1)
            return true;
        roll -= 1;
        if (CARDS[i].cost * ELITE_COST > credits)
            continue;
        *elite = true;
        if (roll < ELITE_WEIGHT)
            return true;
        roll -= ELITE_WEIGHT;
    }
    return true;
}

static void spend_credits(Combat *game, CreditSummoner *summoner, unsigned kinds, unsigned origin)
{
    for (unsigned bought = 0; summoner->credits > 0 && summoner->spawned < SECOND_LIMIT && bought < CYCLE_LIMIT &&
                              game->live < COMBAT_CAPACITY; ++bought) {
        CombatEnemyKind kind = 0;
        bool elite = false;
        if (!draw_card(game, kinds, summoner->credits, &kind, &elite))
            return;
        summoner->credits -= CARDS[kind].cost * (elite ? ELITE_COST : 1);
        // Enemy.InitEnemy turns some plain spawns elite for free; no economy kind but Ghostham refuses.
        elite |= upgrades_rng_unit(&game->spawn_rng) < ELITE_CHANCE;
        combat_spawn(game, kind, origin | (elite ? SPAWN_ELITE : 0));
        ++summoner->spawned;
    }
}

// BaseSummoner.Tick, whose timers restart from zero and run at the summoner's pace.
static void tick_summoner(Combat *game, CreditSummoner *summoner, float pace, bool swarm)
{
    SpawnEconomy *economy = &game->spawning;
    summoner->give += pace;
    summoner->spend += pace;
    if (summoner->give >= COMBAT_HZ) {
        if (game->live < COMBAT_CAPACITY)
            summoner->credits += !swarm ? combat_credit_rate(game) :
                (SWARM_TARGET + SWARM_TARGET_PER_STAGE * game->stage) * CARDS[economy->swarm_kind].cost * 0.05f *
                    stage_multiplier(game);
        summoner->give = 0;
    }
    if (summoner->spend >= (swarm ? SWARM_SPEND_TICKS : SPEND_TICKS)) {
        if (swarm)
            spend_credits(game, summoner, 1u << economy->swarm_kind, SPAWN_SWARM);
        else
            spend_credits(game, summoner, game->ticks < economy->wave_until ? economy->wave : economy->active,
                          SPAWN_ORDINARY);
        summoner->spend = 0;
    }
    if (game->ticks % COMBAT_HZ == 0)
        summoner->spawned = 0;
}

void spawning_tick(Combat *game)
{
    SpawnEconomy *economy = &game->spawning;
    tick_summoner(game, &economy->ordinary, game->ticks < economy->pace_until ? economy->pace : 1, false);
    if (game->ticks < economy->swarm_until)
        tick_summoner(game, &economy->swarm, 1, true);
}

static void set_pace(Combat *game, float pace, unsigned seconds)
{
    game->spawning.pace = pace;
    game->spawning.pace_until = game->ticks + seconds * COMBAT_HZ;
}

// StageSummoner.AddEnemyToPoolAndPickNewCard: a drawn kind leaves the pool and runs alone for a while.
static void draw_new_kind(Combat *game)
{
    SpawnEconomy *economy = &game->spawning;
    const float budget = combat_credit_rate(game) * SPEND_TICKS / COMBAT_HZ;
    CombatEnemyKind eligible[COMBAT_ENEMY_KIND_COUNT];
    unsigned count = 0;
    for (unsigned i = 0; i < COMBAT_ENEMY_KIND_COUNT; ++i)
        if ((economy->pool & (1u << i)) && CARDS[i].cost <= budget && CARDS[i].after < stage_seconds(game))
            eligible[count++] = i;
    if (!count)
        return;
    const unsigned drawn = 1u << eligible[upgrades_rng_below(&game->spawn_rng, count)];
    economy->pool &= ~drawn;
    economy->active |= drawn;
    economy->wave = drawn;
    economy->wave_until = game->ticks + WAVE_SECONDS * COMBAT_HZ;
}

static bool start_forest_swarm(Combat *game, unsigned seconds)
{
    for (unsigned i = 0; i < sizeof FOREST_SWARMS[0] / sizeof FOREST_SWARMS[0][0]; ++i) {
        const TimedSwarm *swarm = &FOREST_SWARMS[game->stage][i];
        if (seconds != swarm->start)
            continue;
        game->spawning.swarm = (CreditSummoner){0};
        game->spawning.swarm_kind = swarm->kind;
        // SummonerController.EventSwarm ends the swarm a second before ordinary spawning resumes.
        game->spawning.swarm_until = game->ticks + (swarm->duration - 1) * COMBAT_HZ;
        set_pace(game, 0, swarm->duration);
        return true;
    }
    return false;
}

// Graveyard's swarms run at the preview's own pace, one enemy a second beside ordinary spawning.
static bool tick_graveyard_swarm(Combat *game, unsigned seconds)
{
    for (unsigned i = 0; i < sizeof GRAVEYARD_SWARMS / sizeof GRAVEYARD_SWARMS[0]; ++i) {
        const TimedSwarm *swarm = &GRAVEYARD_SWARMS[i];
        if (seconds < swarm->start || seconds >= swarm->start + swarm->duration)
            continue;
        combat_spawn(game, swarm->kind, 0);
        return true;
    }
    return false;
}

void spawning_timeline(Combat *game, bool miniboss)
{
    SpawnEconomy *economy = &game->spawning;
    const unsigned seconds = game->ticks / COMBAT_HZ;
    if (miniboss)
        set_pace(game, 0.25f, MINIBOSS_SLOW_SECONDS);
    bool swarm = game->ticks < economy->swarm_until;
    if (game->map == PROGRESS_MAP_FOREST)
        swarm |= start_forest_swarm(game, seconds);
    else if (game->map == PROGRESS_MAP_GRAVEYARD)
        swarm |= tick_graveyard_swarm(game, seconds);
    // An interval that ends on an event passes without a draw.
    if (seconds < economy->last_draw + DRAW_SECONDS)
        return;
    economy->last_draw = seconds;
    if (!miniboss && !swarm)
        draw_new_kind(game);
}

// The Normal crypt earns no credits on the PC; the preview keeps a steady spawn of the active kinds there.
void spawning_crypt(Combat *game)
{
    if (game->live >= CRYPT_LIVE_LIMIT)
        return;
    unsigned kinds = game->spawning.active, skip = game->spawn_index % (unsigned)__builtin_popcount(kinds);
    while (skip--)
        kinds &= kinds - 1;
    combat_spawn(game, (CombatEnemyKind)__builtin_ctz(kinds), 0);
}
