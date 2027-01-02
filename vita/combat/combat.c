#include "combat.h"
#ifdef COMBAT_OFFLINE
#include "combat_internal.h"
#endif

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef COMBAT_OFFLINE
#include "content_tables.h"
#endif

static CombatVec subtract(CombatVec a, CombatVec b)
{
    return (CombatVec){a.x - b.x, a.z - b.z};
}

static float length_squared(CombatVec v)
{
    return v.x * v.x + v.z * v.z;
}

static CombatVec scale(CombatVec v, float factor)
{
    return (CombatVec){v.x * factor, v.z * factor};
}

static void advance(CombatVec *p, CombatVec direction, float amount)
{
    p->x += direction.x * amount;
    p->z += direction.z * amount;
}

static const float PLAYER_SPEED = 0.1f;

float combat_axis(uint8_t raw)
{
    const int offset = (int)raw - 128;
    if (offset < -16)
        return (offset + 16) / 112.0f;
    if (offset > 16)
        return (offset - 16) / 111.0f;
    return 0;
}

static const float BASE_INTERVAL = 18;
static const float PICKUP_UNITS_PER_STAT = 0.15f;
static const unsigned MIN_INTERVAL = 6;

#ifdef COMBAT_OFFLINE
enum { SHIELD_DELAY_TICKS = 6 * COMBAT_HZ, MAX_VITAL = 50000, MAX_REGEN_PER_MINUTE = 3000 };
// MyPlayer.enemyAttackCooldown (0.3 s); PlayerHealth.damageCooldown (0.15 s, refusing while over 0.1 s);
// and the 0.15 s contact block of MyPlayer.OnDamage, which lasts 0.18 s in play.
enum { CONTACT_COOLDOWN_TICKS = COMBAT_HZ * 3 / 10, HIT_WINDOW_TICKS = COMBAT_HZ * 15 / 100,
       HIT_WINDOW_OPEN_TICKS = COMBAT_HZ / 10, CONTACT_BLOCK_TICKS = 11 };

// PlayerHealth.Heal: whole points only, and nothing at full health or after death.
void combat_heal(Combat *game, float amount)
{
    const float total = amount + game->heal_leftover;
    const unsigned whole = (unsigned)total;
    game->heal_leftover = total - whole;
    if (game->health > 0 && game->health < game->max_health)
        game->health = game->max_health - game->health > whole ? game->health + whole : game->max_health;
}

// PlayerHealth.UpdateMaxValues, with OnLevelUp's flat MaxHealth bonus equal to the PC level, which starts at 0.
static void update_vitals(Combat *game)
{
    game->quest_events |= QUEST_EVENT_BUILD;
    const float level_bonus = game->level - 1;
    // An Addition on maximum health, such as Beer's, takes its share of the level bonus.
    const float health = upgrades_stat(&game->upgrades, game->character, STAT_MAX_HEALTH) +
                         level_bonus * (1 + game->upgrades.item_addition[STAT_MAX_HEALTH]);
    const float shield = upgrades_stat(&game->upgrades, game->character, STAT_SHIELD);
    const float regen = upgrades_stat(&game->upgrades, game->character, STAT_HEALTH_REGEN);
    const unsigned previous = game->max_health;
    game->max_health = (unsigned)fminf(MAX_VITAL, fmaxf(1, health));
    game->max_shield = (unsigned)fminf(MAX_VITAL, fmaxf(0, shield));
    game->health = game->health < game->max_health ? game->health : game->max_health;
    game->shield = fminf(game->shield, game->max_shield);
    if (game->max_health > previous)
        combat_heal(game, game->max_health - previous);
    if (regen != game->health_regen) {
        game->health_regen = regen;
        game->regen_ticks = 0;
    }
}

static void refresh_stats(Combat *game);
#ifdef COMBAT_FOREST_RUN
#ifdef COMBAT_OFFLINE
static void stop_attacks(Combat *game);
static void reset_weapons(Combat *game);
#endif
#endif

// BeefyRing and SpikyShield sample the health and armor they scale with.
void combat_refresh_items(Combat *game, bool sample)
{
    loot_apply(&game->upgrades, game->items, &game->loot);
    update_vitals(game);
    if (sample) {
        game->loot.max_health = game->max_health;
        game->loot.armor = upgrades_stat_raw(&game->upgrades, game->character, STAT_ARMOR);
        loot_apply(&game->upgrades, game->items, &game->loot);
    }
    refresh_stats(game);
}

// PlayerHealth.Tick: stolen health, then regeneration, then the shield.
static void tick_vitals(Combat *game)
{
    if (game->lifesteal_pending > 0) {
        game->run_stats[RUN_STAT_LIFESTEAL_HEALING] += (unsigned)game->lifesteal_pending;
        combat_heal(game, game->lifesteal_pending);
        game->lifesteal_pending = 0;
    }
    const float regen = fabsf(game->health_regen);
    const unsigned per_minute = (unsigned)fminf(regen, MAX_REGEN_PER_MINUTE);
    if (per_minute) {
        const float interval = 60.0f * COMBAT_HZ / per_minute;
        if (++game->regen_ticks >= interval) {
            game->regen_ticks -= interval;
            game->regen_value += regen / per_minute;
            const float whole = floorf(game->regen_value);
            game->regen_value -= whole;
            combat_heal(game, whole);
        }
    }
    if (game->run_ticks >= game->shield_ready_tick && game->shield < game->max_shield)
        game->shield = fminf(game->max_shield, game->shield + fmaxf(2.5f * game->health_regen, 25) / COMBAT_HZ);
}

static void retaliate(Combat *game, unsigned attacker);

// What every hit that lands does: the hurt time, the shield or health it costs, the items that answer, and the defeat.
static void land_damage(Combat *game, float reduced, bool shielded)
{
    game->shield_ready_tick = game->run_ticks + SHIELD_DELAY_TICKS;
    game->hurt = true;
    game->hurt_tick = game->run_ticks;
    if (shielded && game->shield > 0)
        game->shield = floorf(fmaxf(0, game->shield - reduced));
    else
        game->health = (unsigned)fmaxf(0, game->health - reduced);
    triggers_survive(game);
    triggers_damaged(game);
    if (!game->health)
        game->phase = COMBAT_DEFEAT;
}

// DamageUtility.GetPlayerDamage then PlayerHealth.Damage: evasion, armor, then a shield takes the whole hit.
static void damage_player(Combat *game, float damage, bool evadable, unsigned attacker)
{
    // CanTakeDamage refuses every source before any roll, item or shield.
    if (game->hit_cooldown > HIT_WINDOW_OPEN_TICKS)
        return;
    triggers_damage_called(game);
    if (evadable && upgrades_rng_unit(&game->defense_rng) <=
                        upgrades_stat(&game->upgrades, game->character, STAT_EVASION)) {
        triggers_evaded(game);
        return;
    }
    if (triggers_time_frozen(game))
        return;
    const float armor = upgrades_stat(&game->upgrades, game->character, STAT_ARMOR);
    float reduced = triggers_immune(game) ? 0 : fmaxf(1, (1 - armor) * damage);
    if (reduced > 0 && triggers_reflect(game, attacker, reduced))
        reduced = 0;
    // PlayerHealth.Retaliate answers before the damage lands, and only an enemy.
    if (attacker < COMBAT_CAPACITY)
        retaliate(game, attacker);
    if (reduced <= 0)
        return;
    // Only an enemy hit opens the window, and only a contact hit is modeled as one.
    if (attacker < COMBAT_CAPACITY) {
        game->hit_cooldown = HIT_WINDOW_TICKS;
        game->contact_block = CONTACT_BLOCK_TICKS;
    }
    if (game->character == &COMBAT_SIR_OOFIE && damage > reduced)
        game->run_stats[RUN_STAT_KNIGHT_ARMOR_BLOCKED] += (unsigned)(damage - reduced);
    land_damage(game, reduced, true);
}

// PlayerHealth.OnEnemyDamaged: the whole part of Lifesteal, plus one on a roll of the fraction.
static void steal_health(Combat *game)
{
    const float lifesteal = upgrades_stat(&game->upgrades, game->character, STAT_LIFESTEAL);
    if (lifesteal <= 0 || game->health >= game->max_health)
        return;
    const float whole = floorf(lifesteal);
    game->lifesteal_pending += whole + (upgrades_rng_unit(&game->defense_rng) < lifesteal - whole);
}
#endif

#ifdef COMBAT_FOREST_RUN
static void sync_weapons(Combat *game);
#endif

static void refresh_stats(Combat *game)
{
#ifdef COMBAT_FOREST_RUN
    sync_weapons(game);
#endif
    const float attack_speed = upgrades_stat(&game->upgrades, game->character, STAT_ATTACK_SPEED);
    const unsigned interval = (unsigned)lroundf(BASE_INTERVAL / attack_speed);
    game->interval = interval < MIN_INTERVAL ? MIN_INTERVAL : interval;
    const float radius = upgrades_stat(&game->upgrades, game->character, STAT_PICKUP_RANGE) * PICKUP_UNITS_PER_STAT;
    game->pickup_radius_squared = radius * radius;
#ifdef COMBAT_OFFLINE
    update_vitals(game);
#endif
}

static void initialize(Combat *game)
{
    const uint32_t seed = game->rng.state;
    // Cleared in place: the struct is too large for a temporary on the Vita stack.
    memset(game, 0, sizeof *game);
    game->character = &COMBAT_TONY_MCZOOM;
    game->aim = (CombatVec){0, -1};
    game->spawner = (CombatVec){0, -14};
    game->damage = 1;
    game->health = 6;
    game->level = 1;
    game->rng.state = seed;
    upgrades_init(&game->upgrades);
    refresh_stats(game);
#ifdef COMBAT_OFFLINE
    game->health = game->max_health;
    game->defense_rng.state = seed ^ 0x5bd1e995u;
    game->offense_rng.state = seed ^ 0x27d4eb2fu;
    game->loot_rng.state = seed ^ 0x6c8e9cf5u;
    game->proc_rng.state = seed ^ 0x9e3779b9u;
    game->shrine_rng.state = seed ^ 0x85ebca6bu;
    game->pot_rng.state = seed ^ 0x165667b1u;
    game->shield_ready_tick = SHIELD_DELAY_TICKS;
#endif
}

void combat_seed(Combat *game, uint32_t seed)
{
    game->rng.state = seed;
}

static void open_upgrade_menu(Combat *game)
{
    game->phase = COMBAT_UPGRADE;
    const float luck = upgrades_stat(&game->upgrades, game->character, STAT_LUCK);
    game->offer_count = upgrades_roll(&game->upgrades, &game->rng, luck, game->offers);
}

#ifdef COMBAT_OFFLINE
// XpUtility.Init: a running float sum of each level's cost, rounded half to even.
unsigned combat_xp_table(unsigned level)
{
    const float rate = 1.065f;
    float total = 0;
    for (unsigned i = 1; i <= level; ++i)
        total += i == 1 ? 7.0f : powf((float)i, rate) * rate * 5 + 5;
    return (unsigned)lrintf(total);
}
#endif

unsigned combat_xp_to_next(const Combat *game)
{
#ifdef COMBAT_OFFLINE
    return combat_xp_table(game->level) - combat_xp_table(game->level - 1);
#else
    (void)game;
    return COMBAT_XP_PER_LEVEL;
#endif
}

static void gain_level(Combat *game)
{
#ifdef COMBAT_OFFLINE
    const int cost = (int)combat_xp_to_next(game);
    game->xp = game->xp > cost ? game->xp - cost : 0;
#else
    game->xp = 0;
#endif
    ++game->level;
    refresh_stats(game);
}

static void open_menu_if_due(Combat *game)
{
    while (game->xp >= (int)combat_xp_to_next(game)) {
        open_upgrade_menu(game);
        if (game->offer_count)
            return;
        // Nothing left to offer: the level is gained without a menu.
        game->phase = COMBAT_PLAY;
        gain_level(game);
    }
}

// Surplus XP pays for the next level before the run resumes.
static void finish_level_up(Combat *game)
{
    gain_level(game);
    game->phase = COMBAT_PLAY;
#ifdef COMBAT_OFFLINE
    open_menu_if_due(game);
#endif
}

#ifdef COMBAT_OFFLINE
static unsigned *charges_of(Combat *game, LevelupAction action)
{
    return action == ACTION_REROLL ? &game->refreshes : action == ACTION_SKIP ? &game->skips : &game->banishes;
}

unsigned combat_action_charges(const Combat *game, LevelupAction action)
{
    return action == ACTION_REROLL ? game->refreshes : action == ACTION_SKIP ? game->skips : game->banishes;
}

// LevelupScreen.GetShopToolPrice.
int combat_action_price(const Combat *game, LevelupAction action)
{
    const unsigned used = game->actions_used[action];
    return used ? (int)lrintf(ldexpf(5.0f, (int)used - 1) + 15.0f * (used - 1)) : 0;
}

bool combat_action_shown(const Combat *game, LevelupAction action)
{
    return combat_action_charges(game, action) || game->actions_used[action];
}

bool combat_action_ready(const Combat *game, LevelupAction action)
{
    return game->phase == COMBAT_UPGRADE && combat_action_charges(game, action) &&
           game->gold >= (float)combat_action_price(game, action);
}

static bool spend_action(Combat *game, LevelupAction action)
{
    if (!combat_action_ready(game, action))
        return false;
    game->gold -= (float)combat_action_price(game, action);
    --*charges_of(game, action);
    ++game->actions_used[action];
    return true;
}

bool combat_reroll(Combat *game)
{
    if (!spend_action(game, ACTION_REROLL))
        return false;
    open_upgrade_menu(game);
    return true;
}

bool combat_skip(Combat *game)
{
    if (!spend_action(game, ACTION_SKIP))
        return false;
    finish_level_up(game);
    return true;
}

bool combat_banish(Combat *game, unsigned choice)
{
    // UpgradePicker.SelectUpgrade refuses an upgrade the run already holds.
    if (game->phase != COMBAT_UPGRADE || choice >= game->offer_count || game->upgrades.level[game->offers[choice].id] ||
        !spend_action(game, ACTION_BANISH))
        return false;
    game->upgrades.locked |= UINT32_C(1) << game->offers[choice].id;
    finish_level_up(game);
    return true;
}
#endif

static CombatVec benchmark_position(unsigned i, unsigned count, bool scattered)
{
    CombatVec position = {(float)((int)(i % 16) - 7), (float)((int)(i / 16) - 15)};
    if (count > COMBAT_BENCHMARK_MAX) {
        enum { COLUMNS = 32 };
        unsigned rows = (count + COLUMNS - 1) / COLUMNS;
        position = (CombatVec){i % COLUMNS - (COLUMNS - 1) * 0.5f, i / COLUMNS - (rows - 1) * 0.5f};
    }
    return scale(position, scattered ? 2.25f : 0.75f);
}

#ifdef COMBAT_FOREST_RUN
static CombatVec tile_center(int cell)
{
    return (CombatVec){forest_center_x(cell), forest_center_z(cell)};
}

// A null feet pointer applies the enemy rule; the player passes its feet height so it can walk off ledges.
static bool can_advance(const ForestMap *map, CombatVec at, float x, float z, const float *feet)
{
    return feet ? forest_can_walk(map, at.x, at.z, x, z, *feet) : forest_can_move(map, at.x, at.z, x, z);
}

static void advance_on_forest(const ForestMap *map, CombatVec *at, CombatVec direction, float amount, const float *feet)
{
    float x = at->x + direction.x * amount;
    if (can_advance(map, *at, x, at->z, feet))
        at->x = x;
    float z = at->z + direction.z * amount;
    if (can_advance(map, *at, at->x, z, feet))
        at->z = z;
}

static void update_routes(Combat *game)
{
    int cell = forest_cell(game->player.x, game->player.z);
    if (cell != game->route_target) {
        forest_routes(&game->forest, cell, game->routes);
        game->route_target = cell;
    }
}

#ifdef COMBAT_OFFLINE
// The PC gravity (30.62 m/s^2) at 2.9 PC units per world unit and 60 ticks per second.
static const float PLAYER_GRAVITY = 0.002933f;

enum { BASE_JUMP_HEIGHT = 7 };
// Stock fall damage thresholds in PC units per second.
static const float FALL_MIN_SPEED = 30, FALL_MAX_SPEED = 140;

// The PC launch speed is twice the JumpHeight stat, in PC units per second.
float combat_jump_speed(const CombatCharacter *character)
{
    return 2 * (BASE_JUMP_HEIGHT + character->jump_height) / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT);
}

static float surface_at(const Combat *game, CombatVec at)
{
    if (game->desert_active)
        return desert_surface(&game->desert, at.x, at.z);
    return forest_surface(&game->forest, at.x, at.z);
}

static float ground_height(const Combat *game)
{
    return surface_at(game, game->player);
}

static void land_on_surface(Combat *game)
{
    game->player_height = ground_height(game);
    game->player_velocity = 0;
    game->last_ground = game->player;
    game->air_ticks = 0;
    game->air_jumps = (unsigned)upgrades_stat(&game->upgrades, game->character, STAT_EXTRA_JUMPS);
}

// The stock landing exempts fall damage on a ramp: any contact more than a degree from level.
static bool on_slope(const Combat *game)
{
    if (game->desert_active)
        return desert_slope_degrees(&game->desert, game->player.x, game->player.z) > 1;
    const int cell = forest_cell(game->player.x, game->player.z);
    return cell < 0 || game->forest.tiles[cell].ramp_x || game->forest.tiles[cell].ramp_z;
}

static void advance_on_desert(Combat *game, CombatVec direction, float amount)
{
    const float x = game->player.x + direction.x * amount;
    if (desert_can_walk(&game->desert, x, game->player.z, game->player_height))
        game->player.x = x;
    const float z = game->player.z + direction.z * amount;
    if (desert_can_walk(&game->desert, game->player.x, z, game->player_height))
        game->player.z = z;
}

static unsigned fall_points(float speed, float jump, float reduction)
{
    const float threshold = jump + FALL_MIN_SPEED;
    if (speed < threshold)
        return 0;
    const int base = 10 + (int)(80 * ((speed - threshold) / (jump + FALL_MAX_SPEED)));
    return (unsigned)(base - (int)(reduction * (float)base));
}

unsigned combat_fall_damage_points(float speed, const CombatCharacter *character)
{
    return fall_points(speed, BASE_JUMP_HEIGHT + character->jump_height, character->fall_damage_reduction);
}

// OnPlayerLanded never takes the last health point; the hit window or the harness flag refuses the damage.
static void apply_fall_damage(Combat *game, float world_speed)
{
    if (on_slope(game))
        return;
#ifdef COMBAT_HARNESS
    if (game->harness.invulnerable)
        return;
#endif
    const float speed = world_speed * COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT;
    const float jump = (BASE_JUMP_HEIGHT + game->character->jump_height) *
                       (1 + game->upgrades.item_addition[STAT_JUMP_HEIGHT]);
    unsigned points = fall_points(speed, jump, game->character->fall_damage_reduction);
    if ((int)game->health - (int)points < 2)
        points = game->health - 1;
    if (!points)
        return;
    damage_player(game, points, true, COMBAT_CAPACITY);
}

enum { EDGE_RETURN_TICKS = 2 * COMBAT_HZ };

// snap is how far a grounded player may step down and stay on the ground.
static void tick_vertical(Combat *game, bool jump, float snap)
{
    // Past the Desert edge there is nothing to land on, so the game puts the player back.
    if (game->desert_active && !desert_inside(&game->desert, game->player.x, game->player.z)) {
        game->player_velocity -= PLAYER_GRAVITY;
        game->player_height += game->player_velocity;
        if (++game->air_ticks >= EDGE_RETURN_TICKS) {
            game->player = game->last_ground;
            land_on_surface(game);
        }
        return;
    }
    const float surface = ground_height(game);
    const bool stepped_down = game->desert_active && !game->air_ticks && !game->player_velocity &&
                              game->player_height - surface <= snap;
    const bool grounded = stepped_down || (game->player_height <= surface && game->player_velocity <= 0);
    const float launch = combat_jump_speed(game->character) * (1 + game->upgrades.item_addition[STAT_JUMP_HEIGHT]);
    if (jump && grounded) {
        game->air_jumps = (unsigned)upgrades_stat(&game->upgrades, game->character, STAT_EXTRA_JUMPS);
        game->player_velocity = launch;
    } else if (grounded) {
        land_on_surface(game);
        return;
    } else if (jump && game->air_jumps) {
        // PlayerMovement.Jump drops any fall speed before the impulse.
        --game->air_jumps;
        game->player_velocity = fmaxf(0, game->player_velocity) + launch;
    }
    ++game->air_ticks;
    game->player_velocity -= PLAYER_GRAVITY;
    game->player_height += game->player_velocity;
    if (game->player_height <= surface) {
        apply_fall_damage(game, -game->player_velocity);
        land_on_surface(game);
    }
}
#endif

#ifdef COMBAT_OFFLINE
static CombatVec keep_on_ground(const Combat *game, CombatVec at, float margin)
{
    const float edge = desert_half_extent(&game->desert) - margin;
    return (CombatVec){fmaxf(-edge, fminf(edge, at.x)), fmaxf(-edge, fminf(edge, at.z))};
}
#endif

static CombatVec forest_spawn_position(const Combat *game, unsigned index, float angle)
{
#ifdef COMBAT_OFFLINE
    // No tiles to pick from: a ring around the player, mirrored back where the edge cuts it.
    if (game->desert_active) {
        const float edge = desert_half_extent(&game->desert) - 1;
        CombatVec offset = {sinf(angle) * 9, -cosf(angle) * 9};
        if (fabsf(game->player.x + offset.x) > edge)
            offset.x = -offset.x;
        if (fabsf(game->player.z + offset.z) > edge)
            offset.z = -offset.z;
        const CombatVec ring = {game->player.x + offset.x, game->player.z + offset.z};
        return keep_on_ground(game, ring, 1);
    }
#endif
    int cell = game->route_target < 0 ? game->forest.start : game->route_target;
    unsigned passages = game->forest.tiles[cell].passages;
    for (unsigned offset = 0; offset < 4; ++offset) {
        unsigned direction = (index + offset) % 4;
        if (!(passages & (1u << direction)))
            continue;
        CombatVec position = tile_center(forest_neighbor(cell, direction));
        advance(&position, (CombatVec){sinf(angle), -cosf(angle)}, 2.5f);
        return position;
    }
    return tile_center(cell);
}
#endif

static void set_run_enemy(Combat *game, unsigned slot, CombatVec position, float hp, CombatEnemyKind kind)
{
#ifdef COMBAT_OFFLINE
    game->miniboss_spawn_tick[slot] = 0;
#endif
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active) {
#ifndef COMBAT_OFFLINE
        hp = (unsigned)lroundf(hp * game->character->weapon.damage);
#endif
        game->forest_enemy_id[slot] = ++game->forest_enemy_serial;
    }
#endif
    game->enemies[slot] = (CombatEnemy){position, hp, kind};
#ifdef COMBAT_OFFLINE
    game->statuses[slot] = (CombatStatus){0};
#endif
#ifdef COMBAT_OFFLINE
    game->knockback[slot] = (CombatVec){0, 0};
#endif
    ++game->live;
}

static bool spawn_enemy(Combat *game, float hp, CombatEnemyKind kind)
{
#ifdef COMBAT_HARNESS
    if (game->harness.spawns_off)
        return false;
#endif
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->enemies[i].hp)
            continue;
#ifdef COMBAT_OFFLINE
        game->miniboss_spawn_tick[i] = 0;
#endif
        const unsigned index = game->spawn_index++;
        const float angle = index * 2.399963f;
        CombatVec position = {sinf(angle) * 9, -cosf(angle) * 9};
#ifdef COMBAT_FOREST_RUN
        if (game->forest_active)
            position = forest_spawn_position(game, index, angle);
#endif
        set_run_enemy(game, i, position, hp, kind);
        return true;
    }
    return false;
}

#ifdef COMBAT_OFFLINE
// Desert scorpions join the mummies at each stage's scorpion swarm (7:00, 6:00 and 4:00).
CombatEnemyKind combat_desert_pool_kind(unsigned stage, unsigned seconds, unsigned spawn_index)
{
    static const unsigned SCORPION_SECONDS[] = {CONTENT_STAGE_Desert_1_SWARM_Scorpion_SECONDS,
        CONTENT_STAGE_Desert_2_SWARM_Scorpion_SECONDS, CONTENT_STAGE_Desert_3_SWARM_Scorpion_SECONDS};
    if (seconds < SCORPION_SECONDS[stage < 3 ? stage : 2])
        return COMBAT_ENEMY_MUMMY;
    return spawn_index % 3 == 2 ? COMBAT_ENEMY_SCORPION : COMBAT_ENEMY_MUMMY;
}
#endif

#ifdef COMBAT_OFFLINE
typedef struct {
    unsigned seconds;
    float cost, speed;
} GraveyardCard;

#define GRAVEYARD_CARD(id) {CONTENT_ENEMY_##id##_SPAWN_AFTER, CONTENT_ENEMY_##id##_CREDIT_COST, \
    CONTENT_ENEMY_##id##_SPEED}

static const GraveyardCard GRAVEYARD_CARDS[COMBAT_ENEMY_KIND_COUNT] = {
    [COMBAT_ENEMY_GHOST] = GRAVEYARD_CARD(Ghost),
    [COMBAT_ENEMY_ZOMBIE] = GRAVEYARD_CARD(Zombie),
    [COMBAT_ENEMY_HEAD] = GRAVEYARD_CARD(Head),
    [COMBAT_ENEMY_SKELETON] = GRAVEYARD_CARD(Skeleton),
    [COMBAT_ENEMY_GHOUL] = GRAVEYARD_CARD(Ghoul),
    [COMBAT_ENEMY_SKELETON_ARMORED] = GRAVEYARD_CARD(ArmoredSkeleton),
    [COMBAT_ENEMY_GREATER_GHOST] = GRAVEYARD_CARD(GreaterGhost),
    [COMBAT_ENEMY_GHOST_PURPLE] = GRAVEYARD_CARD(GhostPurple),
    [COMBAT_ENEMY_GHOST_RED] = GRAVEYARD_CARD(GhostRed),
};

typedef struct {
    const char *id;
    unsigned hp, damage;
    float knockback_resistance;
} EnemyBase;

#define BASE(id) {#id, CONTENT_ENEMY_##id##_HP, CONTENT_ENEMY_##id##_DAMAGE, CONTENT_ENEMY_##id##_KNOCKBACK_RESISTANCE}
// EnemyData id, health and damage by kind; bosses and encounters take theirs from their slot.
static const EnemyBase ENEMY_BASE[COMBAT_ENEMY_KIND_COUNT] = {
    [COMBAT_ENEMY_NORMAL] = BASE(Goblin),
    [COMBAT_ENEMY_GOBLIN_STRONG] = BASE(GoblinStrong),
    [COMBAT_ENEMY_GHOST] = BASE(Ghost),
    [COMBAT_ENEMY_GREATER_GHOST] = BASE(GreaterGhost),
    [COMBAT_ENEMY_GHOST_PURPLE] = BASE(GhostPurple),
    [COMBAT_ENEMY_GHOST_RED] = BASE(GhostRed),
    [COMBAT_ENEMY_MUMMY] = BASE(Mummy),
    [COMBAT_ENEMY_SCORPION] = BASE(Scorpion),
    [COMBAT_ENEMY_SKELETON_KING] = BASE(CalciumDad),
    [COMBAT_ENEMY_GHOSTHAM] = BASE(Ghostham),
    [COMBAT_ENEMY_ZOMBIE] = BASE(Zombie),
    [COMBAT_ENEMY_HEAD] = BASE(Head),
    [COMBAT_ENEMY_SKELETON] = BASE(Skeleton),
    [COMBAT_ENEMY_GHOUL] = BASE(Ghoul),
    [COMBAT_ENEMY_SKELETON_ARMORED] = BASE(ArmoredSkeleton),
    [COMBAT_ENEMY_OVERTIME_GHOST] = BASE(GhostInvincible),
    [COMBAT_ENEMY_MINIBOSS_GOLEM_SAND] = BASE(MinibossGolemSand),
    [COMBAT_ENEMY_MINIBOSS_SCORPION] = BASE(MinibossScorpion),
};

typedef struct {
    const char *id;
    unsigned hp, damage;
    float speed, knockback_resistance;
} EncounterStats;

typedef struct {
    CombatEnemyKind kind;
    EncounterStats stats;
} EncounterEnemy;

#define STATS(id)                                                                               \
    {#id, CONTENT_ENEMY_##id##_HP, CONTENT_ENEMY_##id##_DAMAGE, CONTENT_ENEMY_##id##_SPEED,     \
     CONTENT_ENEMY_##id##_KNOCKBACK_RESISTANCE}
// The grave ghosts run at the speed modifiers of the PC scene, which the catalog does not hold.
#define GRAVE(id, modifier)                                                                     \
    {#id, CONTENT_ENEMY_##id##_HP, CONTENT_ENEMY_##id##_DAMAGE, CONTENT_ENEMY_##id##_SPEED * modifier, \
     CONTENT_ENEMY_##id##_KNOCKBACK_RESISTANCE}

static const EncounterEnemy DESERT_GRAVES[] = {
    {COMBAT_ENEMY_GHOST, GRAVE(Ghost, 1.5f)},
    {COMBAT_ENEMY_GREATER_GHOST, GRAVE(GreaterGhost, 1.3f)},
    {COMBAT_ENEMY_GHOST_PURPLE, GRAVE(GhostPurple, 1.15f)},
    {COMBAT_ENEMY_GHOST_RED, GRAVE(GhostRed, 1.0f)},
    {COMBAT_ENEMY_SKELETON_KING, STATS(CalciumDad)},
};

static const EncounterEnemy GRAVEYARD_COFFINS[] = {
    {COMBAT_ENEMY_GHOST, STATS(GhostGrave1)},
    {COMBAT_ENEMY_GREATER_GHOST, STATS(GhostGrave2)},
    {COMBAT_ENEMY_GHOST_PURPLE, STATS(GhostGrave3)},
    {COMBAT_ENEMY_GHOST_RED, STATS(GhostGrave4)},
};

static const EncounterStats TIMELINE_MINIBOSS_STATS[] = {
    [COMBAT_ENEMY_MINIBOSS_GOLEM_SAND] = STATS(MinibossGolemSand),
    [COMBAT_ENEMY_MINIBOSS_SCORPION] = STATS(MinibossScorpion),
    [COMBAT_ENEMY_SKELETON_KING] = STATS(CalciumDad),
    [COMBAT_ENEMY_GHOSTHAM] = STATS(Ghostham),
};

// Forest stage 1 and 2 bosses are Ent1 and Ent2, walking at the graybox speed.
static const EncounterStats FOREST_BOSSES[] = {STATS(Ent1), STATS(Ent2)};
static const EncounterStats DESERT_BOSSES[] = {STATS(Pharaoh1), STATS(Pharaoh2), STATS(Pharaoh3)};
static const EncounterStats GHOST_KING = STATS(GhostKing);
static const EncounterStats FOREST_STAGE_3_BOSS = STATS(Ent3);

static const EncounterStats *stage_boss_stats(const Combat *game)
{
    // The final arena fights the boss of the stage it was entered from.
    if (game->map == PROGRESS_MAP_DESERT)
        return &DESERT_BOSSES[game->stage];
    if (game->final_boss)
        return &FOREST_STAGE_3_BOSS;
    if (game->map == PROGRESS_MAP_GRAVEYARD)
        return &GHOST_KING;
    return NULL;
}

static const EncounterStats *encounter_stats(const Combat *game, unsigned slot)
{
    if (game->fight_active && slot == game->fight_slot)
        return game->map == PROGRESS_MAP_GRAVEYARD ? &GRAVEYARD_COFFINS[game->keys].stats :
                                                   &DESERT_GRAVES[game->grave_step].stats;
    const CombatEnemyKind kind = game->enemies[slot].kind;
    if (kind == COMBAT_ENEMY_BOSS)
        return stage_boss_stats(game);
    if (kind < sizeof TIMELINE_MINIBOSS_STATS / sizeof TIMELINE_MINIBOSS_STATS[0] &&
        TIMELINE_MINIBOSS_STATS[kind].hp)
        return &TIMELINE_MINIBOSS_STATS[kind];
    return NULL;
}

// The Forest boss of the first two stages, which walks at the graybox speed.
static const EncounterStats *early_forest_boss(const Combat *game)
{
    return &FOREST_BOSSES[game->stage < 1 ? 0 : 1];
}

static unsigned contact_damage(const Combat *game, unsigned slot)
{
    const EncounterStats *stats = encounter_stats(game, slot);
    if (stats)
        return stats->damage;
    if (game->enemies[slot].kind == COMBAT_ENEMY_BOSS)
        return early_forest_boss(game)->damage;
    return ENEMY_BASE[game->enemies[slot].kind].damage;
}

static void tick_miniboss_timeline(Combat *game)
{
    static const unsigned desert_seconds[][2] = {{CONTENT_STAGE_Desert_1_MINIBOSS_SECONDS},
        {CONTENT_STAGE_Desert_2_MINIBOSS_SECONDS}, {CONTENT_STAGE_Desert_3_MINIBOSS_SECONDS}};
    static const unsigned graveyard_seconds[] = {CONTENT_STAGE_Graveyard_1_MINIBOSS_SECONDS};
    static const CombatEnemyKind desert_pool[] = {
        COMBAT_ENEMY_MINIBOSS_GOLEM_SAND, COMBAT_ENEMY_MINIBOSS_SCORPION,
    };
    static const CombatEnemyKind graveyard_pool[] = {COMBAT_ENEMY_SKELETON_KING, COMBAT_ENEMY_GHOSTHAM};

    const bool desert = game->map == PROGRESS_MAP_DESERT;
    if (!desert && game->map != PROGRESS_MAP_GRAVEYARD)
        return;
    const unsigned *seconds = desert ? desert_seconds[game->stage] : graveyard_seconds;
    const CombatEnemyKind *pool = desert ? desert_pool : graveyard_pool;
    const unsigned count = desert ? 2 : 4;
    for (unsigned i = 0; i < count; ++i) {
        if (game->ticks != seconds[i] * COMBAT_HZ || (game->miniboss_events & (1u << i)))
            continue;
        game->miniboss_events |= 1u << i;
        if (!game->miniboss_pool)
            game->miniboss_pool = 3;
        const unsigned pick = game->miniboss_pool == 3 ? upgrades_rng_below(&game->miniboss_rng, 2) :
                                                        game->miniboss_pool == 2;
        const CombatEnemyKind kind = pool[pick];
        unsigned slot = 0;
        while (slot < COMBAT_CAPACITY && game->enemies[slot].hp)
            ++slot;
        if (spawn_enemy(game, TIMELINE_MINIBOSS_STATS[kind].hp, kind)) {
            game->miniboss_spawn_tick[slot] = game->run_ticks;
            game->miniboss_pool &= ~(1u << pick);
        }
    }
}

bool combat_graveyard_card_eligible(CombatEnemyKind kind, unsigned seconds, float budget)
{
    if ((unsigned)kind >= COMBAT_ENEMY_KIND_COUNT)
        return false;
    const GraveyardCard card = GRAVEYARD_CARDS[kind];
    return card.cost > 0 && card.cost <= budget && card.seconds <= seconds;
}

static void draw_graveyard_card(Combat *game)
{
    CombatEnemyKind eligible[COMBAT_ENEMY_KIND_COUNT];
    unsigned count = 0;
    const unsigned seconds = game->ticks / COMBAT_HZ;
    for (unsigned kind = 0; kind < COMBAT_ENEMY_KIND_COUNT; ++kind)
        if (combat_graveyard_card_eligible(kind, seconds, 1.5f))
            eligible[count++] = kind;
    game->graveyard_cards |= 1u << eligible[upgrades_rng_below(&game->graveyard_rng, count)];
}

static bool spawn_graveyard_enemy(Combat *game, CombatEnemyKind kind)
{
    return spawn_enemy(game, ENEMY_BASE[kind].hp, kind);
}

static void spawn_graveyard_ordinary(Combat *game)
{
    CombatEnemyKind active[COMBAT_ENEMY_KIND_COUNT];
    unsigned count = 0;
    for (unsigned kind = 0; kind < COMBAT_ENEMY_KIND_COUNT; ++kind)
        if (game->graveyard_cards & (1u << kind))
            active[count++] = kind;
    if (spawn_graveyard_enemy(game, active[game->graveyard_spawn_index % count]))
        ++game->graveyard_spawn_index;
}

static void spawn_graveyard_swarm(Combat *game)
{
#define SWARM(id, kind) {CONTENT_STAGE_Graveyard_1_SWARM_##id##_SECONDS, \
    CONTENT_STAGE_Graveyard_1_SWARM_##id##_DURATION, kind}
    static const struct {
        unsigned start, duration;
        CombatEnemyKind kind;
    } swarms[] = {
        SWARM(Ghost, COMBAT_ENEMY_GHOST),
        SWARM(GreaterGhost, COMBAT_ENEMY_GREATER_GHOST),
        SWARM(GhostPurple, COMBAT_ENEMY_GHOST_PURPLE),
        SWARM(GhostRed, COMBAT_ENEMY_GHOST_RED),
    };
#undef SWARM
    const unsigned seconds = game->ticks / COMBAT_HZ;
    for (unsigned i = 0; i < sizeof swarms / sizeof swarms[0]; ++i) {
        if (seconds >= swarms[i].start && seconds < swarms[i].start + swarms[i].duration && game->live < 60) {
            spawn_graveyard_enemy(game, swarms[i].kind);
            return;
        }
    }
}
#endif

static void spawn(Combat *game)
{
    CombatEnemyKind kind = COMBAT_ENEMY_NORMAL;
#ifdef COMBAT_OFFLINE
    if (game->map == PROGRESS_MAP_DESERT)
        kind = combat_desert_pool_kind(game->stage, game->ticks / COMBAT_HZ, game->spawn_index);
    else if (game->map == PROGRESS_MAP_GRAVEYARD) {
        spawn_graveyard_ordinary(game);
        return;
    } else if (game->spawn_index % 4 == 3)
        kind = COMBAT_ENEMY_GOBLIN_STRONG;
    spawn_enemy(game, ENEMY_BASE[kind].hp, kind);
#else
    spawn_enemy(game, game->spawn_index % 4 == 3 ? 2 : 1, kind);
#endif
}

static CombatEnemyKind ghost_kind(unsigned seconds)
{
    if (seconds > 720)
        return COMBAT_ENEMY_GHOST_RED;
    if (seconds > 360)
        return COMBAT_ENEMY_GHOST_PURPLE;
    return seconds > 60 ? COMBAT_ENEMY_GREATER_GHOST : COMBAT_ENEMY_GHOST;
}

static CombatEnemyKind swarm_kind(const Combat *game, unsigned seconds)
{
#ifdef COMBAT_OFFLINE
    if (game->map == PROGRESS_MAP_DESERT)
        return combat_desert_pool_kind(game->stage, UINT32_MAX, game->spawn_index);
#else
    (void)game;
#endif
    return ghost_kind(seconds);
}

#ifndef COMBAT_OFFLINE
static unsigned ghost_hp(unsigned seconds)
{
    const float hp = ceilf(1.3f * exp2f(fminf(seconds / 30.0f, 20.0f)));
    return (unsigned)hp;
}
#endif

static unsigned swarm_target(unsigned seconds)
{
    const float limit = seconds < 120 ? 400.0f : 300.0f;
    const unsigned target = (unsigned)(50.0f + fminf(seconds * 2.5f, limit));
    return target < COMBAT_CAPACITY ? target : COMBAT_CAPACITY;
}

static void swarm_spawn(Combat *game)
{
    const unsigned seconds = game->swarm_ticks / COMBAT_HZ;
    const unsigned target = swarm_target(seconds);
    while (game->live < target) {
        const CombatEnemyKind kind = swarm_kind(game, seconds);
#ifdef COMBAT_OFFLINE
        const float hp = ENEMY_BASE[kind].hp;
#else
        const float hp = ghost_hp(seconds);
#endif
        if (!spawn_enemy(game, hp, kind))
            break;
    }
}

static void advance_stage_clock(Combat *game)
{
    if (game->final_boss)
        return;
    if (game->final_swarm)
        ++game->swarm_ticks;
    else if (game->ticks >= combat_stage_ticks(game))
        game->final_swarm = true;
}

unsigned combat_stage_ticks(const Combat *game)
{
#ifdef COMBAT_OFFLINE
    static const unsigned seconds[] = {CONTENT_STAGE_Forest_1_SECONDS, CONTENT_STAGE_Forest_2_SECONDS,
                                       CONTENT_STAGE_Forest_3_SECONDS};
    static const unsigned desert_seconds[] = {CONTENT_STAGE_Desert_1_SECONDS, CONTENT_STAGE_Desert_2_SECONDS,
                                              CONTENT_STAGE_Desert_3_SECONDS};
    if (game->map == PROGRESS_MAP_GRAVEYARD)
        return CONTENT_STAGE_Graveyard_1_SECONDS * COMBAT_HZ;
    return (game->map == PROGRESS_MAP_DESERT ? desert_seconds : seconds)[game->stage] * COMBAT_HZ;
#else
    (void)game;
    return COMBAT_STAGE_TICKS;
#endif
}

#ifdef COMBAT_OFFLINE
// The tier's silver multiplier, Graveyard counting as tier 3, then the final swarm's ramp to 8 over 240 s.
float combat_silver_rate(const Combat *game)
{
    static const float tiers[] = {1.0f, 1.1f, 1.2f};
    float rate = upgrades_stat(&game->upgrades, game->character, STAT_SILVER) *
                 tiers[game->map == PROGRESS_MAP_GRAVEYARD ? 2 : game->tier];
    if (game->final_swarm) {
        const float seconds = (float)(game->swarm_ticks / COMBAT_HZ);
        rate *= roundf((1 + 7 * fminf(seconds / 240, 1)) * 100) / 100;
    }
    return rate;
}
#endif

unsigned combat_timer_ticks(const Combat *game)
{
    return game->final_swarm ? game->swarm_ticks : game->ticks;
}

void combat_start(Combat *game)
{
    initialize(game);
    for (unsigned i = 0; i < 20; ++i)
        spawn(game);
}

#ifdef COMBAT_FOREST_RUN
#ifdef COMBAT_OFFLINE
static void place_chests(Combat *game);
#endif

static void start_forest_map_with(Combat *game, uint32_t seed, unsigned initial_enemies)
{
    game->forest_seed = seed & INT32_MAX;
    game->forest_active = true;
    game->route_target = -1;
#ifdef COMBAT_OFFLINE
    game->desert_active = game->map == PROGRESS_MAP_DESERT;
    if (game->desert_active) {
        desert_generate(&game->desert, game->forest_seed, game->stage);
        game->player = (CombatVec){0, 0};
        land_on_surface(game);
        float spot[2];
        desert_boss_spot(&game->desert, game->forest_seed, spot);
        game->spawner = (CombatVec){spot[0], spot[1]};
        game->aim = scale(game->spawner, 1 / sqrtf(length_squared(game->spawner)));
    } else
#endif
    {
        forest_generate(&game->forest, game->forest_seed);
        game->player = tile_center(game->forest.start);
#ifdef COMBAT_OFFLINE
        land_on_surface(game);
#endif
        game->spawner = tile_center(game->forest.first);
        game->aim = scale(subtract(game->spawner, game->player), 1.0f / FOREST_TILE_WIDTH);
        update_routes(game);
    }
#ifdef COMBAT_OFFLINE
    place_chests(game);
    combat_place_shrines(game);
    pots_place(game);
#endif
    for (unsigned i = 0; i < initial_enemies; ++i)
        spawn(game);
}

static void start_forest_map(Combat *game, uint32_t seed)
{
    start_forest_map_with(game, seed, 20);
}

#ifdef COMBAT_OFFLINE
static float boss_hp(const Combat *game);

static void clear_room(Combat *game)
{
    memset(game->enemies, 0, sizeof game->enemies);
#ifdef COMBAT_OFFLINE
    memset(game->statuses, 0, sizeof game->statuses);
#endif
    memset(game->drops, 0, sizeof game->drops);
    game->xp_banked = 0;
    memset(game->shots, 0, sizeof game->shots);
    game->live = game->shot_ticks = game->hit_cooldown = 0;
    game->cooldown = 0;
    stop_attacks(game);
}

static void draw_crypt_rooms(GraveyardCrypt *crypt)
{
    unsigned times[] = {11, 14, 15, 19, 22, 23, 24, 26, 28};
    unsigned count = sizeof times / sizeof times[0];
    unsigned seconds = 0;
    for (unsigned i = 0; i < CRYPT_ROOMS; ++i) {
        const unsigned pick = upgrades_rng_below(&crypt->rng, count);
        crypt->room_seconds[i] = times[pick];
        seconds += times[pick];
        times[pick] = times[--count];
    }
    crypt->limit_ticks = crypt->area == CRYPT_NORMAL ?
                         seconds * COMBAT_HZ * 6 / 5 : seconds * COMBAT_HZ;
}

static void layout_crypt(Combat *game)
{
    const bool arena = game->crypt.area == CRYPT_BOSS_ROOM;
    ForestMap *map = &game->forest;
    *map = (ForestMap){0};
    bool floor[FOREST_CELLS] = {0};
    for (int cell = 0; cell < FOREST_CELLS; ++cell) {
        const int x = cell / FOREST_SIDE, z = cell % FOREST_SIDE;
        if (arena) {
            floor[cell] = x >= 3 && x <= 11 && z >= 3 && z <= 11;
        } else if (z >= 1 && z <= 13) {
            const int offset = 13 - z;
            int half_width = 0;
            if (offset >= 2 && offset <= 10) {
                const int room = (offset - 2) / 3;
                if ((offset - 2) % 3 != 2)
                    half_width = 1 + game->crypt.room_seconds[room] % 3;
            }
            floor[cell] = x >= 7 - half_width && x <= 7 + half_width;
        }
        map->tiles[cell].height = floor[cell] ? 0 : 3;
    }
    for (int cell = 0; cell < FOREST_CELLS; ++cell) {
        if (!floor[cell])
            continue;
        for (unsigned direction = 0; direction < 4; ++direction) {
            const int neighbor = forest_neighbor(cell, direction);
            if (neighbor >= 0 && floor[neighbor])
                map->tiles[cell].passages |= 1u << direction;
        }
    }
    map->start = 7 * FOREST_SIDE + (arena ? 10 : 13);
    map->first = 7 * FOREST_SIDE + (arena ? 3 : 1);
    game->player = tile_center(map->start);
    game->spawner = tile_center(map->first);
    game->aim = (CombatVec){0, -1};
    land_on_surface(game);
    game->route_target = -1;
    update_routes(game);
}

static void enter_crypt(Combat *game, CryptArea area)
{
    clear_room(game);
    game->crypt = (GraveyardCrypt){
        .area = area, .activated_at = game->ticks, .rng = game->crypt.rng,
        .trigger = {60, 96}, .lava_damage = 1,
    };
    if (area == CRYPT_OUTDOOR) {
        game->spawn_index = 0;
        start_forest_map(game, game->forest_seed);
        return;
    }
    if (area != CRYPT_BOSS_ROOM)
        draw_crypt_rooms(&game->crypt);
    layout_crypt(game);
    if (area == CRYPT_NORMAL)
        for (unsigned i = 0; i < 20; ++i)
            spawn(game);
}

CombatVec combat_crypt_lamp_position(unsigned lamp)
{
    const float d = 42 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    return (CombatVec){60 + (lamp & 1 ? d : -d), 60 + (lamp & 2 ? d : -d)};
}

unsigned combat_crypt_shields(const Combat *game)
{
    unsigned unlit = 0;
    for (unsigned i = 0; i < CRYPT_LAMPS; ++i)
        unlit += !game->crypt.lamps[i].remaining;
    return unlit;
}

unsigned combat_crypt_armor(const Combat *game)
{
    static const unsigned by_unlit[] = {0, 60, 80, 95, 99};
    return by_unlit[combat_crypt_shields(game)];
}

bool combat_crypt_gate_open(const Combat *game)
{
    return game->boss_defeated && game->ticks - game->crypt.defeated_at >= 3 * COMBAT_HZ;
}

static float hazard_progress(float ticks, CryptHazard hazard)
{
    const float rise_delay[] = {0, 3 * COMBAT_HZ, 4.5f * COMBAT_HZ};
    const float fall_delay[] = {3.5f * COMBAT_HZ, 0, 2 * COMBAT_HZ};
    const float motion = 4 * COMBAT_HZ;
    const float rise = (ticks - rise_delay[hazard]) / motion;
    const float fall = 1 - (ticks - 25 * COMBAT_HZ - fall_delay[hazard]) / motion;
    return fmaxf(0, fminf(1, fminf(rise, fall)));
}

float combat_crypt_hazard_height(const Combat *game, CryptHazard hazard)
{
    const unsigned elapsed = game->ticks - game->crypt.activated_at;
    float progress;
    if (game->boss_defeated) {
        const unsigned since_death = game->ticks - game->crypt.defeated_at;
        const unsigned death_elapsed = game->crypt.defeated_at - game->crypt.activated_at;
        const float at_death = death_elapsed < 30 * COMBAT_HZ ? 0 :
            hazard_progress((death_elapsed - 30 * COMBAT_HZ) % (125 * COMBAT_HZ / 2), hazard);
        progress = fmaxf(0, at_death - since_death / (4.0f * COMBAT_HZ));
    } else {
        progress = elapsed < 30 * COMBAT_HZ ? 0 :
            hazard_progress((elapsed - 30 * COMBAT_HZ) % (125 * COMBAT_HZ / 2), hazard);
    }
    const float eased = progress < 0.5f ? 2 * progress * progress :
                        1 - 2 * (1 - progress) * (1 - progress);
    return eased * (13 / COMBAT_PC_UNITS_PER_WORLD_UNIT);
}

static void tick_lava(Combat *game)
{
    GraveyardCrypt *crypt = &game->crypt;
    if (game->boss_defeated || game->ticks < crypt->next_lava_hit ||
        fabsf(game->player.x - 60) > 9 || fabsf(game->player.z - 60) > 9 ||
        game->player_height >= combat_crypt_hazard_height(game, CRYPT_LAVA) - 1)
        return;
    if (game->ticks - crypt->next_lava_hit > 4 * COMBAT_HZ)
        crypt->lava_damage = roundf(1 + 0.05f * combat_character_health(game->character));
    crypt->next_lava_hit = game->ticks + COMBAT_HZ;
    crypt->lava_damage *= 1.15f;
#ifdef COMBAT_HARNESS
    if (game->harness.invulnerable)
        return;
#endif
    // Lava carries the BypassEvade flag.
    damage_player(game, crypt->lava_damage, false, COMBAT_CAPACITY);
}

static void tick_crypt(Combat *game)
{
    GraveyardCrypt *crypt = &game->crypt;
    if (crypt->area == CRYPT_TIMED) {
        if (!crypt->timer_started && game->player.z <= crypt->trigger.z) {
            crypt->timer_started = true;
            crypt->started_at = game->ticks;
        }
        if (crypt->timer_started && !crypt->overtime_spawned &&
            game->ticks - crypt->started_at > crypt->limit_ticks) {
            for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
                if (game->enemies[i].hp)
                    continue;
                CombatVec at = game->player;
                advance_on_forest(&game->forest, &at, (CombatVec){0, 1}, 2, NULL);
                set_run_enemy(game, i, at, 1, COMBAT_ENEMY_OVERTIME_GHOST);
                game->enemies[i].hp = UINT32_MAX;
                crypt->overtime_spawned = true;
                break;
            }
        }
    }
    if (crypt->area != CRYPT_BOSS_ROOM || game->boss_defeated)
        return;
    if (!game->boss_spawned && game->ticks - crypt->activated_at >= 3 * COMBAT_HZ) {
        set_run_enemy(game, 0, (CombatVec){60, 52}, boss_hp(game), COMBAT_ENEMY_BOSS);
        game->boss_spawned = true;
        game->boss_spawn_tick = game->run_ticks;
    }
    const float radius = 11.25f / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    for (unsigned i = 0; i < CRYPT_LAMPS; ++i) {
        CryptLamp *lamp = &crypt->lamps[i];
        const bool occupied = length_squared(subtract(game->player, combat_crypt_lamp_position(i))) +
                              game->player_height * game->player_height <= radius * radius;
        if (lamp->remaining) {
            if (!occupied && !--lamp->remaining)
                lamp->charge = 0;
        } else if (occupied) {
            if (++lamp->charge == CRYPT_LAMP_CHARGE_TICKS)
                lamp->remaining = (20 + upgrades_rng_below(&crypt->rng, 75 - 20)) * COMBAT_HZ;
        } else {
            lamp->charge -= lamp->charge < 4 ? lamp->charge : 4;
        }
    }
    tick_lava(game);
}

void combat_start_forest_tier(Combat *game, uint32_t seed, const CombatCharacter *character, unsigned tier)
{
    combat_start_slice(game, seed, character, PROGRESS_MAP_FOREST, tier);
}

void combat_start_slice(Combat *game, uint32_t seed, const CombatCharacter *character, ProgressMap map, unsigned tier)
{
    combat_seed(game, seed);
    initialize(game);
    game->map = map;
    game->graveyard_rng.state = seed * 1103515245u + 12345u;
    game->graveyard_cards = 1u << COMBAT_ENEMY_GHOST;
    game->miniboss_rng.state = seed ^ 0x9e3779b9u;
    game->tier = map == PROGRESS_MAP_GRAVEYARD ? 0 : tier < 2 ? tier : 2;
    game->character = character;
    game->upgrades.level[UPGRADE_WIRELESS_DAGGER] = 0;
    game->upgrades.level[upgrade_for_weapon(character->weapon.kind)] = 1;
    refresh_stats(game);
    game->health = game->max_health;
    if (map == PROGRESS_MAP_GRAVEYARD) {
        game->forest_active = true;
        game->forest_seed = seed & INT32_MAX;
        game->crypt.rng.state = seed ^ 0xa991f467u;
        enter_crypt(game, CRYPT_NORMAL);
    } else {
        start_forest_map(game, seed);
    }
}

void combat_start_forest_as(Combat *game, uint32_t seed, const CombatCharacter *character)
{
    combat_start_forest_tier(game, seed, character, 0);
}

void combat_start_forest(Combat *game, uint32_t seed)
{
    combat_start_forest_as(game, seed, &COMBAT_SIR_OOFIE);
}

static void enter_next_stage(Combat *game)
{
    memset(game->enemies, 0, sizeof game->enemies);
#ifdef COMBAT_OFFLINE
    memset(game->statuses, 0, sizeof game->statuses);
#endif
    memset(game->drops, 0, sizeof game->drops);
    game->xp_banked = 0;
    reset_weapons(game);
    memset(game->forest_enemy_id, 0, sizeof game->forest_enemy_id);
#ifdef COMBAT_OFFLINE
    memset(game->miniboss_spawn_tick, 0, sizeof game->miniboss_spawn_tick);
#endif
    game->live = game->ticks = game->swarm_ticks = game->cooldown = game->shot_ticks = game->hit_cooldown = 0;
    game->offer_count = game->spawn_index = 0;
    game->boss_spawned = game->boss_defeated = game->portal_open = game->final_swarm = false;
    game->final_boss = game->fight_active = false;
    game->phase = COMBAT_PLAY;
    game->miniboss_events = game->miniboss_pool = 0;
    ++game->stage;
    game->chest_count = 0;
    game->chests_placed = false;
    game->pot_count = 0;
    game->pots_placed = false;
    game->luck_drop_active = false;
    game->shrine_count = 0;
    game->shrines_placed = false;
    game->altar_count = game->boss_curses = 0;
    game->altars_placed = false;
    start_forest_map(game, (game->forest_seed * 1103515245u + 12345u) & INT32_MAX);
}

bool combat_has_final_portal(const Combat *game)
{
    return !game->final_boss && game->tier == 2 && game->stage == 2;
}

// The stock final-boss portal on the map's last stage is usable the moment the stage loads; entering
// it loads a fixed arena where the final boss is present immediately. The graybox keeps the generated
// map for the arena and skips the ordinary openers.
static void enter_final_arena(Combat *game)
{
    memset(game->enemies, 0, sizeof game->enemies);
#ifdef COMBAT_OFFLINE
    memset(game->statuses, 0, sizeof game->statuses);
#endif
    memset(game->drops, 0, sizeof game->drops);
    game->xp_banked = 0;
    reset_weapons(game);
    memset(game->forest_enemy_id, 0, sizeof game->forest_enemy_id);
#ifdef COMBAT_OFFLINE
    memset(game->miniboss_spawn_tick, 0, sizeof game->miniboss_spawn_tick);
#endif
    game->live = game->ticks = game->swarm_ticks = game->cooldown = game->shot_ticks = game->hit_cooldown = 0;
    game->offer_count = game->spawn_index = 0;
    game->boss_spawned = game->boss_defeated = game->portal_open = game->final_swarm = false;
    game->final_boss = true;
    game->fight_active = false;
    game->chest_count = 0;
    game->chests_placed = false;
    game->pot_count = 0;
    game->pots_placed = false;
    game->luck_drop_active = false;
    game->shrine_count = 0;
    game->shrines_placed = false;
    game->altar_count = game->boss_curses = 0;
    game->altars_placed = false;
    game->phase = COMBAT_PLAY;
    start_forest_map_with(game, (game->forest_seed * 1103515245u + 12345u) & INT32_MAX, 0);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->enemies[i].hp)
            continue;
        set_run_enemy(game, i, game->spawner, boss_hp(game), COMBAT_ENEMY_BOSS);
        game->boss_spawned = true;
#ifdef COMBAT_OFFLINE
        game->boss_spawn_tick = game->run_ticks;
#endif
        return;
    }
}
#else
void combat_start_forest(Combat *game, uint32_t seed)
{
    combat_seed(game, seed);
    initialize(game);
    start_forest_map(game, seed);
}
#endif
#endif

bool combat_benchmark(Combat *game, unsigned count, bool scattered)
{
    if (!count || count > COMBAT_CAPACITY)
        return false;
    initialize(game);
    game->benchmark = true;
    game->scattered = scattered;
    game->live = count;
    for (unsigned i = 0; i < count; ++i)
        game->enemies[i] = (CombatEnemy){benchmark_position(i, count, scattered), 1, COMBAT_ENEMY_NORMAL};
    return true;
}

#ifdef COMBAT_OFFLINE
// The stock grave row and statue, shifted to reachable ground when a seed's terrain cuts them off.
static CombatVec desert_encounter_position(const Combat *game, unsigned index)
{
    enum { GRAVES = 4 };
    // PC x and z of the four graves and the statue.
    static const float SPOTS[GRAVES + 1][2] = {
        {-113.5f, 269.77f}, {-108.5f, 269.77f}, {-104.0f, 269.77f}, {-99.5f, 269.77f}, {-82.73f, 251.52f}};
    const bool statue = index >= GRAVES;
    const unsigned first = statue ? GRAVES : 0, count = statue ? 1 : GRAVES;
    float offsets[GRAVES][2];
    for (unsigned i = 0; i < count; ++i) {
        offsets[i][0] = (SPOTS[first + i][0] - SPOTS[first][0]) / COMBAT_PC_UNITS_PER_WORLD_UNIT;
        offsets[i][1] = -(SPOTS[first + i][1] - SPOTS[first][1]) / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    }
    float anchor[2] = {SPOTS[first][0] / COMBAT_PC_UNITS_PER_WORLD_UNIT,
                       -SPOTS[first][1] / COMBAT_PC_UNITS_PER_WORLD_UNIT};
    desert_place(&game->desert, (const float (*)[2])offsets, count, anchor);
    const unsigned slot = statue ? 0 : index;
    return (CombatVec){anchor[0] + offsets[slot][0], anchor[1] + offsets[slot][1]};
}

// Encounters stand on cells the start can reach, spread over the reachable list and clear of the start and the boss spawner.
CombatVec combat_encounter_position(const Combat *game, unsigned index)
{
    if (game->desert_active)
        return desert_encounter_position(game, index);
    int16_t next[FOREST_CELLS];
    forest_routes(&game->forest, game->forest.start, next);
    int cells[FOREST_CELLS];
    unsigned count = 0;
    for (int cell = 0; cell < FOREST_CELLS; ++cell)
        if (next[cell] >= 0 && cell != game->forest.start && cell != game->forest.first)
            cells[count++] = cell;
    return count ? tile_center(cells[(index + 1) * count / (COMBAT_GRAVE_STEPS + 1)]) : game->spawner;
}

bool combat_next_encounter(const Combat *game, CombatVec *at)
{
    if (game->fight_active || game->crypt.area != CRYPT_OUTDOOR)
        return false;
    if (game->map == PROGRESS_MAP_GRAVEYARD) {
        for (unsigned i = 0; i < COMBAT_COFFINS; ++i)
            if (!(game->coffins_done & (1u << i))) {
                *at = combat_encounter_position(game, i);
                return true;
            }
    } else if (game->map == PROGRESS_MAP_DESERT && game->tier == 1 && game->stage == 0 && game->grave_step < COMBAT_GRAVE_STEPS) {
        *at = combat_encounter_position(game, game->grave_step);
        return true;
    }
    return false;
}

// A random point on the preview's own map, false when it is off the walkable ground.
static bool random_spot(const Combat *game, UpgradeRng *rng, const int16_t reach[FOREST_CELLS], CombatVec *at)
{
    if (game->desert_active) {
        const float half = desert_half_extent(&game->desert) * 0.95f;
        at->x = (upgrades_rng_unit(rng) * 2 - 1) * half;
        at->z = (upgrades_rng_unit(rng) * 2 - 1) * half;
        return desert_inside(&game->desert, at->x, at->z) && desert_slope_degrees(&game->desert, at->x, at->z) <= 45;
    }
    const int cell = (int)upgrades_rng_below(rng, FOREST_CELLS);
    if (reach[cell] < 0 && cell != game->forest.start)
        return false;
    *at = tile_center(cell);
    at->x += (upgrades_rng_unit(rng) - 0.5f) * 5;
    at->z += (upgrades_rng_unit(rng) - 0.5f) * 5;
    return true;
}

static bool chest_spot_is_clear(const Combat *game, CombatVec at)
{
    if (length_squared(subtract(at, game->spawner)) <= 64 || length_squared(subtract(at, game->player)) <= 64)
        return false;
    const bool graveyard = game->map == PROGRESS_MAP_GRAVEYARD;
    if (graveyard || (game->map == PROGRESS_MAP_DESERT && game->tier == 1 && game->stage == 0))
        for (unsigned i = 0; i < (graveyard ? COMBAT_COFFINS : COMBAT_GRAVE_STEPS); ++i)
            if (length_squared(subtract(at, combat_encounter_position(game, i))) <= 36)
                return false;
    return true;
}

bool combat_open_spot(const Combat *game, UpgradeRng *rng, CombatVec *at)
{
    int16_t reach[FOREST_CELLS];
    if (!game->desert_active)
        forest_routes(&game->forest, game->forest.start, reach);
    for (unsigned attempt = 0; attempt < 50; ++attempt)
        if (random_spot(game, rng, reach, at) && chest_spot_is_clear(game, *at))
            return true;
    return false;
}

// SpawnChests: 46 a stage times the map's multiplier, each free with 5%, at random spots on the preview's own map.
static void place_chests(Combat *game)
{
    if (game->chests_placed || game->final_boss)
        return;
    game->chests_placed = true;
    const float multiplier = game->map == PROGRESS_MAP_GRAVEYARD ? CONTENT_MAP_Graveyard_CHEST_MULTIPLIER :
                             game->map == PROGRESS_MAP_DESERT ? CONTENT_MAP_Desert_CHEST_MULTIPLIER :
                                                                CONTENT_MAP_Forest_CHEST_MULTIPLIER;
    const unsigned wanted = (unsigned)(46 * multiplier);
    int16_t reach[FOREST_CELLS];
    if (!game->desert_active)
        forest_routes(&game->forest, game->forest.start, reach);
    for (unsigned attempt = 0; attempt < 4000 && game->chest_count < wanted; ++attempt) {
        CombatVec at;
        if (random_spot(game, &game->loot_rng, reach, &at) && chest_spot_is_clear(game, at))
            game->chests[game->chest_count++] =
                (CombatChest){.position = at, .free = upgrades_rng_unit(&game->loot_rng) < 0.05f};
    }
}

// RandomObjectSpawner keeps each shrine 10 PC units from anything already placed.
static bool shrine_spot_is_clear(const Combat *game, CombatVec at)
{
    const float apart = 10 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    for (unsigned i = 0; i < game->shrine_count; ++i)
        if (length_squared(subtract(at, game->shrines[i].position)) < apart * apart)
            return false;
    for (unsigned i = 0; i < game->altar_count; ++i)
        if (length_squared(subtract(at, game->altars[i].position)) < apart * apart)
            return false;
    for (unsigned i = 0; i < game->chest_count; ++i)
        if (length_squared(subtract(at, game->chests[i].position)) < apart * apart)
            return false;
    return chest_spot_is_clear(game, at);
}

void combat_place_altars(Combat *game)
{
    if (game->altars_placed || game->final_boss)
        return;
    game->altars_placed = true;
    // MapData.shrines; -1 is a prefab the preview has nothing for, which still takes its share of the draws.
    static const int PREFABS[] = {-1, ALTAR_MAGNET, ALTAR_MOAI, -1, ALTAR_CURSED};
    static const int GRAVEYARD[] = {-1, ALTAR_MAGNET, ALTAR_MOAI, -1, ALTAR_BALANCE, -1};
    const bool graveyard = game->map == PROGRESS_MAP_GRAVEYARD;
    unsigned prefabs = graveyard ? sizeof GRAVEYARD / sizeof *GRAVEYARD : sizeof PREFABS / sizeof *PREFABS;
    // The Cursed shrine comes after two finished runs; it is last in each list.
    prefabs -= game->past_runs <= 2;
    const float multiplier = graveyard ? CONTENT_MAP_Graveyard_ALTAR_MULTIPLIER :
                             game->map == PROGRESS_MAP_DESERT ? CONTENT_MAP_Desert_ALTAR_MULTIPLIER :
                                                                CONTENT_MAP_Forest_ALTAR_MULTIPLIER;
    const unsigned draws = (unsigned)(multiplier * 14);
    int16_t reach[FOREST_CELLS];
    if (!game->desert_active)
        forest_routes(&game->forest, game->forest.start, reach);
    for (unsigned i = 0; i < draws && game->altar_count < ALTAR_CAPACITY; ++i) {
        const int kind = (graveyard ? GRAVEYARD : PREFABS)[upgrades_rng_below(&game->shrine_rng, prefabs)];
        if (kind < 0)
            continue;
        CombatVec at;
        for (unsigned attempt = 0; attempt < 50; ++attempt) {
            if (random_spot(game, &game->shrine_rng, reach, &at) && shrine_spot_is_clear(game, at)) {
                game->altars[game->altar_count++] = (CombatAltar){.position = at, .kind = (AltarKind)kind};
                break;
            }
        }
    }
}

void combat_place_shrines(Combat *game)
{
    if (game->shrines_placed || game->final_boss)
        return;
    game->shrines_placed = true;
    const float multiplier = game->map == PROGRESS_MAP_GRAVEYARD ? CONTENT_MAP_Graveyard_SHRINE_MULTIPLIER :
                             game->map == PROGRESS_MAP_DESERT ? CONTENT_MAP_Desert_SHRINE_MULTIPLIER :
                                                                CONTENT_MAP_Forest_SHRINE_MULTIPLIER;
    // RoundToInt, after Beacon's two extra shrines a copy.
    const long stock = lrintf((float)(15 + 2 * game->items[ITEM_Beacon]) * multiplier);
    const unsigned wanted = stock < SHRINE_CAPACITY ? (unsigned)stock : SHRINE_CAPACITY;
    int16_t reach[FOREST_CELLS];
    if (!game->desert_active)
        forest_routes(&game->forest, game->forest.start, reach);
    for (unsigned attempt = 0; attempt < 4000 && game->shrine_count < wanted; ++attempt) {
        CombatVec at;
        if (random_spot(game, &game->shrine_rng, reach, &at) && shrine_spot_is_clear(game, at)) {
            game->shrines[game->shrine_count++] =
                (CombatShrine){.position = at, .golden = upgrades_rng_unit(&game->shrine_rng) < 0.008f};
            ++game->shrines_spawned;
        }
    }
}

bool combat_within_reach(const Combat *game, CombatVec at, float radius)
{
    const CombatVec away = subtract(at, game->player);
    const float rise = surface_at(game, at) - game->player_height, reach = radius / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    return length_squared(away) + rise * rise <= reach * reach;
}

bool combat_in_press_reach(const Combat *game, CombatVec at)
{
    return length_squared(subtract(at, game->player)) <= 2.5f * 2.5f &&
           fabsf(surface_at(game, at) - game->player_height) <= 2;
}

int combat_nearby_altar(const Combat *game)
{
    if (game->phase != COMBAT_PLAY || game->crypt.area != CRYPT_OUTDOOR)
        return -1;
    for (unsigned i = 0; i < game->altar_count; ++i)
        if (!game->altars[i].used && combat_in_press_reach(game, game->altars[i].position))
            return (int)i;
    return -1;
}

int combat_nearby_chest(const Combat *game)
{
    if (game->phase != COMBAT_PLAY || game->crypt.area != CRYPT_OUTDOOR)
        return -1;
    for (unsigned i = 0; i < game->chest_count; ++i) {
        if (!game->chests[i].opened && combat_in_press_reach(game, game->chests[i].position))
            return (int)i;
    }
    return -1;
}

int combat_chest_price(const Combat *game, unsigned chest)
{
    return game->chests[chest].free ? 0 : loot_chest_price(game->chests_bought,
        upgrades_stat(&game->upgrades, game->character, STAT_CHEST_PRICE));
}

static bool open_chest(Combat *game)
{
    const int chest = combat_nearby_chest(game);
    if (chest < 0)
        return false;
    const int price = combat_chest_price(game, (unsigned)chest);
    if (game->gold < (float)price)
        return false;
    game->gold -= (float)price;
    game->chests_bought += !game->chests[chest].free;
    game->run_stats[RUN_STAT_CHESTS_BOUGHT] += !game->chests[chest].free;
    game->chests[chest].opened = true;
    game->offered_item = loot_roll_item(game->items, &game->loot_rng,
                                        upgrades_stat(&game->upgrades, game->character, STAT_LUCK));
    loot_open_chest(&game->loot, game->items);
    if (game->items[ITEM_CreditCardGreen] || game->items[ITEM_CreditCardRed])
        combat_refresh_items(game, false);
    game->phase = COMBAT_CHEST;
    return true;
}

void combat_grant_item(Combat *game, unsigned item)
{
    ++game->items[item];
    triggers_acquired(game, item);
    combat_refresh_items(game, true);
}

static bool close_chest(Combat *game, bool take)
{
    if (game->phase != COMBAT_CHEST)
        return false;
    if (take)
        combat_grant_item(game, game->offered_item);
    game->phase = COMBAT_PLAY;
    open_menu_if_due(game);
    return true;
}

bool combat_take_item(Combat *game)
{
    return close_chest(game, true);
}

bool combat_leave_item(Combat *game)
{
    return close_chest(game, false);
}

static bool start_fight(Combat *game, unsigned index, CombatVec at, const EncounterEnemy *encounter)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->enemies[i].hp)
            continue;
        set_run_enemy(game, i, at, encounter->stats.hp, encounter->kind);
        game->fight_active = true;
        game->fight_slot = i;
        game->fight_index = index;
        return true;
    }
    return false;
}

static bool interact_encounter(Combat *game)
{
    if (game->fight_active || game->crypt.area != CRYPT_OUTDOOR)
        return false;
    if (game->map == PROGRESS_MAP_GRAVEYARD) {
        for (unsigned i = 0; i < COMBAT_COFFINS; ++i) {
            const CombatVec at = combat_encounter_position(game, i);
            if (!(game->coffins_done & (1u << i)) && length_squared(subtract(at, game->player)) <= 25)
                return start_fight(game, i, at, &GRAVEYARD_COFFINS[game->keys]);
        }
    } else if (game->map == PROGRESS_MAP_DESERT && game->tier == 1 && game->stage == 0 &&
               game->grave_step < COMBAT_GRAVE_STEPS) {
        const CombatVec at = combat_encounter_position(game, game->grave_step);
        if (length_squared(subtract(at, game->player)) <= 1.5f * 1.5f)
            return start_fight(game, game->grave_step, at, &DESERT_GRAVES[game->grave_step]);
    }
    return false;
}

bool combat_near_coffin(const Combat *game)
{
    if (game->map != PROGRESS_MAP_GRAVEYARD || game->crypt.area != CRYPT_OUTDOOR ||
        game->fight_active || game->keys == COMBAT_COFFINS)
        return false;
    for (unsigned i = 0; i < COMBAT_COFFINS; ++i)
        if (!(game->coffins_done & (1u << i)) &&
            length_squared(subtract(combat_encounter_position(game, i), game->player)) <= 25)
            return true;
    return false;
}

static void finish_encounter(Combat *game)
{
    game->fight_active = false;
    if (game->map == PROGRESS_MAP_GRAVEYARD) {
        game->coffins_done |= 1u << game->fight_index;
        ++game->keys;
    } else if (++game->grave_step == COMBAT_GRAVE_STEPS) {
        game->grave_boss_defeated = true;
        game->quest_events |= QUEST_EVENT_GRAVE_BOSS;
    }
}
#endif

static void drop_xp(Combat *game, CombatVec position)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game->drops[i].active) {
            game->drops[i] = (CombatDrop){.position = position, .active = true};
            return;
        }
    }
#ifdef COMBAT_OFFLINE
    ++game->xp_banked;
#endif
}

void combat_gain_xp(Combat *game, int amount)
{
#ifdef COMBAT_OFFLINE
    amount += game->xp_banked;
    game->xp_banked = 0;
    const float gain = fminf(fmaxf(upgrades_stat(&game->upgrades, game->character, STAT_XP), 0), 10);
    const float scaled = (float)amount * gain;
    amount = (int)scaled;
    game->xp_fraction += scaled - (float)amount;
    const int whole = (int)game->xp_fraction;
    game->xp_fraction -= (float)whole;
    amount += whole;
#endif
    game->xp += amount;
#ifdef COMBAT_OFFLINE
    // AddXp raises the level for every level the XP pays before the first menu opens.
    unsigned level = game->level;
    for (int xp = game->xp;; ++level) {
        const int cost = (int)(combat_xp_table(level) - combat_xp_table(level - 1));
        if (xp < cost)
            break;
        xp -= cost;
    }
    game->upgrades.pc_level = level - 1;
#endif
}

#ifdef COMBAT_OFFLINE
void combat_drop_orb(Combat *game, CombatVec position, unsigned value)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game->drops[i].active) {
            // Pickup.StartFollowingPlayer starts an orb moving away.
            game->drops[i] = (CombatDrop){position, true, true, (uint16_t)(value - 1), -20};
            return;
        }
    }
    game->xp_banked += (int)value;
}

// Pickup.Update eases an orb's speed to 50 PC units a second; FixedUpdate collects it within half a unit.
static bool orb_arrived(Combat *game, CombatDrop *orb)
{
    const CombatVec gap = subtract(game->player, orb->position);
    const float distance = sqrtf(length_squared(gap));
    const float step = orb->speed / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT);
    if (distance - step < 0.5f / COMBAT_PC_UNITS_PER_WORLD_UNIT)
        return true;
    orb->position.x += gap.x / distance * step;
    orb->position.z += gap.z / distance * step;
    if (orb->speed < 49)
        orb->speed += (50 - orb->speed) * 2.5f / COMBAT_HZ;
    return false;
}
#endif

void combat_collect_pickups(Combat *game)
{
#ifdef COMBAT_OFFLINE
    pots_collect_health(game);
#endif
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        CombatDrop *drop = &game->drops[i];
        if (!drop->active)
            continue;
#ifdef COMBAT_OFFLINE
        const bool collected = drop->flying ? orb_arrived(game, drop)
                                            : length_squared(subtract(drop->position, game->player)) <
                                                  game->pickup_radius_squared;
#else
        const bool collected = length_squared(subtract(drop->position, game->player)) < game->pickup_radius_squared;
#endif
        if (collected) {
            drop->active = false;
            combat_gain_xp(game, 1 + drop->extra);
            open_menu_if_due(game);
            if (game->phase != COMBAT_PLAY)
                return;
        }
    }
}

#ifdef COMBAT_OFFLINE
static bool boss_standing(const Combat *game)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp && game->enemies[i].kind == COMBAT_ENEMY_BOSS)
            return true;
    return false;
}
#endif

void combat_collect_all_xp(Combat *game)
{
    int amount = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->drops[i].active) {
            game->drops[i].active = false;
            amount += 1 + game->drops[i].extra;
        }
    }
    combat_gain_xp(game, amount);
    open_menu_if_due(game);
}

#ifdef COMBAT_OFFLINE
// TrackStats.OnEnemyDied, for the counters the quests read.
static void count_kill(Combat *game, CombatEnemyKind kind, DamageSource source, WeaponKind weapon)
{
    unsigned *stats = game->run_stats;
    ++stats[RUN_STAT_KILLS];
    stats[RUN_STAT_SKELETON_KILLS] += kind == COMBAT_ENEMY_SKELETON || kind == COMBAT_ENEMY_SKELETON_ARMORED;
    // The Forest's ordinary enemy is the Goblin.
    stats[RUN_STAT_GOBLIN_KILLS] += game->map == PROGRESS_MAP_FOREST &&
                                    (kind == COMBAT_ENEMY_NORMAL || kind == COMBAT_ENEMY_GOBLIN_STRONG);
    stats[RUN_STAT_SIR_OOFIE_KILLS] += game->character == &COMBAT_SIR_OOFIE;
    stats[RUN_STAT_CL4NK_KILLS] += game->character == &COMBAT_CL4NK;
    stats[RUN_STAT_SCORPION_MINIBOSS_KILLS] += kind == COMBAT_ENEMY_MINIBOSS_SCORPION;
    stats[RUN_STAT_FINAL_BOSS_KILLS] += kind == COMBAT_ENEMY_BOSS && game->final_boss;
    stats[RUN_STAT_STANDING_STILL_KILLS] += !game->moving;
    stats[RUN_STAT_POISON_KILLS] += source == DAMAGE_POISON;
    // The sword's source is Sword; the Firestaff is the one fire weapon.
    stats[RUN_STAT_SWORD_KILLS] += source == DAMAGE_WEAPON && weapon == WEAPON_SWORD;
    stats[RUN_STAT_FIRE_KILLS] += source == DAMAGE_WEAPON && weapon == WEAPON_FIRESTAFF;
}
#endif

void combat_hit_enemy(Combat *game, unsigned target, unsigned damage)
{
#ifdef COMBAT_OFFLINE
    const DamageSource source = game->hit_source;
    const WeaponKind weapon = game->hit_weapon;
    game->hit_source = DAMAGE_OTHER;
#endif
    CombatEnemy *enemy = &game->enemies[target];
#ifdef COMBAT_OFFLINE
    if (enemy->kind == COMBAT_ENEMY_OVERTIME_GHOST)
        return;
    if (game->crypt.area == CRYPT_BOSS_ROOM && enemy->kind == COMBAT_ENEMY_BOSS && damage != UINT32_MAX) {
        const unsigned scaled = damage * (100 - combat_crypt_armor(game)) + game->crypt.boss_damage_remainder;
        damage = scaled / 100;
        game->crypt.boss_damage_remainder = scaled % 100;
    }
    if (damage != UINT32_MAX)
        steal_health(game);
#endif
    if (enemy->hp > damage) {
        enemy->hp -= damage;
#ifdef COMBAT_OFFLINE
        triggers_hurt(game, target);
#endif
        return;
    }
    ++game->kills;
#ifdef COMBAT_OFFLINE
    // Enemy.GetMoney is 1 for every enemy.
    game->gold += upgrades_stat(&game->upgrades, game->character, STAT_GOLD);
    count_kill(game, enemy->kind, source, weapon);
    triggers_killed(game, target);
    pots_killed(game, enemy->position);
    game->statuses[target] = (CombatStatus){0};
    if (game->fight_active && target == game->fight_slot)
        finish_encounter(game);
    if (game->miniboss_spawn_tick[target]) {
        const unsigned age = game->run_ticks - game->miniboss_spawn_tick[target];
        // Keeps the fastest of the kills waiting to be applied.
        if (!(game->quest_events & QUEST_EVENT_MINIBOSS_KILLED) || age < game->miniboss_kill_age)
            game->miniboss_kill_age = age;
        game->quest_events |= QUEST_EVENT_MINIBOSS_KILLED;
        game->miniboss_spawn_tick[target] = 0;
    }
    if (game->forest_active && game->run_ticks >= game->next_silver_tick) {
        ++game->silver;
        game->next_silver_tick = game->run_ticks + (unsigned)ceilf(60 * COMBAT_HZ / combat_silver_rate(game));
    }
#endif
    if (enemy->kind == COMBAT_ENEMY_BOSS) {
        enemy->hp = 0;
        --game->live;
#ifdef COMBAT_OFFLINE
        if (game->crypt.area != CRYPT_BOSS_ROOM)
            game->quest_events |= QUEST_EVENT_BOSS_KILLED;
        // The portal waits for the last of a cursed stage's bosses.
        if (boss_standing(game))
            return;
#endif
        game->boss_defeated = true;
#ifdef COMBAT_OFFLINE
        if (game->crypt.area == CRYPT_BOSS_ROOM) {
            game->crypt.defeated_at = game->ticks;
            game->portal_open = true;
            game->quest_events |= QUEST_EVENT_GHOST_BOSS;
            clear_room(game);
            return;
        }
        game->portal_open = game->final_boss || game->stage < game->tier;
        game->quest_events |= QUEST_EVENT_STAGE_BOSS;
#else
        game->portal_open = true;
#endif
        combat_collect_all_xp(game);
#ifdef COMBAT_OFFLINE
        if (!game->final_boss && game->ticks < combat_stage_ticks(game) - COMBAT_BOSS_GRACE_TICKS)
            game->ticks = combat_stage_ticks(game) - COMBAT_BOSS_GRACE_TICKS;
#else
        if (game->ticks < combat_stage_ticks(game) - COMBAT_BOSS_GRACE_TICKS)
            game->ticks = combat_stage_ticks(game) - COMBAT_BOSS_GRACE_TICKS;
#endif
    } else if (game->benchmark) {
        *enemy = (CombatEnemy){benchmark_position(target, game->live, game->scattered), 1, COMBAT_ENEMY_NORMAL};
    } else {
        drop_xp(game, enemy->position);
        enemy->hp = 0;
        --game->live;
    }
}

#ifdef COMBAT_OFFLINE
// Points the aim at the nearest live enemy within reach, the lowest slot on a tie; otherwise the aim is unchanged.
static void aim_at_nearest(Combat *game, float reach)
{
    float nearest = INFINITY;
    CombatVec best = {0};
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game->enemies[i].hp)
            continue;
        const CombatVec delta = subtract(game->enemies[i].position, game->player);
        const float distance = length_squared(delta);
        if (distance > 0 && distance < nearest) {
            nearest = distance;
            best = delta;
        }
    }
    if (nearest <= reach * reach)
        game->aim = scale(best, 1 / sqrtf(nearest));
}
#endif

static void fire(Combat *game)
{
    unsigned target = COMBAT_CAPACITY;
    float distance = 13;
#ifdef COMBAT_OFFLINE
    if (!game->benchmark)
        aim_at_nearest(game, distance);
#endif
    game->cooldown = game->interval;
    game->shot_ticks = 4;
    game->shot_end = game->player;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game->enemies[i].hp)
            continue;
        CombatVec delta = subtract(game->enemies[i].position, game->player);
        float forward = delta.x * game->aim.x + delta.z * game->aim.z;
        float side = fabsf(delta.x * game->aim.z - delta.z * game->aim.x);
        if (forward >= 0 && forward < distance && side < 0.55f + forward * 0.12f) {
            target = i;
            distance = forward;
        }
    }
    advance(&game->shot_end, game->aim, distance);
    if (target == COMBAT_CAPACITY)
        return;
    CombatEnemy *enemy = &game->enemies[target];
    game->shot_end = enemy->position;
    combat_hit_enemy(game, target, game->damage);
}

#ifdef COMBAT_FOREST_RUN
// PC distances and per-step speeds in preview units; the builds without PC units keep their tile scale.
#ifdef COMBAT_OFFLINE
static const float SHOT_DISTANCE_SCALE = 1 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
// A PC speed is units per 0.02 s fixed step (ProjectileBase.StepMovement), and the preview ticks at 60 Hz.
static const float SHOT_SPEED_SCALE = 50.0f / COMBAT_HZ / COMBAT_PC_UNITS_PER_WORLD_UNIT;
#else
static const float SHOT_DISTANCE_SCALE = FOREST_TILE_WIDTH / 40.0f, SHOT_SPEED_SCALE = FOREST_TILE_WIDTH / 40.0f;
#endif

static float weapon_value(const Combat *game, WeaponKind kind, UpgradeStat stat, float base)
{
    return (base + game->upgrades.weapon_flat[kind][stat]) * (1 + game->upgrades.weapon_addition[kind][stat]);
}

// WeaponUtility duration: weapon times player, capped at the weapon's maxDuration.
static float weapon_duration(const Combat *game, WeaponKind kind)
{
    const CombatWeapon *weapon = combat_weapon(kind);
    const float duration = weapon_value(game, kind, STAT_DURATION, weapon->attack_duration) *
                           upgrades_stat(&game->upgrades, game->character, STAT_DURATION);
    return weapon->max_duration > 0 ? fminf(duration, weapon->max_duration) : duration;
}

#ifdef COMBAT_OFFLINE
// WeaponUtility size: weapon times player, capped at maxSizeMultiplier when that is above 1.
static float weapon_size(const Combat *game, WeaponKind kind)
{
    const float size = weapon_value(game, kind, STAT_SIZE, 1) *
                       upgrades_stat(&game->upgrades, game->character, STAT_SIZE);
    const float cap = combat_weapon(kind)->max_size;
    return cap > 1 ? fminf(size, cap) : size;
}

static float crit_chance(const Combat *game, WeaponKind kind)
{
    return upgrades_stat(&game->upgrades, game->character, STAT_CRIT_CHANCE) +
           weapon_value(game, kind, STAT_CRIT_CHANCE, combat_weapon(kind)->crit_chance);
}

float combat_crit_chance(const Combat *game)
{
    return crit_chance(game, game->character->weapon.kind);
}

// DamageUtility.GetCritDamageMultiplier: each whole 100% is a tier and the remainder is a roll for one more.
float combat_crit_multiplier(float chance, float roll)
{
    const float whole = floorf(chance);
    const unsigned tier = (unsigned)whole + (roll <= chance - whole);
    if (tier < 2)
        return tier + 1;
    return powf(tier * 0.5f, 2) + tier + 1;
}
#endif

#ifdef COMBAT_OFFLINE
// GiantFork's PreAttack, rolled on a critical hit with the attack's proc coefficient.
static float megacrit(Combat *game, float proc_coefficient)
{
    float chance, multiplier;
    loot_megacrit(game->items, &chance, &multiplier);
    return chance > 0 && upgrades_rng_unit(&game->offense_rng) < chance * proc_coefficient ? multiplier : 1;
}
#endif

// One hit's damage, rounded to the preview's whole health points; share is what an explosion's bystander takes.
static unsigned weapon_damage(Combat *game, WeaponKind kind, float share)
{
    const CombatWeapon *weapon = combat_weapon(kind);
    float damage = weapon_value(game, kind, STAT_DAMAGE, weapon->damage) *
                   upgrades_stat(&game->upgrades, game->character, STAT_DAMAGE);
#ifdef COMBAT_OFFLINE
    const float crit = combat_crit_multiplier(crit_chance(game, kind), upgrades_rng_unit(&game->offense_rng));
    if (crit > 1)
        damage *= (upgrades_stat(&game->upgrades, game->character, STAT_CRIT_DAMAGE) +
                   weapon_value(game, kind, STAT_CRIT_DAMAGE, 0)) * crit *
                  megacrit(game, weapon->proc_coefficient);
    game->run_stats[RUN_STAT_CRITS] += crit > 1;
    damage *= triggers_strike(game);
#endif
    return (unsigned)fmaxf(1, roundf(damage * share));
}

#ifdef COMBAT_OFFLINE
// Damage an item or Thorns deals itself, with the player's damage stat and crit.
unsigned combat_item_damage(Combat *game, float base, float proc_coefficient)
{
    float damage = base * upgrades_stat(&game->upgrades, game->character, STAT_DAMAGE);
    const float crit = combat_crit_multiplier(upgrades_stat(&game->upgrades, game->character, STAT_CRIT_CHANCE),
                                              upgrades_rng_unit(&game->offense_rng));
    if (crit > 1)
        damage *= upgrades_stat(&game->upgrades, game->character, STAT_CRIT_DAMAGE) * crit *
                  megacrit(game, proc_coefficient);
    game->run_stats[RUN_STAT_CRITS] += crit > 1;
    damage *= triggers_strike(game);
    return (unsigned)fmaxf(1, roundf(damage));
}

// Thorns deals its whole part as an attack of its own.
static void retaliate(Combat *game, unsigned attacker)
{
    const float thorns = floorf(upgrades_stat(&game->upgrades, game->character, STAT_THORNS));
    if (thorns >= 1)
        combat_proc_hit(game, attacker, combat_item_damage(game, thorns, 1), 1, 0);
}

// EnemyMovementRb.Knockback: an impulse of up to 5, or 2.25 for a boss that has nearly stopped.
void combat_knock(Combat *game, unsigned slot, CombatVec direction, float knockback)
{
    const CombatEnemyKind kind = game->enemies[slot].kind;
    const EncounterStats *stats = encounter_stats(game, slot);
    if (!stats && kind == COMBAT_ENEMY_BOSS)
        stats = &FOREST_BOSSES[game->stage < 1 ? 0 : 1];
    const float resistance = stats ? stats->knockback_resistance : ENEMY_BASE[kind].knockback_resistance;
    const float length = sqrtf(length_squared(direction));
    // A stunned or frozen body is kinematic.
    if (triggers_held(game, slot))
        return;
    if (knockback <= resistance || knockback <= 0 || length <= 0)
        return;
    CombatVec *velocity = &game->knockback[slot];
    if (stats && length_squared(*velocity) > stats->speed * stats->speed + 2.25f * 2.25f)
        return;
    advance(velocity, direction, 10 * fminf(knockback - resistance, stats ? 2.25f : 5) / length);
}

static float weapon_knockback(const Combat *game, WeaponKind kind)
{
    return weapon_value(game, kind, STAT_KNOCKBACK, combat_weapon(kind)->knockback) *
           upgrades_stat(&game->upgrades, game->character, STAT_KNOCKBACK);
}
#endif

// One weapon hit on an enemy, pushing a survivor along away.
static void strike(Combat *game, WeaponKind kind, unsigned slot, CombatVec away, float share)
{
    const unsigned damage = weapon_damage(game, kind, share);
#ifdef COMBAT_OFFLINE
    game->hit_source = DAMAGE_WEAPON;
    game->hit_weapon = kind;
    combat_proc_hit(game, slot, damage, combat_weapon(kind)->proc_coefficient, weapon_knockback(game, kind));
    if (game->enemies[slot].hp)
        combat_knock(game, slot, away, weapon_knockback(game, kind));
#else
    (void)away;
    combat_hit_enemy(game, slot, damage);
#endif
}

#ifdef COMBAT_OFFLINE
// SwordProjectilePrefab's projectileRadius and WeaponData.spawnOffset.z, in PC units.
static const float SWORD_RADIUS = 5.25f, SWORD_OFFSET = 2.5f;

// ProjectileMelee hits each enemy in the zone once; the preview turns the swing to the nearest enemy.
static void swing_sword(Combat *game)
{
    const float size = weapon_size(game, WEAPON_SWORD);
    const float radius = SWORD_RADIUS * SHOT_DISTANCE_SCALE * size, offset = SWORD_OFFSET * SHOT_DISTANCE_SCALE * size;
    ++game->run_stats[RUN_STAT_PROJECTILES];
    game->shot_ticks = (unsigned)ceilf(weapon_duration(game, WEAPON_SWORD) * COMBAT_HZ);
    game->shot_end = game->player;
    aim_at_nearest(game, offset + radius);
    advance(&game->shot_end, game->aim, offset);
    game->sword_radius = radius;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp &&
            length_squared(subtract(game->enemies[i].position, game->shot_end)) <= radius * radius)
            strike(game, WEAPON_SWORD, i, subtract(game->enemies[i].position, game->player), 1);
}
#endif

static unsigned nearest_enemy(const Combat *game, CombatVec position, float range, unsigned exclude)
{
    float distance = range * range;
    unsigned target = COMBAT_CAPACITY;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (i == exclude || !game->enemies[i].hp)
            continue;
        float current = length_squared(subtract(game->enemies[i].position, position));
        if (current < distance) {
            distance = current;
            target = i;
        }
    }
    return target;
}

#ifdef COMBAT_OFFLINE
// CFGameSettings.random_enemy_targeting's default.
static const float RANDOM_TARGETING = 0.75f;

static unsigned random_enemy(Combat *game, CombatVec position, float range)
{
    unsigned found[COMBAT_CAPACITY], count = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp && length_squared(subtract(game->enemies[i].position, position)) < range * range)
            found[count++] = i;
    return count ? found[upgrades_rng_below(&game->offense_rng, count)] : COMBAT_CAPACITY;
}
#endif

// EnemyTargeting.GetEnemy: a volley's first shot is aimed, and most later ones pick at random.
static unsigned pick_target(Combat *game, CombatVec from, float range, unsigned index)
{
#ifdef COMBAT_OFFLINE
    if (index && floorf((index + 1) * RANDOM_TARGETING) > floorf(index * RANDOM_TARGETING))
        return random_enemy(game, from, range);
#else
    (void)index;
#endif
    return nearest_enemy(game, from, range, COMBAT_CAPACITY);
}

static void shot_set_target(const Combat *game, CombatShot *shot, unsigned target)
{
    if (target == COMBAT_CAPACITY) {
        shot->ticks_left = 0;
        return;
    }
    shot->target = target;
    shot->target_id = game->forest_enemy_id[target];
}

static void shot_point_at(const Combat *game, CombatShot *shot, unsigned target)
{
    if (target == COMBAT_CAPACITY) {
        shot->ticks_left = 0;
        return;
    }
    const CombatVec delta = subtract(game->enemies[target].position, shot->position);
    const float distance = sqrtf(length_squared(delta));
    shot->direction = distance > 0 ? scale(delta, 1 / distance) : (CombatVec){1, 0};
}

static float shot_speed(const Combat *game, WeaponKind kind)
{
    return weapon_value(game, kind, STAT_PROJECTILE_SPEED, combat_weapon(kind)->projectile_speed) *
           upgrades_stat(&game->upgrades, game->character, STAT_PROJECTILE_SPEED);
}

// A free shot leaving the player, or NULL with the array full, which drops the shot.
static CombatShot *new_shot(Combat *game, WeaponKind kind)
{
    const CombatWeapon *weapon = combat_weapon(kind);
    for (unsigned i = 0; i < COMBAT_SHOT_CAPACITY; ++i) {
        CombatShot *shot = &game->shots[i];
        if (shot->ticks_left)
            continue;
        const float bounces = weapon_value(game, kind, STAT_PROJECTILE_BOUNCES, weapon->bounces) +
                              upgrades_stat(&game->upgrades, game->character, STAT_PROJECTILE_BOUNCES);
        bool limited = weapon->can_bounce;
#ifdef COMBAT_OFFLINE
        // The Bow counts its pierces with the same limit.
        limited |= kind == WEAPON_BOW;
        ++game->run_stats[RUN_STAT_PROJECTILES];
#endif
        *shot = (CombatShot){.position = game->player, .speed = shot_speed(game, kind) * SHOT_SPEED_SCALE,
                             .weapon = kind, .target = COMBAT_CAPACITY,
                             .bounces_left = limited ? (unsigned)fmaxf(0, bounces) : 0,
                             .ticks_left = (unsigned)ceilf(weapon_duration(game, kind) * COMBAT_HZ)};
        return shot;
    }
    return NULL;
}

#ifdef COMBAT_OFFLINE
// spawnOffset.z of the Bone, Bow and Shotgun in PC units, and Mathf.Deg2Rad.
static const float MUZZLE_OFFSET = 1, RADIANS = 3.14159265f / 180;

static CombatVec turned(CombatVec direction, float degrees)
{
    const float c = cosf(degrees * RADIANS), s = sinf(degrees * RADIANS);
    return (CombatVec){direction.x * c - direction.z * s, direction.x * s + direction.z * c};
}

// The i-th of a fan spread evenly over +-half degrees; a single projectile goes straight.
static float fan_angle(unsigned index, unsigned count, float half)
{
    return count > 1 ? -half + 2 * half * index / (count - 1) : 0;
}

static CombatVec toward(CombatVec from, CombatVec to, CombatVec fallback)
{
    const CombatVec delta = subtract(to, from);
    const float distance = sqrtf(length_squared(delta));
    return distance > 0 ? scale(delta, 1 / distance) : fallback;
}

// ProjectileAxe.TryInit 0x4E1990: no target, fanned +-12 degrees an axe around the facing.
static void throw_axe(Combat *game, unsigned index, unsigned count)
{
    CombatShot *shot = new_shot(game, WEAPON_AXE);
    if (!shot)
        return;
    shot->origin = game->player;
    shot->direction = turned(game->facing, fan_angle(index, count, fminf(12.0f * count, 348)));
}

// ProjectileArrow.TryInit 0x4E0CA0: the first arrow aims within the stopping distance, and the rest fan around it.
static void loose_arrow(Combat *game, CombatWeaponSlot *slot, unsigned count)
{
    const CombatWeapon *weapon = combat_weapon(WEAPON_BOW);
    // GetArrowSpeed 0x44C8A0, in PC units a 0.02 s step.
    const float speed = shot_speed(game, WEAPON_BOW) + 0.25f * weapon_size(game, WEAPON_BOW);
    if (!slot->fired) {
        const float stop = speed * weapon_duration(game, WEAPON_BOW) / 0.02f / 2;
        const unsigned target = pick_target(game, game->player,
                                            fminf(stop, weapon->spawn_range) * SHOT_DISTANCE_SCALE, 0);
        slot->aim = target == COMBAT_CAPACITY ? (CombatVec){0, 0}
                    : toward(game->player, game->enemies[target].position, game->facing);
    }
    if (!length_squared(slot->aim))
        return;
    CombatShot *shot = new_shot(game, WEAPON_BOW);
    if (!shot)
        return;
    shot->direction = turned(slot->aim, fan_angle(slot->fired, count, fminf(2.5f * count, 357.5f)));
    shot->speed = speed * SHOT_SPEED_SCALE;
    shot->reduction = shot->speed / shot->ticks_left;
    advance(&shot->position, shot->direction, MUZZLE_OFFSET * SHOT_DISTANCE_SCALE);
}

// ProjectileShotgun.CheckZone 0x4F1E00: a radius-20 cone of 35 degrees, built from the spheres of 0x3C5FD0.
static void shotgun_blast(Combat *game)
{
    const CombatWeapon *weapon = combat_weapon(WEAPON_SHOTGUN);
    const float length = 20 * weapon_size(game, WEAPON_SHOTGUN), spread = tanf(35 * RADIANS);
    const unsigned target = pick_target(game, game->player, weapon->spawn_range * SHOT_DISTANCE_SCALE, 0);
    const CombatVec aim = target == COMBAT_CAPACITY
                              ? game->facing
                              : toward(game->player, game->enemies[target].position, game->facing);
    CombatVec origin = game->player;
    advance(&origin, aim, MUZZLE_OFFSET * SHOT_DISTANCE_SCALE);
    ++game->run_stats[RUN_STAT_PROJECTILES];

    CombatCone *cone = &game->cone;
    const float growth = (spread * length - 1) / length;
    float at = 0;
    cone->count = 0;
    cone->ticks = COMBAT_HZ / 5;
    while (cone->count < COMBAT_CONE_SPHERES - 1 && at < length) {
        cone->center[cone->count] = origin;
        advance(&cone->center[cone->count], aim, at * SHOT_DISTANCE_SCALE);
        cone->radius[cone->count++] = (1 + growth * at) * SHOT_DISTANCE_SCALE;
        const float step = 2 * (1 + growth * at) / (1 - growth);
        if (at + step >= length)
            break;
        at += step;
    }
    cone->center[cone->count] = origin;
    advance(&cone->center[cone->count], aim, length * SHOT_DISTANCE_SCALE);
    cone->radius[cone->count++] = spread * length * SHOT_DISTANCE_SCALE;

    // PreInit 0x4F2C00: each projectile past the first adds a quarter of the damage.
    const int extra = (int)upgrades_stat(&game->upgrades, game->character, STAT_PROJECTILES) +
                      (int)weapon_value(game, WEAPON_SHOTGUN, STAT_PROJECTILES, weapon->projectiles) - 1;
    const float boost = 1 + 0.25f * (extra > 0 ? extra : 0), reach = length * SHOT_DISTANCE_SCALE;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game->enemies[i].hp)
            continue;
        const float distance = sqrtf(length_squared(subtract(game->enemies[i].position, game->player)));
        bool inside = false;
        for (unsigned s = 0; s < cone->count && !inside; ++s)
            inside = length_squared(subtract(game->enemies[i].position, cone->center[s])) <=
                     cone->radius[s] * cone->radius[s];
        if (!inside || distance > reach)
            continue;
        const float falloff = fmaxf(0, fminf(1, (distance - reach) / (0.2f * reach - reach)));
        strike(game, WEAPON_SHOTGUN, i, subtract(game->enemies[i].position, game->player), falloff * boost);
    }
}
#endif

static void emit_shot(Combat *game, CombatWeaponSlot *slot)
{
    const WeaponKind kind = slot->kind;
    const CombatWeapon *weapon = combat_weapon(kind);
#ifdef COMBAT_OFFLINE
    if (kind == WEAPON_AXE) {
        throw_axe(game, slot->fired, slot->fired + slot->pending);
        return;
    }
    if (kind == WEAPON_BOW) {
        loose_arrow(game, slot, slot->fired + slot->pending);
        return;
    }
    if (kind == WEAPON_SHOTGUN) {
        shotgun_blast(game);
        return;
    }
#endif
    // A weapon with nothing in range spends the shot.
    const unsigned target = pick_target(game, game->player, weapon->spawn_range * SHOT_DISTANCE_SCALE, slot->fired);
    if (target == COMBAT_CAPACITY)
        return;
    CombatShot *shot = new_shot(game, kind);
    if (!shot)
        return;
    if (kind == WEAPON_DAGGER)
        shot_set_target(game, shot, target);
    else
        shot_point_at(game, shot, target);
#ifdef COMBAT_OFFLINE
    if (kind == WEAPON_BONE)
        advance(&shot->position, shot->direction, MUZZLE_OFFSET * SHOT_DISTANCE_SCALE);
#endif
}

static void start_volley(Combat *game, CombatWeaponSlot *slot)
{
    const CombatWeapon *weapon = combat_weapon(slot->kind);
    const float attack_speed = upgrades_stat(&game->upgrades, game->character, STAT_ATTACK_SPEED);
    float count = weapon_value(game, slot->kind, STAT_PROJECTILES, weapon->projectiles) +
                  upgrades_stat(&game->upgrades, game->character, STAT_PROJECTILES);
#ifdef COMBAT_OFFLINE
    // GetAttackQuantity 0x4346F0: the Shotgun always fires two blasts.
    if (slot->kind == WEAPON_SHOTGUN)
        count = 2;
#endif
    slot->pending = (unsigned)fminf(COMBAT_SHOT_CAPACITY, fmaxf(1, count));
    const float burst = fmaxf(weapon->burst_time / slot->pending, weapon->min_burst_interval) / attack_speed;
    // GetBurstInterval 0x434840: without a burst time the whole volley leaves at once.
    slot->interval = weapon->burst_time > 0 ? (unsigned)fmaxf(1, ceilf(burst * COMBAT_HZ)) : 0;
    slot->wait = slot->fired = 0;
    slot->cooldown = slot->interval * slot->pending +
                     (unsigned)ceilf(weapon->end_cooldown * COMBAT_HZ / attack_speed);
}

// ProjectileBase.Set scales the hit radius by the weapon's share of the size bonus.
static float shot_radius(const Combat *game, WeaponKind kind)
{
    float radius = 0.4f;
#ifdef COMBAT_OFFLINE
    radius *= 1 + (weapon_size(game, kind) - 1) * combat_weapon(kind)->size_multiplier;
#else
    (void)game;
    (void)kind;
#endif
    return radius;
}

// ProjectileBluetooth: follows its enemy and picks another when that one dies.
static void advance_homing(Combat *game, CombatShot *shot)
{
    unsigned target = shot->target;
    const float range = combat_weapon(shot->weapon)->spawn_range * SHOT_DISTANCE_SCALE;
    if (!game->enemies[target].hp || game->forest_enemy_id[target] != shot->target_id) {
        target = nearest_enemy(game, shot->position, range, target);
        shot_set_target(game, shot, target);
        if (!shot->ticks_left)
            return;
    }
    const CombatVec delta = subtract(game->enemies[target].position, shot->position);
    const float distance = sqrtf(length_squared(delta));
    if (distance > shot_radius(game, shot->weapon)) {
        advance(&shot->position, delta, fminf(1, shot->speed / distance));
        return;
    }
    strike(game, shot->weapon, target, delta, 1);
    if (!shot->bounces_left) {
        shot->ticks_left = 0;
        return;
    }
    --shot->bounces_left;
    shot_set_target(game, shot, nearest_enemy(game, shot->position, range, target));
}

// The first enemy this step's sweep touches, and how far along the step; the last one struck is passed through.
static unsigned first_contact(const Combat *game, const CombatShot *shot, float *along)
{
    const float radius = shot_radius(game, shot->weapon);
    unsigned found = COMBAT_CAPACITY;
    float nearest = shot->speed;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game->enemies[i].hp || (i == shot->target && game->forest_enemy_id[i] == shot->target_id))
            continue;
#ifdef COMBAT_OFFLINE
        if (shot->struck[i / 32] & UINT32_C(1) << i % 32)
            continue;
#endif
        const CombatVec delta = subtract(game->enemies[i].position, shot->position);
        const float ahead = delta.x * shot->direction.x + delta.z * shot->direction.z;
        const float side = length_squared(delta) - ahead * ahead;
        if (side > radius * radius)
            continue;
        const float half = sqrtf(radius * radius - side), entry = fmaxf(0, ahead - half);
        if (ahead + half < 0 || entry > nearest || (found != COMBAT_CAPACITY && entry == nearest))
            continue;
        found = i;
        nearest = entry;
    }
    *along = found == COMBAT_CAPACITY ? shot->speed : nearest;
    return found;
}

#ifdef COMBAT_OFFLINE
// FireballProjectile's explosionRadius in PC units, and what ProjectileExploding.Hitscan leaves bystanders.
static const float EXPLOSION_RADIUS = 5, EXPLOSION_SHARE = 0.75f;

static void explode(Combat *game, const CombatShot *shot, unsigned struck)
{
    const float radius = EXPLOSION_RADIUS * SHOT_DISTANCE_SCALE * weapon_size(game, shot->weapon);
    game->blast = shot->position;
    game->blast_radius = radius;
    game->blast_ticks = COMBAT_HZ / 5;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp &&
            length_squared(subtract(game->enemies[i].position, shot->position)) <= radius * radius)
            strike(game, shot->weapon, i, subtract(game->enemies[i].position, game->player),
                   i == struck ? 1 : EXPLOSION_SHARE);
}
#endif

#ifdef COMBAT_OFFLINE
// ProjectileArrow.MyFixedUpdate 0x4E0C00 slows before the step; HitEnemy 0x42BDB0 pierces each enemy once.
static void advance_arrow(Combat *game, CombatShot *shot)
{
    shot->speed = fmaxf(0, shot->speed - shot->reduction);
    float along;
    for (unsigned hit; shot->ticks_left && (hit = first_contact(game, shot, &along)) != COMBAT_CAPACITY;) {
        shot->struck[hit / 32] |= UINT32_C(1) << hit % 32;
        strike(game, shot->weapon, hit, shot->direction, 1);
        // A dead enemy's slot can hold a new one.
        if (!game->enemies[hit].hp)
            shot->struck[hit / 32] &= ~(UINT32_C(1) << hit % 32);
        if (!shot->bounces_left)
            shot->ticks_left = 0;
        else
            --shot->bounces_left;
    }
    advance(&shot->position, shot->direction, shot->speed);
}

// The Axe prefab's projectileRadius in PC units, its collisionCooldown and ProjectileAxe.moveTime.
static const float AXE_RADIUS = 3.2f, AXE_CHECK_SECONDS = 0.25f, AXE_MOVE_SECONDS = 0.3f;

// ProjectileAxe.MyUpdate 0x4E17C0 eases out and stays; CheckDamage 0x4E1320 counts the axes covering each enemy.
static void advance_axe(Combat *game, CombatShot *shot, unsigned char covered[COMBAT_CAPACITY])
{
    const float radius = AXE_RADIUS * weapon_size(game, shot->weapon);
    const float t = fminf(1, ++shot->age / (AXE_MOVE_SECONDS * COMBAT_HZ)), half = t < 0.5f ? 2 * t : 2 - 2 * t;
    const float curve = sqrtf(fmaxf(0, 1 - half * half)), eased = t < 0.5f ? (1 - curve) / 2 : (1 + curve) / 2;
    shot->position = shot->origin;
    advance(&shot->position, shot->direction, (1.1f * radius + 3.4f) * SHOT_DISTANCE_SCALE * eased);
    if ((shot->age - 1) % (unsigned)(AXE_CHECK_SECONDS * COMBAT_HZ))
        return;
    const float reach = radius * SHOT_DISTANCE_SCALE;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (game->enemies[i].hp && covered[i] < UCHAR_MAX &&
            length_squared(subtract(game->enemies[i].position, shot->position)) <= reach * reach)
            ++covered[i];
}
#endif

// ProjectileBasic keeps its launch direction; a ricochet or an explosion happens on what it touches.
static void advance_straight(Combat *game, CombatShot *shot)
{
    float along;
    const unsigned hit = first_contact(game, shot, &along);
    advance(&shot->position, shot->direction, along);
    if (hit == COMBAT_CAPACITY)
        return;
#ifdef COMBAT_OFFLINE
    if (shot->weapon == WEAPON_FIRESTAFF) {
        explode(game, shot, hit);
        shot->ticks_left = 0;
        return;
    }
#endif
    shot_set_target(game, shot, hit);
    strike(game, shot->weapon, hit, shot->direction, 1);
    if (!shot->bounces_left) {
        shot->ticks_left = 0;
        return;
    }
    --shot->bounces_left;
    const float range = combat_weapon(shot->weapon)->spawn_range * SHOT_DISTANCE_SCALE;
#ifdef COMBAT_OFFLINE
    // ProjectileBasic.FindMovementDirection 0x44A7F0 targets as a later shot and may pick the struck enemy.
    if (shot->weapon == WEAPON_BONE) {
        shot_point_at(game, shot, pick_target(game, shot->position, range, 1));
        return;
    }
#endif
    shot_point_at(game, shot, nearest_enemy(game, shot->position, range, hit));
}

#ifdef COMBAT_OFFLINE
static void stop_attacks(Combat *game)
{
    for (unsigned i = 0; i < game->weapon_count; ++i) {
        CombatWeaponSlot *slot = &game->weapons[i];
        *slot = (CombatWeaponSlot){.kind = slot->kind};
    }
}

static void reset_weapons(Combat *game)
{
    memset(game->shots, 0, sizeof game->shots);
    game->blast_ticks = game->cone.ticks = 0;
    game->facing = (CombatVec){0, -1};
    stop_attacks(game);
}
#endif

// Slots stay in the order the weapons were taken.
static void sync_weapons(Combat *game)
{
    unsigned kept = 0;
    for (unsigned i = 0; i < game->weapon_count; ++i)
        if (game->upgrades.level[upgrade_for_weapon(game->weapons[i].kind)])
            game->weapons[kept++] = game->weapons[i];
    game->weapon_count = kept;
    for (unsigned id = 0; id < UPGRADE_COUNT && game->weapon_count < UPGRADE_WEAPON_SLOTS; ++id) {
        const int kind = upgrade_weapon((UpgradeId)id);
        if (kind < 0 || !game->upgrades.level[id])
            continue;
        unsigned i = 0;
        while (i < game->weapon_count && game->weapons[i].kind != (WeaponKind)kind)
            ++i;
        if (i == game->weapon_count)
            game->weapons[game->weapon_count++] = (CombatWeaponSlot){.kind = (WeaponKind)kind};
    }
}

static void tick_weapons(Combat *game)
{
    sync_weapons(game);
    if (game->blast_ticks)
        --game->blast_ticks;
#ifdef COMBAT_OFFLINE
    if (game->cone.ticks)
        --game->cone.ticks;
    unsigned char covered[COMBAT_CAPACITY] = {0};
#endif
    for (unsigned i = 0; i < game->weapon_count; ++i) {
        CombatWeaponSlot *slot = &game->weapons[i];
        if (!slot->cooldown || !--slot->cooldown)
            start_volley(game, slot);
        if (!slot->pending || (slot->wait && --slot->wait))
            continue;
        do {
#ifdef COMBAT_OFFLINE
            if (slot->kind == WEAPON_SWORD)
                swing_sword(game);
            else
#endif
                emit_shot(game, slot);
            // A kill can end every attack, which clears this slot.
            if (!slot->pending)
                break;
            --slot->pending;
            ++slot->fired;
            slot->wait = slot->interval;
        } while (slot->pending && !slot->interval);
    }
    for (unsigned i = 0; i < COMBAT_SHOT_CAPACITY && game->phase == COMBAT_PLAY; ++i) {
        CombatShot *shot = &game->shots[i];
        if (!shot->ticks_left)
            continue;
#ifdef COMBAT_OFFLINE
        if (shot->weapon == WEAPON_AXE)
            advance_axe(game, shot, covered);
        else if (shot->weapon == WEAPON_BOW)
            advance_arrow(game, shot);
        else
#endif
        if (shot->weapon == WEAPON_DAGGER)
            advance_homing(game, shot);
        else
            advance_straight(game, shot);
        if (shot->ticks_left)
            --shot->ticks_left;
    }
#ifdef COMBAT_OFFLINE
    // TryPopDamage 0x4E2080: one hit an enemy, multiplied by the axes that covered it.
    for (unsigned i = 0; i < COMBAT_CAPACITY && game->phase == COMBAT_PLAY; ++i)
        if (covered[i] && game->enemies[i].hp)
            strike(game, WEAPON_AXE, i, subtract(game->enemies[i].position, game->player), covered[i]);
#endif
}
#endif

#ifdef COMBAT_OFFLINE
// EnemyMovementRb.MyFixedUpdate: knockback fades at 2.5 a second and stops at 1 unit a second.
static void drift(Combat *game, unsigned slot, bool tiles)
{
    CombatVec *velocity = &game->knockback[slot], *position = &game->enemies[slot].position;
    if (!velocity->x && !velocity->z)
        return;
    *velocity = scale(*velocity, 1 - 2.5f / COMBAT_HZ);
    if (length_squared(*velocity) <= 1) {
        *velocity = (CombatVec){0, 0};
        return;
    }
    const float step = 1 / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT);
    if (tiles) {
        advance_on_forest(&game->forest, position, *velocity, step, NULL);
        return;
    }
    advance(position, *velocity, step);
    if (game->desert_active)
        *position = keep_on_ground(game, *position, 0);
}
#endif

// World units a tick.
static float enemy_step(const Combat *game, unsigned slot)
{
#ifdef COMBAT_OFFLINE
    const EncounterStats *stats = encounter_stats(game, slot);
    float pc_speed = stats ? stats->speed : 0;
    if (!stats && game->map == PROGRESS_MAP_GRAVEYARD && !game->final_swarm)
        pc_speed = GRAVEYARD_CARDS[game->enemies[slot].kind].speed;
    if (pc_speed > 0)
        return pc_speed / (COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT);
#else
    (void)game;
    (void)slot;
#endif
    return 0.042f;
}

static void chase(Combat *game)
{
#ifdef COMBAT_OFFLINE
    // Read once: enemies touching in the step of a hit still attack, are refused and start their cooldowns.
    const bool blocked = game->contact_block;
#endif
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        CombatEnemy *enemy = &game->enemies[i];
        if (!enemy->hp)
            continue;
        CombatVec target = game->player;
#ifdef COMBAT_FOREST_RUN
        bool tiles = game->forest_active;
#ifdef COMBAT_OFFLINE
        tiles &= !game->desert_active;
#endif
        if (tiles) {
            int cell = forest_cell(enemy->position.x, enemy->position.z);
            if (cell != game->route_target && cell >= 0 && game->routes[cell] >= 0)
                target = tile_center(game->routes[cell]);
        }
#endif
        CombatVec delta = subtract(target, enemy->position);
        float length = length_squared(delta);
        bool stopped = false;
#ifdef COMBAT_OFFLINE
        // Stopped time holds every enemy where it is, as a stun or a freeze holds one.
        stopped = triggers_time_frozen(game) || triggers_held(game, i);
        if (!stopped)
            drift(game, i, tiles);
#endif
        if (length > 0.36f) {
            if (stopped)
                continue;
            const float step = enemy_step(game, i) / sqrtf(length);
#ifdef COMBAT_FOREST_RUN
            if (tiles) {
                advance_on_forest(&game->forest, &enemy->position, delta, step, NULL);
                continue;
            }
#endif
            advance(&enemy->position, delta, step);
#ifdef COMBAT_OFFLINE
            if (game->desert_active)
                enemy->position = keep_on_ground(game, enemy->position, 0);
#endif
        } else if (!game->benchmark) {
#ifdef COMBAT_HARNESS
            if (game->harness.invulnerable)
                continue;
#endif
#ifdef COMBAT_OFFLINE
            if (blocked || game->phase != COMBAT_PLAY || game->run_ticks < game->contact_ready[i])
                continue;
            game->contact_ready[i] = game->run_ticks + CONTACT_COOLDOWN_TICKS;
            damage_player(game, contact_damage(game, i), true, i);
#else
            if (game->hit_cooldown)
                continue;
            game->hit_cooldown = COMBAT_HZ;
            game->health -= 1 < game->health ? 1 : game->health;
            if (!game->health)
                game->phase = COMBAT_DEFEAT;
#endif
        }
    }
}

void combat_tick(Combat *game, CombatInput input)
{
    if (game->phase != COMBAT_PLAY)
        return;
#ifdef COMBAT_HARNESS
    if (game->harness.frozen)
        return;
#endif
    ++game->ticks;
#ifdef COMBAT_OFFLINE
    ++game->run_ticks;
    if (game->hit_cooldown)
        --game->hit_cooldown;
    if (game->contact_block)
        --game->contact_block;
    // The quests that wait on a clock are checked once a second, counted from the last damage.
    if ((game->run_ticks - game->hurt_tick) % COMBAT_HZ == 1)
        game->quest_events |= QUEST_EVENT_TIMER;
    if (!game->benchmark)
        tick_vitals(game);
    if (game->run_ticks % COMBAT_HZ == 0 && (game->items[ITEM_BeefyRing] || game->items[ITEM_SpikyShield]))
        combat_refresh_items(game, true);
    if (game->map == PROGRESS_MAP_GRAVEYARD && !game->benchmark && !game->boss_defeated &&
        game->ticks < combat_stage_ticks(game) && game->ticks % (60 * COMBAT_HZ) == 0)
        draw_graveyard_card(game);
#endif
    float speed = length_squared(input.move);
    const float step = PLAYER_SPEED * upgrades_stat(&game->upgrades, game->character, STAT_MOVE_SPEED);
    float movement = speed > 1 ? step / sqrtf(speed) : step;
#ifdef COMBAT_OFFLINE
    const CombatVec stood = game->player;
    const float stood_height = game->player_height;
#endif
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active) {
#ifdef COMBAT_OFFLINE
        if (game->desert_active) {
            advance_on_desert(game, input.move, movement);
        } else {
            advance_on_forest(&game->forest, &game->player, input.move, movement, &game->player_height);
            update_routes(game);
        }
        // A step down of up to 45 degrees keeps the feet on the ground.
        tick_vertical(game, input.jump, movement * 1.5f);
        const bool airborne = game->air_ticks > 0;
        if (airborne != game->loot.airborne) {
            game->loot.airborne = airborne;
            if (game->items[ITEM_Scarf])
                combat_refresh_items(game, false);
        }
#else
        advance_on_forest(&game->forest, &game->player, input.move, movement, NULL);
        update_routes(game);
#endif
    } else
#endif
    {
        advance(&game->player, input.move, movement);
        game->player.x = fmaxf(-COMBAT_ARENA, fminf(COMBAT_ARENA, game->player.x));
        game->player.z = fmaxf(-COMBAT_ARENA, fminf(COMBAT_ARENA, game->player.z));
    }
#ifdef COMBAT_OFFLINE
    game->moving = game->player.x != stood.x || game->player.z != stood.z || game->player_height != stood_height;
    triggers_tick(game);
    tick_crypt(game);
    shrines_tick(game);
    if (game->phase != COMBAT_PLAY)
        return;
#endif
#ifdef COMBAT_OFFLINE
    const float stride = length_squared(input.move);
    if (stride > 0)
        game->facing = scale(input.move, 1 / sqrtf(stride));
#endif
    float aim = length_squared(input.aim);
    if (aim > 0)
        game->aim = scale(input.aim, 1 / sqrtf(aim));
    if (game->shot_ticks)
        --game->shot_ticks;
#ifndef COMBAT_OFFLINE
    if (game->hit_cooldown)
        --game->hit_cooldown;
#endif
    if (!game->benchmark) {
        combat_collect_pickups(game);
        if (game->phase != COMBAT_PLAY)
            return;
#ifdef COMBAT_OFFLINE
        if (game->crypt.area != CRYPT_TIMED && game->crypt.area != CRYPT_BOSS_ROOM)
#endif
        {
            advance_stage_clock(game);
#ifdef COMBAT_OFFLINE
            if (game->final_swarm && game->swarm_ticks && game->swarm_ticks % COMBAT_HZ == 0)
                game->quest_events |= QUEST_EVENT_TIMER;
#endif
            if (game->final_swarm) {
                if (game->swarm_ticks % (COMBAT_HZ / 2) == 0)
                    swarm_spawn(game);
            } else if (!game->boss_defeated && game->ticks % COMBAT_HZ == 0 && !game->final_boss) {
#ifdef COMBAT_OFFLINE
                tick_miniboss_timeline(game);
#endif
                if (game->live < 60)
                    spawn(game);
#ifdef COMBAT_OFFLINE
                if (game->map == PROGRESS_MAP_GRAVEYARD)
                    spawn_graveyard_swarm(game);
#endif
            }
        }
    }
    chase(game);
    if (game->phase != COMBAT_PLAY)
        return;
#ifdef COMBAT_FOREST_RUN
    if (game->forest_active) {
        tick_weapons(game);
        return;
    }
#endif
    if (!game->cooldown || !--game->cooldown)
        fire(game);
}

bool combat_can_interact(const Combat *game)
{
#ifdef COMBAT_OFFLINE
    if (game->map == PROGRESS_MAP_GRAVEYARD &&
        (game->crypt.area != CRYPT_OUTDOOR || game->keys < COMBAT_COFFINS))
        return false;
#endif
    return game->phase == COMBAT_PLAY && !game->boss_spawned && length_squared(subtract(game->spawner, game->player)) <= 25;
}

void combat_format_clock(unsigned ticks, char *out, unsigned size)
{
    const unsigned seconds = ticks / COMBAT_HZ;
    snprintf(out, size, "%u:%02u", seconds / 60, seconds % 60);
}

static float boss_hp(const Combat *game)
{
#ifdef COMBAT_OFFLINE
    const EncounterStats *stats = stage_boss_stats(game);
    return stats ? stats->hp : FOREST_BOSSES[game->stage < 1 ? 0 : 1].hp;
#else
    (void)game;
    return COMBAT_BOSS_HP;
#endif
}

#ifdef COMBAT_OFFLINE
// SpawnStageBoss: one more boss a curse, each a 7 PC step in a random direction from the last.
static void spawn_cursed_bosses(Combat *game)
{
    CombatVec at = game->spawner;
    unsigned left = game->boss_curses;
    for (unsigned i = 0; i < COMBAT_CAPACITY && left; ++i) {
        if (game->enemies[i].hp)
            continue;
        const float up = 2 * upgrades_rng_unit(&game->shrine_rng) - 1;
        const float turn = 6.2831853f * upgrades_rng_unit(&game->shrine_rng);
        const float reach = 7 / COMBAT_PC_UNITS_PER_WORLD_UNIT * sqrtf(1 - up * up);
        at.x += reach * cosf(turn);
        at.z += reach * sinf(turn);
        set_run_enemy(game, i, at, boss_hp(game), COMBAT_ENEMY_BOSS);
        --left;
    }
}
#endif

bool combat_interact(Combat *game)
{
#ifdef COMBAT_OFFLINE
    if (game->phase == COMBAT_PLAY && combat_has_final_portal(game) &&
        length_squared(subtract(game->spawner, game->player)) <= 25) {
        enter_final_arena(game);
        return true;
    }
    if (game->phase == COMBAT_PLAY && interact_encounter(game))
        return true;
    if (shrines_press(game) || open_chest(game) || pots_press(game) || pots_take_luck_drop(game))
        return true;
#endif
    if (!combat_can_interact(game))
        return false;
#ifdef COMBAT_OFFLINE
    if (game->map == PROGRESS_MAP_GRAVEYARD) {
        enter_crypt(game, CRYPT_TIMED);
        return true;
    }
#endif
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->enemies[i].hp)
            continue;
        set_run_enemy(game, i, game->spawner, boss_hp(game), COMBAT_ENEMY_BOSS);
        game->boss_spawned = true;
#ifdef COMBAT_OFFLINE
        game->boss_spawn_tick = game->run_ticks;
#endif
#ifdef COMBAT_OFFLINE
        spawn_cursed_bosses(game);
#endif
        return true;
    }
    return false;
}

bool combat_can_exit(const Combat *game)
{
    bool open = game->portal_open;
#ifdef COMBAT_OFFLINE
    open |= game->crypt.area == CRYPT_NORMAL || game->crypt.area == CRYPT_TIMED;
#endif
    return game->phase == COMBAT_PLAY && open && length_squared(subtract(game->spawner, game->player)) <= 25;
}

bool combat_exit(Combat *game)
{
    if (!combat_can_exit(game))
        return false;
#ifdef COMBAT_OFFLINE
    if (game->crypt.area == CRYPT_NORMAL || game->crypt.area == CRYPT_TIMED) {
        enter_crypt(game, game->crypt.area == CRYPT_NORMAL ? CRYPT_OUTDOOR : CRYPT_BOSS_ROOM);
        return true;
    }
    if (game->final_boss || game->crypt.area == CRYPT_BOSS_ROOM) {
        game->phase = COMBAT_EXITED;
        return true;
    }
    enter_next_stage(game);
    game->quest_events |= QUEST_EVENT_STAGE_ENTERED;
    return true;
#endif
    game->phase = COMBAT_EXITED;
    return true;
}

bool combat_choose(Combat *game, unsigned choice)
{
#ifdef COMBAT_OFFLINE
    if (game->phase == COMBAT_SHRINE && choice < game->offer_count) {
        shrines_choose(game, choice);
        refresh_stats(game);
        game->phase = COMBAT_PLAY;
        return true;
    }
#endif
    if (game->phase != COMBAT_UPGRADE || choice >= game->offer_count)
        return false;
    upgrades_apply(&game->upgrades, &game->offers[choice]);
#ifdef COMBAT_OFFLINE
    if (game->offers[choice].id == UPGRADE_TOME_CHAOS)
        shrines_chaos(game, game->offers[choice].rarity);
#endif
    finish_level_up(game);
    return true;
}

#ifdef COMBAT_HARNESS
void combat_harness_kill_enemy(Combat *game, unsigned slot)
{
    if (slot < COMBAT_CAPACITY && game->enemies[slot].hp)
        combat_hit_enemy(game, slot, UINT32_MAX);
}

#ifdef COMBAT_FOREST_RUN
// Whether the map lets something stand at a spot.
static bool spot_allowed(const Combat *game, CombatVec position)
{
#ifdef COMBAT_OFFLINE
    if (game->desert_active)
        return desert_inside(&game->desert, position.x, position.z);
#endif
    if (!forest_can_move(&game->forest, position.x, position.z, position.x, position.z))
        return false;
#ifdef COMBAT_OFFLINE
    if (game->crypt.area != CRYPT_OUTDOOR && forest_surface(&game->forest, position.x, position.z) > 0)
        return false;
#endif
    return true;
}
#endif

bool combat_harness_teleport(Combat *game, CombatVec position)
{
#ifdef COMBAT_FOREST_RUN
    if (!game->forest_active || !spot_allowed(game, position))
        return false;
    game->player = position;
#ifdef COMBAT_OFFLINE
    land_on_surface(game);
    if (game->desert_active)
        return true;
#endif
    update_routes(game);
    return true;
#else
    (void)game;
    (void)position;
    return false;
#endif
}

#ifdef COMBAT_OFFLINE
const char *combat_harness_kind_id(CombatEnemyKind kind)
{
    return ENEMY_BASE[kind].id;
}

HarnessEnemy combat_harness_enemy(const Combat *game, unsigned slot)
{
    const CombatEnemyKind kind = game->enemies[slot].kind;
    const EncounterStats *stats = encounter_stats(game, slot);
    if (!stats && kind == COMBAT_ENEMY_BOSS)
        stats = early_forest_boss(game);
    return (HarnessEnemy){stats ? stats->id : ENEMY_BASE[kind].id, contact_damage(game, slot),
        enemy_step(game, slot) * COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT};
}

int combat_harness_spawn_enemy(Combat *game, CombatEnemyKind kind, CombatVec position)
{
    if (!spot_allowed(game, position))
        return -1;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (game->enemies[i].hp)
            continue;
        set_run_enemy(game, i, position, ENEMY_BASE[kind].hp, kind);
        return (int)i;
    }
    return -1;
}

void combat_harness_gain_xp(Combat *game, int amount)
{
    combat_gain_xp(game, amount);
    open_menu_if_due(game);
}

void combat_harness_close_offers(Combat *game)
{
    if (game->phase == COMBAT_UPGRADE)
        finish_level_up(game);
    else if (game->phase == COMBAT_CHEST)
        combat_leave_item(game);
    else if (game->phase == COMBAT_SHRINE)
        game->phase = COMBAT_PLAY;
}

HarnessHit combat_harness_damage(Combat *game, unsigned amount, bool nonlethal, unsigned *lost)
{
    *lost = 0;
    if (game->harness.invulnerable)
        return HARNESS_HIT_INVULNERABLE;
    if (game->hit_cooldown > HIT_WINDOW_OPEN_TICKS)
        return HARNESS_HIT_COOLDOWN;
    const unsigned most = game->health - nonlethal;
    *lost = amount < most ? amount : most;
    if (!*lost)
        return HARNESS_HIT_FLOOR;
    land_damage(game, *lost, false);
    return HARNESS_HIT_LANDED;
}
#endif
#endif
