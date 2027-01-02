#ifndef COMBAT_H
#define COMBAT_H

#include <stdbool.h>
#include <stdint.h>

#include "character.h"
#include "upgrades.h"
#ifdef COMBAT_FOREST_RUN
#include "forest.h"
#endif
#ifdef COMBAT_OFFLINE
#include "desert.h"
#include "forest_progress.h"
#ifdef COMBAT_OFFLINE
#include "loot.h"
#endif
#endif

enum { COMBAT_BENCHMARK_MAX = 240 };
#ifdef COMBAT_PROFILE_STRESS
enum { COMBAT_CAPACITY = 1000 };
#else
enum { COMBAT_CAPACITY = COMBAT_BENCHMARK_MAX };
#endif
enum { COMBAT_HZ = 60, COMBAT_XP_PER_LEVEL = 4, COMBAT_ARENA = 40, COMBAT_BOSS_HP = 60, COMBAT_STAGE_TICKS = 600 * COMBAT_HZ,
       COMBAT_BOSS_GRACE_TICKS = 10 * COMBAT_HZ };
#ifdef COMBAT_OFFLINE
enum { COMBAT_COFFINS = 4, COMBAT_GRAVE_STEPS = 5 };
enum {
    QUEST_EVENT_STAGE_BOSS = 1, QUEST_EVENT_STAGE_ENTERED = 2, QUEST_EVENT_GRAVE_BOSS = 4, QUEST_EVENT_GHOST_BOSS = 8,
    QUEST_EVENT_BOSS_KILLED = 16, QUEST_EVENT_MINIBOSS_KILLED = 32, QUEST_EVENT_TIMER = 64,
    QUEST_EVENT_SHRINE_CHARGED = 128, QUEST_EVENT_BUILD = 256, QUEST_EVENT_POT_BROKEN = 512,
    QUEST_EVENT_LUCK_PICKUP = 1024,
};
// What the run adds to the saved stat counters at the next save point.
typedef enum {
    RUN_STAT_KILLS, RUN_STAT_SKELETON_KILLS, RUN_STAT_GOBLIN_KILLS, RUN_STAT_SIR_OOFIE_KILLS, RUN_STAT_CL4NK_KILLS,
    RUN_STAT_FINAL_BOSS_KILLS, RUN_STAT_STANDING_STILL_KILLS, RUN_STAT_SCORPION_MINIBOSS_KILLS, RUN_STAT_CRITS,
    RUN_STAT_LIFESTEAL_HEALING, RUN_STAT_ICE_CUBE_FREEZES, RUN_STAT_MOLDY_CHEESE_PROCS,
    RUN_STAT_KNIGHT_ARMOR_BLOCKED, RUN_STAT_CHESTS_BOUGHT, RUN_STAT_MAGNET_SHRINES, RUN_STAT_DEATHS,
    RUN_STAT_PROJECTILES, RUN_STAT_SWORD_KILLS, RUN_STAT_FIRE_KILLS, RUN_STAT_POISON_KILLS,
    RUN_STAT_COUNT,
} RunStat;
#define COMBAT_PC_UNITS_PER_WORLD_UNIT 2.9f
#endif

typedef enum { DAMAGE_OTHER, DAMAGE_WEAPON, DAMAGE_POISON } DamageSource;
typedef struct { float x, z; } CombatVec;
typedef struct {
    CombatVec move, aim;
#ifdef COMBAT_OFFLINE
    bool jump;
#endif
} CombatInput;
#ifdef COMBAT_FOREST_RUN
enum { COMBAT_SHOT_CAPACITY = 128 };
typedef struct {
    CombatVec position, direction;
    float speed;
    WeaponKind weapon;
    // A homing shot's enemy; a straight shot keeps the one it last struck.
    unsigned target, target_id, bounces_left, ticks_left;
#ifdef COMBAT_OFFLINE
    // An axe's launch point and ticks flown, an arrow's lost speed per tick and the enemies it has pierced.
    CombatVec origin;
    unsigned age;
    float reduction;
    uint32_t struck[(COMBAT_CAPACITY + 31) / 32];
#endif
} CombatShot;
// One weapon's attack clock; fired counts the shots of the current volley.
typedef struct {
    WeaponKind kind;
    unsigned cooldown, pending, wait, interval, fired;
    // The direction a volley of arrows shares; zero drops the volley.
    CombatVec aim;
} CombatWeaponSlot;
#ifdef COMBAT_OFFLINE
enum { COMBAT_CONE_SPHERES = 6 };
// The spheres of the last shotgun blast, for drawing.
typedef struct { CombatVec center[COMBAT_CONE_SPHERES]; float radius[COMBAT_CONE_SPHERES]; unsigned count, ticks; } CombatCone;
#endif
#endif
typedef enum { COMBAT_ENEMY_NORMAL, COMBAT_ENEMY_BOSS, COMBAT_ENEMY_GHOST, COMBAT_ENEMY_GREATER_GHOST,
    COMBAT_ENEMY_GHOST_PURPLE, COMBAT_ENEMY_GHOST_RED, COMBAT_ENEMY_MUMMY, COMBAT_ENEMY_SCORPION,
    COMBAT_ENEMY_SKELETON_KING, COMBAT_ENEMY_GHOSTHAM, COMBAT_ENEMY_ZOMBIE, COMBAT_ENEMY_HEAD,
    COMBAT_ENEMY_SKELETON, COMBAT_ENEMY_GHOUL, COMBAT_ENEMY_SKELETON_ARMORED,
    COMBAT_ENEMY_OVERTIME_GHOST, COMBAT_ENEMY_MINIBOSS_GOLEM_SAND, COMBAT_ENEMY_MINIBOSS_SCORPION,
    COMBAT_ENEMY_GOBLIN_STRONG, COMBAT_ENEMY_SLIME, COMBAT_ENEMY_BEE, COMBAT_ENEMY_BOOMER_SPIDER,
    COMBAT_ENEMY_GOLEM, COMBAT_ENEMY_GOBLIN_TANK, COMBAT_ENEMY_MINIBOSS_GOLEM, COMBAT_ENEMY_MINIBOSS_PIG,
    COMBAT_ENEMY_KIND_COUNT } CombatEnemyKind;
typedef struct { CombatVec position; unsigned hp; CombatEnemyKind kind; } CombatEnemy;
// extra is the XP beyond the one point a kill drop carries; a flying drop is a pot's orb, closing at speed.
typedef struct { CombatVec position; bool active, flying; uint16_t extra; float speed; } CombatDrop;
#ifdef COMBAT_OFFLINE
// What a slot's enemy came from, and whether it is an elite.
enum { SPAWN_ORDINARY = 1, SPAWN_ELITE = 2, SPAWN_SWARM = 4, SPAWN_MINIBOSS = 8, SPAWN_BOSS = 16 };
// One summoner's credits, the ticks toward its next income and purchase, and the enemies it bought this second.
typedef struct { float credits, give, spend; unsigned spawned; } CreditSummoner;
// A stage's ordinary spawning. Kinds are bits; the until fields are stage ticks.
typedef struct {
    CreditSummoner ordinary, swarm;
    unsigned active, pool, wave, wave_until, last_draw, pace_until, swarm_until;
    float pace;
    CombatEnemyKind swarm_kind;
} SpawnEconomy;
enum { CRYPT_ROOMS = 3, CRYPT_LAMPS = 4, CRYPT_LAMP_CHARGE_TICKS = 3 * COMBAT_HZ };
typedef enum { CRYPT_OUTDOOR, CRYPT_NORMAL, CRYPT_TIMED, CRYPT_BOSS_ROOM } CryptArea;
typedef enum { CRYPT_RISING_OBJECTS, CRYPT_LAVA, CRYPT_PILLARS } CryptHazard;
typedef struct { unsigned charge, remaining; } CryptLamp;
typedef struct {
    CryptArea area;
    CombatVec trigger;
    unsigned room_seconds[CRYPT_ROOMS], limit_ticks, started_at, activated_at, defeated_at;
    bool timer_started, overtime_spawned;
    UpgradeRng rng;
    CryptLamp lamps[CRYPT_LAMPS];
    unsigned boss_damage_remainder, next_lava_hit;
    float lava_damage;
} GraveyardCrypt;
#endif
typedef enum { COMBAT_PLAY, COMBAT_UPGRADE, COMBAT_DEFEAT, COMBAT_EXITED,
#ifdef COMBAT_OFFLINE
    COMBAT_CHEST, COMBAT_SHRINE,
#endif
} CombatPhase;
#ifdef COMBAT_OFFLINE
// Graveyard's 1.5 map multiplier gives the most chests.
enum { CHEST_CAPACITY = 69 };
typedef struct { CombatVec position; bool free, opened; } CombatChest;
// Graveyard's 1.5 multiplier leaves room for 13 Beacons.
enum { SHRINE_CAPACITY = 64, SHRINE_OFFERS = 3, ALTAR_CAPACITY = 32 };
typedef struct {
    CombatVec position;
    float progress;
    bool golden, charging, completed, rewarded, heals;
    // The player has left the zone, so the charge is not a perfect one.
    bool interrupted;
    unsigned charge_ticks, reward_wait, heal_wait;
} CombatShrine;
// RandomObjectSpawner's 55 pots a stage.
enum { POT_CAPACITY = 55 };
// health_at is the tick from which a broken pot's health pickup can be taken, or 0.
typedef struct { CombatVec position; bool big, broken; uint32_t health_at; } CombatPot;
// A Balance trade doubles stat and halves lowered; a Moai offers item.
typedef struct { UpgradeStat stat; UpgradeModify type; UpgradeRarity rarity; float value; UpgradeStat lowered; unsigned item; } CombatShrineOffer;
// The shrines paid by a press.
typedef enum { ALTAR_MAGNET, ALTAR_MOAI, ALTAR_BALANCE, ALTAR_CURSED, ALTAR_KINDS } AltarKind;
typedef struct { CombatVec position; AltarKind kind; bool used; } CombatAltar;
typedef enum { REWARD_CHARGE, REWARD_MOAI, REWARD_BALANCE } ShrineReward;
// What a level-up menu allows besides taking an offer.
typedef enum { ACTION_REROLL, ACTION_SKIP, ACTION_BANISH, LEVELUP_ACTIONS } LevelupAction;
// A Borgar on the ground until that run tick; 0 is an empty slot.
enum { BURGER_CAPACITY = 64 };
typedef struct { CombatVec position; unsigned until; } CombatBurger;
// An enemy's debuffs: half-second ticks left, stacks, and how often it has been stunned or frozen.
typedef struct {
    unsigned poison_ticks, poison_stacks, mark_ticks, mark_stacks, stun_ticks, freeze_ticks, stuns, freezes;
    float mark_damage;
} CombatStatus;
#endif
#ifdef COMBAT_HARNESS
// timescale multiplies the frame time; 0 means 1.
typedef struct { bool invulnerable, spawns_off, frozen, assisted; unsigned timescale; } CombatHarness;
#endif

typedef struct {
    const CombatCharacter *character;
    CombatEnemy enemies[COMBAT_CAPACITY];
    CombatDrop drops[COMBAT_CAPACITY];
    UpgradeState upgrades;
    UpgradeOffer offers[UPGRADE_OFFERS];
    UpgradeRng rng;
    CombatVec player, aim, shot_end, spawner;
    float pickup_radius_squared;
    unsigned offer_count;
    CombatPhase phase;
    unsigned swarm_ticks, ticks, live, damage, interval, cooldown, shot_ticks, hit_cooldown, health;
    int xp;
    unsigned level, kills, spawn_index;
    bool benchmark, scattered, boss_spawned, boss_defeated, portal_open, final_swarm, final_boss;
#ifdef COMBAT_OFFLINE
    bool grave_boss_defeated, fight_active;
    // QUEST_EVENT bits raised since quests_apply last ran.
    unsigned quest_events;
    // What the run's quest conditions need; times are run ticks, and a zero miniboss time is no miniboss.
    bool hurt;
    unsigned hurt_tick, boss_spawn_tick, miniboss_kill_age;
    unsigned miniboss_spawn_tick[COMBAT_CAPACITY];
    unsigned shrines_spawned, shrines_charged, shrines_perfect;
    bool moving;
    unsigned run_stats[RUN_STAT_COUNT];
    // What deals the next hit, read and cleared by combat_hit_enemy.
    DamageSource hit_source;
    WeaponKind hit_weapon;
    unsigned keys, grave_step, coffins_done, fight_slot, fight_index;
    float sword_radius, player_height, player_velocity;
    // Where the player last moved, and the last shotgun blast.
    CombatVec facing;
    CombatCone cone;
    ProgressMap map;
    GraveyardCrypt crypt;
    UpgradeRng spawn_rng, miniboss_rng;
    unsigned miniboss_events, miniboss_pool;
    SpawnEconomy spawning;
    unsigned char spawn_flags[COMBAT_CAPACITY];
    unsigned tier, stage, silver, run_ticks, next_silver_tick;
    // PlayerHealth: health and damage are PC units.
    unsigned max_health, max_shield, shield_ready_tick;
    float shield, health_regen, regen_ticks, regen_value, heal_leftover, lifesteal_pending;
    UpgradeRng defense_rng, offense_rng, loot_rng, proc_rng, shrine_rng;
    // The run tick from which each slot's enemy may attack again, and the ticks contact stays blocked.
    unsigned contact_ready[COMBAT_CAPACITY], contact_block;
    CombatShrine shrines[SHRINE_CAPACITY];
    CombatShrineOffer shrine_offers[SHRINE_OFFERS];
    unsigned shrine_count;
    bool shrines_placed;
    ShrineReward reward;
    CombatAltar altars[ALTAR_CAPACITY];
    // Runs finished before this one, which unlock the Cursed shrine.
    unsigned altar_count, boss_curses, past_runs;
    // The level-up charges the shop grants for this run.
    unsigned refreshes, skips, banishes, actions_used[LEVELUP_ACTIONS];
    bool altars_placed;
    CombatBurger burgers[BURGER_CAPACITY];
    CombatStatus statuses[COMBAT_CAPACITY];
    // PlayerInventory keeps gold and the XP gain remainder as floats.
    float gold, xp_fraction;
    CombatChest chests[CHEST_CAPACITY];
    unsigned chest_count, chests_bought, offered_item, items[ITEM_COUNT], air_jumps;
    LootState loot;
    bool chests_placed;
    CombatPot pots[POT_CAPACITY];
    unsigned pot_count, pots_broken;
    bool pots_placed;
    UpgradeRng pot_rng;
    // The Luck Tome's quest drop, at most one a run and none once its quest is done.
    CombatVec luck_drop;
    bool luck_tome_done, luck_drop_spawned, luck_drop_active;
    // XP from kills while every drop slot was taken, paid with the next pickup.
    int xp_banked;
    // PC units a second.
    CombatVec knockback[COMBAT_CAPACITY];
    // Desert runs stand on the heightfield instead of the forest tiles.
    DesertMap desert;
    bool desert_active;
    CombatVec last_ground;
    unsigned air_ticks;
#endif
#ifdef COMBAT_FOREST_RUN
    ForestMap forest;
    CombatShot shots[COMBAT_SHOT_CAPACITY];
    CombatWeaponSlot weapons[UPGRADE_WEAPON_SLOTS];
    unsigned weapon_count;
    // The last explosion, for drawing.
    CombatVec blast;
    float blast_radius;
    unsigned blast_ticks;
    unsigned forest_enemy_id[COMBAT_CAPACITY], forest_enemy_serial;
    int16_t routes[FOREST_CELLS];
    int route_target;
    uint32_t forest_seed;
    bool forest_active;
#endif
#ifdef COMBAT_HARNESS
    CombatHarness harness;
#endif
} Combat;

float combat_axis(uint8_t raw);
void combat_start(Combat *game);
#ifdef COMBAT_FOREST_RUN
void combat_start_forest(Combat *game, uint32_t seed);
#ifdef COMBAT_OFFLINE
void combat_start_forest_as(Combat *game, uint32_t seed, const CombatCharacter *character);
void combat_start_forest_tier(Combat *game, uint32_t seed, const CombatCharacter *character, unsigned tier);
void combat_start_slice(Combat *game, uint32_t seed, const CombatCharacter *character, ProgressMap map, unsigned tier);
// Credits a second the ordinary summoner earns now, and the live count from which that drops to a quarter.
float combat_credit_rate(const Combat *game);
unsigned combat_target_enemies(const Combat *game);
// Where encounter i stands: a Graveyard coffin (0-3) or a Desert Tier 2 grave-chain step (0-4).
CombatVec combat_encounter_position(const Combat *game, unsigned index);
// The unused pressed shrine in reach, or -1.
int combat_nearby_altar(const Combat *game);
// What a shrine offer gives, as the reward screen and the harness name it.
void shrines_describe(const Combat *game, unsigned choice, char *out, unsigned size);
// The encounter interact would start next (the first unfinished coffin or the chain's next step); false when there is none.
bool combat_next_encounter(const Combat *game, CombatVec *at);
bool combat_has_final_portal(const Combat *game);
CombatVec combat_crypt_lamp_position(unsigned lamp);
unsigned combat_crypt_shields(const Combat *game);
unsigned combat_crypt_armor(const Combat *game);
bool combat_crypt_gate_open(const Combat *game);
float combat_crypt_hazard_height(const Combat *game, CryptHazard hazard);
bool combat_near_coffin(const Combat *game);
// PC damage points for a landing at the given PC speed (units per second), before the shield and the hit-count scale.
unsigned combat_fall_damage_points(float speed, const CombatCharacter *character);
// Launch speed of a jump in world units per tick.
float combat_jump_speed(const CombatCharacter *character);
#endif
#endif
bool combat_benchmark(Combat *game, unsigned count, bool scattered);
void combat_tick(Combat *game, CombatInput input);
unsigned combat_timer_ticks(const Combat *game);
unsigned combat_stage_ticks(const Combat *game);
#ifdef COMBAT_OFFLINE
// Silver drops per minute, as the pinned build times them.
float combat_silver_rate(const Combat *game);
#endif
bool combat_can_interact(const Combat *game);
bool combat_interact(Combat *game);
#ifdef COMBAT_OFFLINE
// The unbroken pot in reach, or -1, and whether the Luck Tome's drop is.
int combat_nearby_pot(const Combat *game);
bool combat_near_luck_drop(const Combat *game);
// The closed chest in reach, or -1.
int combat_nearby_chest(const Combat *game);
int combat_chest_price(const Combat *game, unsigned chest);
void combat_grant_item(Combat *game, unsigned item);
bool combat_take_item(Combat *game);
bool combat_leave_item(Combat *game);
#endif
bool combat_can_exit(const Combat *game);
bool combat_exit(Combat *game);
void combat_format_clock(unsigned ticks, char *out, unsigned size);
bool combat_choose(Combat *game, unsigned choice);
unsigned combat_xp_to_next(const Combat *game);
#ifdef COMBAT_OFFLINE
// Total XP that completes a PC level.
unsigned combat_xp_table(unsigned level);
unsigned combat_action_charges(const Combat *game, LevelupAction action);
// The gold the run's next use of an action costs.
int combat_action_price(const Combat *game, LevelupAction action);
// Whether the run has held a charge, which keeps the button on the menu at zero.
bool combat_action_shown(const Combat *game, LevelupAction action);
// On a level-up menu with a charge left and gold for the price.
bool combat_action_ready(const Combat *game, LevelupAction action);
bool combat_reroll(Combat *game);
bool combat_skip(Combat *game);
// Takes an unowned offer out of the run and passes the level-up.
bool combat_banish(Combat *game, unsigned choice);
float combat_crit_chance(const Combat *game);
float combat_crit_multiplier(float chance, float roll);
#endif
void combat_seed(Combat *game, uint32_t seed);
#ifdef COMBAT_HARNESS
// Kills one enemy through the normal defeat rules (drops, kills, boss portal).
void combat_harness_kill_enemy(Combat *game, unsigned slot);
// Moves the player to a spot the forest allows; returns false when the map refuses it.
bool combat_harness_teleport(Combat *game, CombatVec position);
#ifdef COMBAT_OFFLINE
typedef enum { HARNESS_HIT_LANDED, HARNESS_HIT_INVULNERABLE, HARNESS_HIT_COOLDOWN, HARNESS_HIT_FLOOR } HarnessHit;
// What the tick uses for one enemy: its content id, contact damage and speed in PC units a second.
typedef struct { const char *id; float damage, speed; } HarnessEnemy;
// The content id of a kind, or NULL for the stage boss, whose id depends on the stage.
const char *combat_harness_kind_id(CombatEnemyKind kind);
HarnessEnemy combat_harness_enemy(const Combat *game, unsigned slot);
// Places an enemy at its normal HP; returns its slot, or -1 when the map refuses the spot or every slot is taken.
int combat_harness_spawn_enemy(Combat *game, CombatEnemyKind kind, CombatVec position);
// Adds XP through the normal gain and opens the level-up menu when it is due.
void combat_harness_gain_xp(Combat *game, int amount);
// Closes the open reward window without its reward; a level-up still gains the level.
void combat_harness_close_offers(Combat *game);
// Takes health past the shield and sets lost to what it took; nonlethal keeps one point.
HarnessHit combat_harness_damage(Combat *game, unsigned amount, bool nonlethal, unsigned *lost);
#endif
#endif

#endif
