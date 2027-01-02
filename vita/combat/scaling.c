#include "combat_internal.h"

#include <math.h>

// The pinned build's Tier 1 enemy scaling at Difficulty 0; see "Forest Tier 1 enemy scaling" in docs/vita-offline.md.
static const float HEALTH_TIER = 0.8f, DAMAGE_TIER = 0.75f, SPEED_TIER = 0.85f;
static const float HEALTH_PER_MINUTE = 0.1f, DAMAGE_PER_MINUTE = 0.028f, SPEED_PER_MINUTE = 0.025f;
static const float ELITE_HEALTH = 10, ELITE_DAMAGE = 1.5f, SWARM_HEALTH = 1.3f, SWARM_SPEED = 1.2f;
static const float CURSE_HEALTH = 0.16f, MAX_HEALTH = 4294967040.0f;
static const float MINIBOSS_HEALTH[] = {3, 9, 20, 40};

bool scaling_active(const Combat *game)
{
    return game->forest_active && game->map == PROGRESS_MAP_FOREST && !game->tier;
}

// MyTime.difficultyTimer, which a boss kill's jump of the stage clock does not move.
static float run_minutes(const Combat *game)
{
    return (float)game->run_ticks / COMBAT_HZ / 60;
}

static float swarm_minutes(const Combat *game)
{
    return (float)game->swarm_ticks / COMBAT_HZ / 60;
}

// EnemyStats.GetHp, then the spawner's own factors, rounded up because every hit deals whole points.
float scaling_health(const Combat *game, float base, unsigned flags)
{
    if (!scaling_active(game))
        return base;
    float factor = 1 + HEALTH_PER_MINUTE * run_minutes(game) + (powf(4, swarm_minutes(game)) - 1);
    if (flags & SPAWN_ELITE)
        factor *= ELITE_HEALTH;
    float health = base * HEALTH_TIER * factor;
    if (flags & SPAWN_MINIBOSS) {
        const int event = __builtin_popcount(game->miniboss_events) - 1;
        health *= event < 0 ? MINIBOSS_HEALTH[0] : event > 3 ? 1 : MINIBOSS_HEALTH[event];
    }
    if (flags & (SPAWN_MINIBOSS | SPAWN_BOSS))
        health *= 1 + CURSE_HEALTH * game->boss_curses;
    if (flags & SPAWN_SWARM)
        health *= SWARM_HEALTH;
    return ceilf(fminf(health, MAX_HEALTH));
}

// EnemyStats.GetDamage, read at each hit.
float scaling_damage(const Combat *game, float base, unsigned flags)
{
    if (!scaling_active(game))
        return base;
    const float factor = 1 + DAMAGE_PER_MINUTE * run_minutes(game) + (powf(2, swarm_minutes(game)) - 1);
    return base * DAMAGE_TIER * factor * (flags & SPAWN_ELITE ? ELITE_DAMAGE : 1);
}

// EnemyStats.GetSpeed: capped at 90, and from 12 minutes of final swarm by 6 more a minute up to 250.
float scaling_speed(const Combat *game, float base, unsigned flags)
{
    if (!scaling_active(game))
        return base;
    const float swarm = swarm_minutes(game);
    const float cap = swarm < 12 ? 90 : fminf(90 + 6 * (swarm - 12), 250);
    const float factor = 1 + SPEED_PER_MINUTE * run_minutes(game) + fminf(0.5f * (powf(4, swarm) - 1), 20);
    return fminf(base * SPEED_TIER * factor, cap) * (flags & SPAWN_SWARM ? SWARM_SPEED : 1);
}
