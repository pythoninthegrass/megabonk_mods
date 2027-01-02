#include "upgrades.h"

#include <math.h>
#include <stdio.h>

#ifdef COMBAT_OFFLINE
#include "content_tables.h"
#endif

typedef struct { const char *name; UpgradeModifier tome; } TomeEntry;

static const float BASE_STATS[] = {
    100, 10, 0, 0, 0, 0.01f, 0, 0, 1, 1, 1, 1, 1, 0, 0,
    1, 0, 0, 0.01f, 1, 1, 1, 1, 1, 1, 1, 7, 0, 0, 5,
    0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0,
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};

static const TomeEntry TOMES[UPGRADE_COUNT] = {
    [UPGRADE_TOME_AGILITY] = {"Agility Tome",
        CATALOG_OR(CONTENT_TOME_Agility_MODIFIER, {STAT_MOVE_SPEED, MODIFY_ADDITION, 0.15f})},
    [UPGRADE_TOME_COOLDOWN] = {"Cooldown Tome",
        CATALOG_OR(CONTENT_TOME_Cooldown_MODIFIER, {STAT_ATTACK_SPEED, MODIFY_ADDITION, 0.075f})},
    [UPGRADE_TOME_DAMAGE] = {"Damage Tome",
        CATALOG_OR(CONTENT_TOME_Damage_MODIFIER, {STAT_DAMAGE, MODIFY_MULTIPLICATION, 0.08f})},
    [UPGRADE_TOME_EVASION] = {"Evasion Tome",
        CATALOG_OR(CONTENT_TOME_Evasion_MODIFIER, {STAT_EVASION, MODIFY_FLAT, 0.1f})},
    [UPGRADE_TOME_GOLDEN] = {"Golden Tome",
        CATALOG_OR(CONTENT_TOME_Golden_MODIFIER, {STAT_GOLD, MODIFY_ADDITION, 0.12f})},
    [UPGRADE_TOME_HEALTH] = {"Health Tome",
        CATALOG_OR(CONTENT_TOME_Health_MODIFIER, {STAT_MAX_HEALTH, MODIFY_FLAT, 25})},
    [UPGRADE_TOME_KNOCKBACK] = {"Knockback Tome",
        CATALOG_OR(CONTENT_TOME_Knockback_MODIFIER, {STAT_KNOCKBACK, MODIFY_ADDITION, 0.2f})},
    [UPGRADE_TOME_PRECISION] = {"Precision Tome",
        CATALOG_OR(CONTENT_TOME_Precision_MODIFIER, {STAT_CRIT_CHANCE, MODIFY_FLAT, 0.07f})},
    [UPGRADE_TOME_PROJECTILE_SPEED] = {"Projectile Speed Tome",
        CATALOG_OR(CONTENT_TOME_ProjectileSpeed_MODIFIER, {STAT_PROJECTILE_SPEED, MODIFY_ADDITION, 0.15f})},
    [UPGRADE_TOME_REGEN] = {"Regen Tome",
        CATALOG_OR(CONTENT_TOME_Regeneration_MODIFIER, {STAT_HEALTH_REGEN, MODIFY_FLAT, 40})},
    [UPGRADE_TOME_SHIELD] = {"Shield Tome",
        CATALOG_OR(CONTENT_TOME_Shield_MODIFIER, {STAT_SHIELD, MODIFY_FLAT, 25})},
    [UPGRADE_TOME_SILVER] = {"Silver Tome",
        CATALOG_OR(CONTENT_TOME_Silver_MODIFIER, {STAT_SILVER, MODIFY_ADDITION, 0.12f})},
    [UPGRADE_TOME_SIZE] = {"Size Tome",
        CATALOG_OR(CONTENT_TOME_Size_MODIFIER, {STAT_SIZE, MODIFY_ADDITION, 0.1f})},
#ifdef COMBAT_OFFLINE
    [UPGRADE_TOME_XP] = {"XP Tome", CONTENT_TOME_Xp_MODIFIER},
    [UPGRADE_TOME_ARMOR] = {"Armor Tome", CONTENT_TOME_Armor_MODIFIER},
    [UPGRADE_TOME_ATTRACTION] = {"Attraction Tome", CONTENT_TOME_Attraction_MODIFIER},
    [UPGRADE_TOME_BLOOD] = {"Blood Tome", CONTENT_TOME_Blood_MODIFIER},
    // Its catalog modifier adds nothing; shrines_chaos rolls the stat.
    [UPGRADE_TOME_CHAOS] = {"Chaos Tome", CONTENT_TOME_Chaos_MODIFIER},
    [UPGRADE_TOME_DURATION] = {"Duration Tome", CONTENT_TOME_Duration_MODIFIER},
    [UPGRADE_TOME_LUCK] = {"Luck Tome", CONTENT_TOME_Luck_MODIFIER},
    [UPGRADE_TOME_QUANTITY] = {"Quantity Tome", CONTENT_TOME_Quantity_MODIFIER},
    [UPGRADE_TOME_THORNS] = {"Thorns Tome", CONTENT_TOME_Thorns_MODIFIER},
#endif
};

static const UpgradeModifier DAGGER_UPGRADES[] = {CATALOG_OR(CONTENT_WEAPON_BluetoothDagger_UPGRADES,
    {STAT_DAMAGE, MODIFY_FLAT, 2},
    {STAT_PROJECTILES, MODIFY_FLAT, 1},
    {STAT_PROJECTILE_BOUNCES, MODIFY_FLAT, 1},
    {STAT_PROJECTILE_SPEED, MODIFY_ADDITION, 0.15f})};

#ifdef COMBAT_OFFLINE
static const UpgradeModifier SWORD_UPGRADES[] = {CONTENT_WEAPON_Sword_UPGRADES};
static const UpgradeModifier FIRESTAFF_UPGRADES[] = {CONTENT_WEAPON_FireStaff_UPGRADES};
static const UpgradeModifier REVOLVER_UPGRADES[] = {CONTENT_WEAPON_Revolver_UPGRADES};
static const UpgradeModifier AXE_UPGRADES[] = {CONTENT_WEAPON_Axe_UPGRADES};
static const UpgradeModifier BONE_UPGRADES[] = {CONTENT_WEAPON_Bone_UPGRADES};
static const UpgradeModifier BOW_UPGRADES[] = {CONTENT_WEAPON_Bow_UPGRADES};
static const UpgradeModifier SHOTGUN_UPGRADES[] = {CONTENT_WEAPON_Shotgun_UPGRADES};
#endif

enum { OFFERABLE_CAPACITY = 8 };
#define ROWS(table) (sizeof(table) / sizeof *(table))
#define WEAPON_ENTRY(id, kind, table) [id] = {kind, table, ROWS(table)}
#define FITS(table) _Static_assert(ROWS(table) <= OFFERABLE_CAPACITY, "raise OFFERABLE_CAPACITY")
FITS(DAGGER_UPGRADES);
#ifdef COMBAT_OFFLINE
FITS(SWORD_UPGRADES); FITS(FIRESTAFF_UPGRADES); FITS(REVOLVER_UPGRADES); FITS(AXE_UPGRADES);
FITS(BONE_UPGRADES); FITS(BOW_UPGRADES); FITS(SHOTGUN_UPGRADES);
#endif

typedef struct { WeaponKind kind; const UpgradeModifier *upgrades; unsigned count; } WeaponEntry;

// Indexed by UpgradeId, with tomes left empty: every stat read asks which upgrades are weapons.
static const WeaponEntry WEAPONS[UPGRADE_COUNT] = {
    WEAPON_ENTRY(UPGRADE_WIRELESS_DAGGER, WEAPON_DAGGER, DAGGER_UPGRADES),
#ifdef COMBAT_OFFLINE
    WEAPON_ENTRY(UPGRADE_SWORD, WEAPON_SWORD, SWORD_UPGRADES),
    WEAPON_ENTRY(UPGRADE_FIRESTAFF, WEAPON_FIRESTAFF, FIRESTAFF_UPGRADES),
    WEAPON_ENTRY(UPGRADE_REVOLVER, WEAPON_REVOLVER, REVOLVER_UPGRADES),
    WEAPON_ENTRY(UPGRADE_AXE, WEAPON_AXE, AXE_UPGRADES),
    WEAPON_ENTRY(UPGRADE_BONE, WEAPON_BONE, BONE_UPGRADES),
    WEAPON_ENTRY(UPGRADE_BOW, WEAPON_BOW, BOW_UPGRADES),
    WEAPON_ENTRY(UPGRADE_SHOTGUN, WEAPON_SHOTGUN, SHOTGUN_UPGRADES),
#endif
};

static const WeaponEntry *weapon_entry(UpgradeId id)
{
    return WEAPONS[id].upgrades ? &WEAPONS[id] : NULL;
}

// Only the offline preview applies crit, so the other builds do not offer it.
static bool offered(UpgradeStat stat)
{
#ifdef COMBAT_OFFLINE
    (void)stat;
    return true;
#else
    return stat != STAT_CRIT_CHANCE && stat != STAT_CRIT_DAMAGE;
#endif
}

UpgradeModifier upgrades_tome_modifier(UpgradeId id)
{
    return TOMES[id].tome;
}

// Chaos has no fixed stat to show.
static bool random_tome(UpgradeId id)
{
#ifdef COMBAT_OFFLINE
    return id == UPGRADE_TOME_CHAOS;
#else
    (void)id;
    return false;
#endif
}

static const float RARITY_MULTIPLIER[RARITY_COUNT] = {1, 1, 1.2f, 1.4f, 1.6f, 2};

const char *upgrade_name(UpgradeId id)
{
    const WeaponEntry *entry = weapon_entry(id);
    return entry ? combat_weapon(entry->kind)->name : TOMES[id].name;
}

UpgradeId upgrade_for_weapon(WeaponKind kind)
{
    for (unsigned id = 0; id < UPGRADE_COUNT; ++id)
        if (WEAPONS[id].upgrades && WEAPONS[id].kind == kind)
            return (UpgradeId)id;
    return UPGRADE_WIRELESS_DAGGER;
}

int upgrade_weapon(UpgradeId id)
{
    const WeaponEntry *entry = weapon_entry(id);
    return entry ? (int)entry->kind : -1;
}

bool upgrade_is_tome(UpgradeId id)
{
    return upgrade_weapon(id) < 0;
}

void upgrades_init(UpgradeState *state)
{
    *state = (UpgradeState){0};
    state->level[UPGRADE_WIRELESS_DAGGER] = 1;
    state->weapon_slots = UPGRADE_WEAPON_BASE_SLOTS;
    state->tome_slots = UPGRADE_TOME_BASE_SLOTS;
}

float upgrades_rng_unit(UpgradeRng *rng)
{
    uint32_t x = rng->state ? rng->state : 1;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x;
    return (x >> 8) / 16777216.0f;
}

unsigned upgrades_rng_below(UpgradeRng *rng, unsigned limit)
{
    return (unsigned)(upgrades_rng_unit(rng) * limit);
}

void upgrades_rarity_weights(float luck, float weights[RARITY_COUNT - 1])
{
    const float base[RARITY_COUNT - 1] = {1.5f, 0.3f, 0.15f, 0.04f, 0.0085f};
    const float scaled_luck = logf(luck + 1) * -1.5f;
    float total = 0;
    for (unsigned i = 0; i < RARITY_COUNT - 1; ++i) {
        weights[i] = base[i] * powf(1.5f, (RARITY_COUNT - 2 - i) * scaled_luck);
        total += weights[i];
    }
    for (unsigned i = 0; i < RARITY_COUNT - 1; ++i)
        weights[i] /= total;
}

UpgradeRarity upgrades_pick_rarity(float luck, float roll)
{
    float weights[RARITY_COUNT - 1], cumulative = 0;
    upgrades_rarity_weights(luck, weights);
    for (unsigned i = 0; i < RARITY_COUNT - 1; ++i) {
        cumulative += weights[i];
        if (cumulative >= roll)
            return (UpgradeRarity)(RARITY_COMMON + i);
    }
    return RARITY_COMMON;
}

float upgrades_scale(float value, UpgradeRarity rarity)
{
    return roundf(value * RARITY_MULTIPLIER[rarity] * 100) / 100;
}

float upgrades_rarity_multiplier(UpgradeRarity rarity)
{
    return RARITY_MULTIPLIER[rarity];
}

static unsigned max_level(UpgradeId id)
{
    return upgrade_is_tome(id) ? UPGRADE_TOME_MAX_LEVEL : UPGRADE_WEAPON_MAX_LEVEL;
}

static unsigned owned_tomes(const UpgradeState *state)
{
    unsigned count = 0;
    for (unsigned id = 0; id < UPGRADE_COUNT; ++id)
        if (upgrade_is_tome((UpgradeId)id) && state->level[id])
            ++count;
    return count;
}

static unsigned owned_weapons(const UpgradeState *state)
{
    unsigned count = 0;
    for (unsigned id = 0; id < UPGRADE_COUNT; ++id)
        if (!upgrade_is_tome((UpgradeId)id) && state->level[id])
            ++count;
    return count;
}

// An unowned upgrade needs a free slot of its kind.
static bool may_join(const UpgradeState *state, UpgradeId id)
{
#ifdef COMBAT_OFFLINE
    if (state->locked & (UINT32_C(1) << id))
        return false;
#endif
    return upgrade_is_tome(id) ? owned_tomes(state) < state->tome_slots : owned_weapons(state) < state->weapon_slots;
}

static void take(UpgradeId *pool, unsigned *count, unsigned index, UpgradeId *out)
{
    *out = pool[index];
    pool[index] = pool[--*count];
}

// rarity counts only for an upgrade the run holds; a new one comes as RARITY_NEW.
static void fill_offer(const UpgradeState *state, UpgradeRng *rng, UpgradeId id, UpgradeRarity rarity, UpgradeOffer *offer)
{
    *offer = (UpgradeOffer){.id = id};
    if (!state->level[id]) {
        // A new weapon comes as it is.
        if (!upgrade_is_tome(id))
            return;
        offer->modifiers[0] = TOMES[id].tome;
        offer->modifier_count = !random_tome(id);
        return;
    }
    offer->rarity = rarity;
    if (upgrade_is_tome(id)) {
        offer->modifiers[0] = TOMES[id].tome;
        offer->modifiers[0].value = upgrades_scale(offer->modifiers[0].value, offer->rarity);
        offer->modifier_count = !random_tome(id);
        return;
    }
    const WeaponEntry *entry = weapon_entry(id);
    const UpgradeModifier *weapon_upgrades = entry->upgrades;
    const unsigned total = entry->count;
    UpgradeModifier remaining[OFFERABLE_CAPACITY];
    unsigned left = 0;
    for (unsigned i = 0; i < total; ++i)
        if (offered(weapon_upgrades[i].stat))
            remaining[left++] = weapon_upgrades[i];
    const unsigned wanted = offer->rarity == RARITY_COMMON && upgrades_rng_below(rng, 2) != 1 ? 1 : 2;
    for (unsigned i = 0; i < wanted; ++i) {
        const unsigned index = upgrades_rng_below(rng, left);
        UpgradeModifier picked = remaining[index];
        remaining[index] = remaining[--left];
        picked.value = upgrades_scale(picked.value, offer->rarity);
        offer->modifiers[offer->modifier_count++] = picked;
    }
}

static void build_offer(const UpgradeState *state, UpgradeRng *rng, float luck, UpgradeId id, UpgradeOffer *offer)
{
    const UpgradeRarity rarity = state->level[id] ? upgrades_pick_rarity(luck, upgrades_rng_unit(rng)) : RARITY_NEW;
    fill_offer(state, rng, id, rarity, offer);
}

#ifdef COMBAT_HARNESS
const char *upgrades_make_offer(const UpgradeState *state, UpgradeRng *rng, UpgradeId id, UpgradeRarity rarity,
    UpgradeOffer *offer)
{
    if (state->level[id] >= max_level(id))
        return "the upgrade is at its max level";
    if (!state->level[id] && rarity != RARITY_NEW)
        return "'rarity' applies only to an upgrade the run holds: this one is not owned";
    if (!state->level[id] && !may_join(state, id))
        return "the run cannot take this upgrade: it is locked or there is no free slot of its kind";
    fill_offer(state, rng, id, state->level[id] && rarity == RARITY_NEW ? RARITY_COMMON : rarity, offer);
    return NULL;
}
#endif

unsigned upgrades_roll(const UpgradeState *state, UpgradeRng *rng, float luck, UpgradeOffer offers[UPGRADE_OFFERS])
{
    UpgradeId owned[UPGRADE_COUNT], available[UPGRADE_COUNT];
    unsigned owned_count = 0, available_count = 0;
    for (unsigned id = 0; id < UPGRADE_COUNT; ++id) {
        const unsigned level = state->level[id];
        if (level >= max_level((UpgradeId)id))
            continue;
        if (level)
            owned[owned_count++] = (UpgradeId)id;
        else if (may_join(state, (UpgradeId)id))
            available[available_count++] = (UpgradeId)id;
    }
    const unsigned total = owned_count + available_count;
    const unsigned count = total < UPGRADE_OFFERS ? total : UPGRADE_OFFERS;
    UpgradeId chosen[UPGRADE_OFFERS];
    for (unsigned i = 0; i < count; ++i) {
        const bool fresh = available_count && (!owned_count || upgrades_rng_unit(rng) >= 1.0f / count);
        if (fresh)
            take(available, &available_count, upgrades_rng_below(rng, available_count), &chosen[i]);
        else
            take(owned, &owned_count, upgrades_rng_below(rng, owned_count), &chosen[i]);
    }
    for (unsigned i = 0; i < count; ++i)
        build_offer(state, rng, luck, chosen[i], &offers[i]);
    return count;
}

#ifdef COMBAT_OFFLINE
// These flat stats are fractions.
static bool fraction(UpgradeStat stat)
{
    return stat == STAT_ARMOR || stat == STAT_EVASION || stat == STAT_LIFESTEAL || stat == STAT_CRIT_CHANCE ||
        stat == STAT_CRIT_DAMAGE || stat == STAT_LUCK;
}
#endif

const char *upgrades_stat_label(UpgradeStat stat)
{
    switch (stat) {
    case STAT_MAX_HEALTH: return "Max Health";
    case STAT_HEALTH_REGEN: return "Health Regen";
    case STAT_SHIELD: return "Shield";
    case STAT_THORNS: return "Thorns";
    case STAT_ARMOR: return "Armor";
    case STAT_DURATION: return "Duration";
    case STAT_LIFESTEAL: return "Lifesteal";
    case STAT_JUMP_HEIGHT: return "Jump Height";
    case STAT_EXTRA_JUMPS: return "Extra Jumps";
    case STAT_EVASION: return "Evasion";
    case STAT_SIZE: return "Size";
    case STAT_PROJECTILE_SPEED: return "Projectile Speed";
    case STAT_DAMAGE: return "Damage";
    case STAT_ATTACK_SPEED: return "Attack Speed";
    case STAT_PROJECTILES: return "Projectiles";
    case STAT_CRIT_CHANCE: return "Crit Chance";
    case STAT_CRIT_DAMAGE: return "Crit Damage";
    case STAT_KNOCKBACK: return "Knockback";
    case STAT_MOVE_SPEED: return "Move Speed";
    case STAT_PICKUP_RANGE: return "Pickup Range";
    case STAT_LUCK: return "Luck";
    case STAT_GOLD: return "Gold Gain";
    case STAT_XP: return "XP Gain";
    case STAT_PROJECTILE_BOUNCES: return "Projectile Bounces";
    case STAT_SILVER: return "Silver Gain";
    default: return "Stat";
    }
}

void upgrades_describe(const UpgradeOffer *offer, char *out, unsigned size)
{
    unsigned used = 0;
    if (size)
        out[0] = 0;
    if (!offer->modifier_count && upgrade_weapon(offer->id) >= 0)
        snprintf(out, size, "New weapon");
    else if (random_tome(offer->id))
        snprintf(out, size, "A random stat");
    for (unsigned i = 0; i < offer->modifier_count && used + 1 < size; ++i) {
        const UpgradeModifier *modifier = &offer->modifiers[i];
        bool percent = modifier->type != MODIFY_FLAT;
#ifdef COMBAT_OFFLINE
        percent |= fraction(modifier->stat);
#endif
        const int written = snprintf(out + used, size - used, "%s+%g%s %s", i ? ", " : "",
                                     percent ? modifier->value * 100 : modifier->value, percent ? "%" : "",
                                     upgrades_stat_label(modifier->stat));
        if (written < 0)
            return;
        used += (unsigned)written;
    }
}

#ifdef COMBAT_OFFLINE
void upgrades_describe_reward(const UpgradeModifier *reward, char *out, unsigned size)
{
    const UpgradeStat stat = reward->stat;
    const bool percent = reward->type != MODIFY_FLAT || fraction(stat);
    snprintf(out, size, "+%g%s %s", percent ? reward->value * 100 : reward->value, percent ? "%" : "", upgrades_stat_label(stat));
}
#endif

void upgrades_apply(UpgradeState *state, const UpgradeOffer *offer)
{
    const UpgradeId id = offer->id;
    if (upgrade_is_tome(id) && !state->level[id])
        state->tome_total[id] = TOMES[id].tome.type == MODIFY_MULTIPLICATION ? 1 : 0;
    ++state->level[id];
    for (unsigned i = 0; i < offer->modifier_count; ++i) {
        const UpgradeModifier *modifier = &offer->modifiers[i];
        if (upgrade_is_tome(id))
            state->tome_total[id] += modifier->value;
        else if (modifier->type == MODIFY_FLAT)
            state->weapon_flat[upgrade_weapon(id)][modifier->stat] += modifier->value;
        else if (modifier->type == MODIFY_ADDITION)
            state->weapon_addition[upgrade_weapon(id)][modifier->stat] += modifier->value;
    }
}

static void accumulate(UpgradeModify type, float value, float *flat, float *addition, float *multiplication)
{
    if (type == MODIFY_FLAT)
        *flat += value;
    else if (type == MODIFY_ADDITION)
        *addition += value;
    else
        *multiplication *= value;
}

static float passive_bonus(const UpgradeState *state, float per_level)
{
#ifdef COMBAT_OFFLINE
    return per_level * state->pc_level;
#else
    (void)state;
    return per_level;
#endif
}

float upgrades_stat_raw(const UpgradeState *state, const CombatCharacter *character, UpgradeStat stat)
{
    float flat = 0, addition = 0, multiplication = 1;
    if (stat == STAT_MAX_HEALTH)
        flat += character->max_health_flat;
    else if (stat == STAT_SHIELD)
        flat += character->shield;
    else if (stat == STAT_MOVE_SPEED)
        addition += character->move_speed_addition;
    else if (stat == STAT_PICKUP_RANGE)
        flat += character->pickup_range;
    else if (stat == STAT_LUCK)
        flat += character->luck + passive_bonus(state, character->luck_per_level);
    else if (stat == STAT_EVASION)
        flat += character->evasion;
    else if (stat == STAT_ARMOR)
        flat += character->armor + passive_bonus(state, character->armor_per_level);
    else if (stat == STAT_HEALTH_REGEN)
        flat += character->health_regen;
    else if (stat == STAT_LIFESTEAL)
        flat += character->lifesteal;
    else if (stat == STAT_CRIT_CHANCE)
        flat += passive_bonus(state, character->crit_chance_per_level);
    for (unsigned id = 0; id < UPGRADE_COUNT; ++id)
        if (upgrade_is_tome((UpgradeId)id) && state->level[id] && TOMES[id].tome.stat == stat)
            accumulate(TOMES[id].tome.type, state->tome_total[id], &flat, &addition, &multiplication);
    const float base = (unsigned)stat < sizeof BASE_STATS / sizeof *BASE_STATS ? BASE_STATS[stat] : 0;
#ifdef COMBAT_OFFLINE
    flat += state->item_flat[stat] + state->shrine_flat[stat];
    addition += state->item_addition[stat] + state->shrine_addition[stat];
    multiplication *= 1 + state->item_multiplier[stat];
    multiplication = ldexpf(multiplication, state->shrine_doublings[stat]);
    if (stat == STAT_SILVER)
        addition += state->silver_addition;
#endif
    return (base + flat) * (1 + addition) * multiplication;
}

float upgrades_stat(const UpgradeState *state, const CombatCharacter *character, UpgradeStat stat)
{
    const float value = upgrades_stat_raw(state, character, stat);
    // CheckFinalValue's diminishing returns.
    if (stat == STAT_ARMOR)
        return value / (value + 0.75f) * 0.999f;
    if (stat == STAT_EVASION)
        return value / (value + 1) * 0.999f;
    return value;
}
