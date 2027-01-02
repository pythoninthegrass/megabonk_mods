#include "combat_internal.h"

#include <math.h>

// EnemyTargeting of the pinned build, in PC units; see "Target selection" in docs/vita-offline.md.
static const float FACING_WEIGHT = 0.2f, BEHIND_FACING = 0.2f, BEHIND_RANGE = 6, BEHIND_BONUS = 2, BOSS_BONUS = 0.5f;
static const float MIN_DISTANCE_SQUARED = 0.001f;
// CFGameSettings.random_enemy_targeting's default.
static const float RANDOM_TARGETING = 0.75f;
// Above the ground: a projectile's start, and the middle of an ordinary enemy and of a stage boss.
static const float MUZZLE_HEIGHT = 2.925f, ENEMY_CENTER = 2.7f, BOSS_CENTER = 8.7f;

typedef struct { float x, y, z; } Point;

static Point enemy_center(const Combat *game, unsigned slot)
{
    const CombatVec at = game->enemies[slot].position;
    const float center = game->enemies[slot].kind == COMBAT_ENEMY_BOSS ? BOSS_CENTER : ENEMY_CENTER;
    return (Point){at.x, combat_surface(game, at) + center / COMBAT_PC_UNITS_PER_WORLD_UNIT, at.z};
}

static Point muzzle(CombatVec from, float feet)
{
    return (Point){from.x, feet + MUZZLE_HEIGHT / COMBAT_PC_UNITS_PER_WORLD_UNIT, from.z};
}

static bool in_range(const Combat *game, unsigned slot, CombatVec from, float range)
{
    const float dx = game->enemies[slot].position.x - from.x, dz = game->enemies[slot].position.z - from.z;
    return game->enemies[slot].hp && dx * dx + dz * dz < range * range;
}

// Whether the ground leaves the line between two points clear.
static bool in_sight(const Combat *game, Point from, Point to)
{
    enum { SAMPLES = 48 };
    for (int i = 1; i < SAMPLES; ++i) {
        const float t = (float)i / SAMPLES;
        const CombatVec at = {from.x + (to.x - from.x) * t, from.z + (to.z - from.z) * t};
        if (from.y + (to.y - from.y) * t < combat_surface(game, at))
            return false;
    }
    return true;
}

// GetSmartEnemy 0x41D200, the default targeting mode.
static unsigned smart_enemy(const Combat *game, CombatVec from, float feet, float range, unsigned exclude)
{
    const Point start = muzzle(from, feet);
    unsigned best = COMBAT_CAPACITY;
    float highest = -INFINITY;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (i == exclude || !in_range(game, i, from, range))
            continue;
        const Point center = enemy_center(game, i);
        const float x = (center.x - start.x) * COMBAT_PC_UNITS_PER_WORLD_UNIT;
        const float y = (center.y - start.y) * COMBAT_PC_UNITS_PER_WORLD_UNIT;
        const float z = (center.z - start.z) * COMBAT_PC_UNITS_PER_WORLD_UNIT;
        const float squared = x * x + y * y + z * z;
        if (squared < MIN_DISTANCE_SQUARED)
            continue;
        const float distance = sqrtf(squared);
        const float facing = fmaxf(0, (x * game->facing.x + z * game->facing.z) / distance);
        float score = FACING_WEIGHT * facing + 1 / (1 + distance);
        if (facing < BEHIND_FACING && distance < BEHIND_RANGE)
            score += BEHIND_BONUS;
        if (combat_is_boss(game, i))
            score += BOSS_BONUS;
        if (score > highest && in_sight(game, start, center)) {
            highest = score;
            best = i;
        }
    }
    return best;
}

// GetRandomEnemy 0x41CEC0: from a random candidate on, the first one in sight.
static unsigned random_enemy(Combat *game, CombatVec from, float feet, float range, unsigned exclude)
{
    unsigned found[COMBAT_CAPACITY], count = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (in_range(game, i, from, range))
            found[count++] = i;
    if (!count)
        return COMBAT_CAPACITY;
    const unsigned first = upgrades_rng_below(&game->offense_rng, count);
    for (unsigned i = 0; i < count; ++i) {
        const unsigned slot = found[(first + i) % count];
        if (slot != exclude && in_sight(game, muzzle(from, feet), enemy_center(game, slot)))
            return slot;
    }
    return COMBAT_CAPACITY;
}

// GetEnemy 0x41CA60: the first shot of a volley is scored, and three in four of the later ones are random.
unsigned targeting_pick(Combat *game, CombatVec from, float feet, float range, unsigned index, unsigned exclude)
{
    if (index && floorf((index + 1) * RANDOM_TARGETING) > floorf(index * RANDOM_TARGETING))
        return random_enemy(game, from, feet, range, exclude);
    return smart_enemy(game, from, feet, range, exclude);
}
