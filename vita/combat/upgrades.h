#ifndef UPGRADES_H
#define UPGRADES_H

#include <stdbool.h>
#include <stdint.h>

#include "character.h"

typedef enum {
    STAT_MAX_HEALTH = 0, STAT_HEALTH_REGEN = 1, STAT_SHIELD = 2, STAT_THORNS = 3, STAT_ARMOR = 4, STAT_EVASION = 5, STAT_SIZE = 9,
    STAT_DURATION = 10, STAT_PROJECTILE_SPEED = 11, STAT_DAMAGE = 12, STAT_ATTACK_SPEED = 15, STAT_PROJECTILES = 16, STAT_LIFESTEAL = 17,
    STAT_CRIT_CHANCE = 18, STAT_CRIT_DAMAGE = 19, STAT_KNOCKBACK = 24, STAT_MOVE_SPEED = 25, STAT_JUMP_HEIGHT = 26, STAT_PICKUP_RANGE = 29,
    STAT_LUCK = 30, STAT_GOLD = 31, STAT_XP = 32, STAT_CHEST_PRICE = 34, STAT_PROJECTILE_BOUNCES = 45, STAT_EXTRA_JUMPS = 46, STAT_SILVER = 49, STAT_COUNT = 50
} UpgradeStat;
typedef enum { MODIFY_ADDITION, MODIFY_MULTIPLICATION, MODIFY_FLAT } UpgradeModify;
typedef enum { RARITY_NEW, RARITY_COMMON, RARITY_UNCOMMON, RARITY_RARE, RARITY_EPIC, RARITY_LEGENDARY,
    RARITY_COUNT } UpgradeRarity;
typedef struct { UpgradeStat stat; UpgradeModify type; float value; } UpgradeModifier;

typedef enum {
    UPGRADE_WIRELESS_DAGGER, UPGRADE_TOME_AGILITY, UPGRADE_TOME_COOLDOWN, UPGRADE_TOME_DAMAGE,
    UPGRADE_TOME_EVASION, UPGRADE_TOME_GOLDEN, UPGRADE_TOME_HEALTH, UPGRADE_TOME_KNOCKBACK,
    UPGRADE_TOME_PRECISION, UPGRADE_TOME_PROJECTILE_SPEED, UPGRADE_TOME_REGEN, UPGRADE_TOME_SHIELD,
    UPGRADE_TOME_SILVER, UPGRADE_TOME_SIZE,
#ifdef COMBAT_OFFLINE
    UPGRADE_SWORD, UPGRADE_FIRESTAFF, UPGRADE_REVOLVER, UPGRADE_AXE, UPGRADE_BONE, UPGRADE_BOW, UPGRADE_SHOTGUN,
    UPGRADE_TOME_XP, UPGRADE_TOME_ARMOR, UPGRADE_TOME_ATTRACTION, UPGRADE_TOME_BLOOD, UPGRADE_TOME_CHAOS,
    UPGRADE_TOME_DURATION, UPGRADE_TOME_LUCK, UPGRADE_TOME_QUANTITY, UPGRADE_TOME_THORNS,
#endif
    UPGRADE_COUNT
} UpgradeId;

enum { UPGRADE_OFFERS = 3, UPGRADE_WEAPON_MODIFIERS = 4, UPGRADE_WEAPON_MAX_LEVEL = 40,
       UPGRADE_TOME_MAX_LEVEL = 99 };
// InventoryUtility: two weapon slots, raised by the shop's Weapons upgrade to at most four.
enum { UPGRADE_WEAPON_BASE_SLOTS = 2, UPGRADE_WEAPON_SLOTS = 4 };
// The shop's Tomes upgrade raises the tome slots the same way.
enum { UPGRADE_TOME_BASE_SLOTS = 2, UPGRADE_TOME_SLOTS = 4 };

typedef struct {
    UpgradeId id;
    UpgradeRarity rarity;
    UpgradeModifier modifiers[UPGRADE_WEAPON_MODIFIERS];
    unsigned modifier_count;
} UpgradeOffer;

typedef struct {
    unsigned level[UPGRADE_COUNT];
    float tome_total[UPGRADE_COUNT];
    float weapon_flat[WEAPON_COUNT][STAT_COUNT], weapon_addition[WEAPON_COUNT][STAT_COUNT];
    unsigned weapon_slots, tome_slots;
#ifdef COMBAT_OFFLINE
    // PlayerXp.level, which starts at 0 and drives the character passive.
    unsigned pc_level;
    // What the held items add, rebuilt by loot_apply.
    float item_flat[STAT_COUNT], item_addition[STAT_COUNT];
    // A multiplication of 1 plus this.
    float item_multiplier[STAT_COUNT];
    // What the charge shrine rewards add.
    float shrine_flat[STAT_COUNT], shrine_addition[STAT_COUNT];
    // Balance trades: each doubling is one, each halving minus one.
    int shrine_doublings[STAT_COUNT];
    // Bit per UpgradeId that an offer may not introduce.
    uint32_t locked;
    // What the shop's Silver upgrade adds to the silver rate.
    float silver_addition;
#endif
} UpgradeState;

typedef struct { uint32_t state; } UpgradeRng;

#ifdef COMBAT_OFFLINE
// UpgradeState.locked holds a bit per upgrade.
_Static_assert(UPGRADE_COUNT <= 32, "widen the locked mask");
#endif
const char *upgrade_name(UpgradeId id);
// One Common level of a tome.
UpgradeModifier upgrades_tome_modifier(UpgradeId id);
bool upgrade_is_tome(UpgradeId id);
// The weapon an upgrade levels, or -1 for a tome.
int upgrade_weapon(UpgradeId id);
UpgradeId upgrade_for_weapon(WeaponKind kind);
void upgrades_init(UpgradeState *state);
float upgrades_rng_unit(UpgradeRng *rng);
unsigned upgrades_rng_below(UpgradeRng *rng, unsigned limit);
void upgrades_rarity_weights(float luck, float weights[RARITY_COUNT - 1]);
UpgradeRarity upgrades_pick_rarity(float luck, float roll);
float upgrades_scale(float value, UpgradeRarity rarity);
float upgrades_rarity_multiplier(UpgradeRarity rarity);
unsigned upgrades_roll(const UpgradeState *state, UpgradeRng *rng, float luck, UpgradeOffer offers[UPGRADE_OFFERS]);
#ifdef COMBAT_HARNESS
// Builds the offer an upgrade would get at a rarity, RARITY_NEW for the default; returns why the run cannot be offered it, or NULL.
const char *upgrades_make_offer(const UpgradeState *state, UpgradeRng *rng, UpgradeId id, UpgradeRarity rarity,
    UpgradeOffer *offer);
#endif
void upgrades_describe(const UpgradeOffer *offer, char *out, unsigned size);
#ifdef COMBAT_OFFLINE
void upgrades_describe_reward(const UpgradeModifier *reward, char *out, unsigned size);
#endif
void upgrades_apply(UpgradeState *state, const UpgradeOffer *offer);
float upgrades_stat(const UpgradeState *state, const CombatCharacter *character, UpgradeStat stat);
const char *upgrades_stat_label(UpgradeStat stat);
// The total before armor and evasion diminish.
float upgrades_stat_raw(const UpgradeState *state, const CombatCharacter *character, UpgradeStat stat);

#endif
