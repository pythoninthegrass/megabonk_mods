// The triggered items; distances and radii are PC units, times are run ticks.
#include "combat_internal.h"

#include <math.h>

static unsigned ticks(float seconds)
{
    return (unsigned)lroundf(seconds * COMBAT_HZ);
}

static float stat(const Combat *game, UpgradeStat id)
{
    return upgrades_stat(&game->upgrades, game->character, id);
}

// MyPlayer.baseDamage.
static float base_damage(const Combat *game)
{
    return 8 + game->upgrades.pc_level;
}

static CombatVec offset_to(const Combat *game, unsigned slot)
{
    const CombatVec at = game->enemies[slot].position;
    return (CombatVec){at.x - game->player.x, at.z - game->player.z};
}

static bool within(CombatVec offset, float radius)
{
    const float world = radius / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    return offset.x * offset.x + offset.z * offset.z <= world * world;
}

void triggers_acquired(Combat *game, unsigned item)
{
    LootState *loot = &game->loot;
    if (item == ITEM_GoldenShield) {
        const unsigned bonus = (unsigned)(game->upgrades.pc_level * 0.2f);
        loot->shield_gold = (6 + (bonus < 20 ? bonus : 20)) * game->items[item];
    } else if (item == ITEM_Campfire && game->items[item] == 1) {
        loot->camp_anchor_x = game->player.x;
        loot->camp_anchor_z = game->player.z;
        loot->camp_ready = game->run_ticks + ticks(0.6f);
    }
}

// ItemCampfire.Tick: a camp appears after 0.6 s within 1.75 units of one spot.
static void tick_campfire(Combat *game)
{
    LootState *loot = &game->loot;
    const CombatVec moved = {game->player.x - loot->camp_anchor_x, game->player.z - loot->camp_anchor_z};
    if (!within(moved, 1.75f)) {
        loot->camp_anchor_x = game->player.x;
        loot->camp_anchor_z = game->player.z;
        loot->camp_ready = game->run_ticks + ticks(0.6f);
        if (loot->camp) {
            loot->camp = false;
            combat_refresh_items(game, false);
        }
    } else if (!loot->camp && game->run_ticks > loot->camp_ready) {
        loot->camp = true;
        combat_refresh_items(game, false);
    }
}

// ItemGoldenGlove.GetExtraGold and ItemBorgor.OnEnemyDied.
void triggers_killed(Combat *game, unsigned slot)
{
    const unsigned glove = game->items[ITEM_GoldenGlove];
    if (glove) {
        const float chance = 0.15f * glove;
        const float whole = chance > 1 ? floorf(chance) : 0;
        const float extra = whole + (upgrades_rng_unit(&game->proc_rng) < chance - whole);
        game->gold += extra * stat(game, STAT_GOLD);
    }
    const unsigned borgar = game->items[ITEM_Borgar];
    if (!borgar || upgrades_rng_unit(&game->proc_rng) > 0.02f + 0.01f * (borgar - 1) ||
        !within(offset_to(game, slot), 35))
        return;
    // The oldest gives way when the ground is full.
    CombatBurger *burger = game->burgers;
    for (unsigned i = 1; i < BURGER_CAPACITY; ++i)
        if (game->burgers[i].until < burger->until)
            burger = &game->burgers[i];
    *burger = (CombatBurger){game->enemies[slot].position, game->run_ticks + ticks(30)};
}

// Borgar.OnCollisionEnter and Update: walking over one heals, and it lasts 30 s.
static void tick_burgers(Combat *game)
{
    const float heal = fmaxf(2.0f * game->items[ITEM_Borgar] + 8, 0.08f * game->max_health);
    for (unsigned i = 0; i < BURGER_CAPACITY; ++i) {
        CombatBurger *burger = &game->burgers[i];
        if (!burger->until)
            continue;
        const float x = burger->position.x - game->player.x, z = burger->position.z - game->player.z;
        const bool taken = x * x + z * z <= 0.36f;
        if (game->run_ticks >= burger->until) {
            burger->until = 0;
        } else if (taken) {
            burger->until = 0;
            combat_heal(game, floorf(heal));
        }
    }
}

void triggers_tick(Combat *game)
{
    tick_burgers(game);
    LootState *loot = &game->loot;
    if (loot->cloak_stacks && game->run_ticks > loot->cloak_until) {
        loot->cloak_stacks = 0;
        combat_refresh_items(game, false);
    }
    if (loot->shroud_stacks && game->run_ticks > loot->shroud_until) {
        loot->shroud_stacks = 0;
        combat_refresh_items(game, false);
    }
    if (game->items[ITEM_Campfire])
        tick_campfire(game);
}

// ItemElectricPlug.OnPlayerHit, on every call to PlayerHealth.Damage.
void triggers_damage_called(Combat *game)
{
    const unsigned held = game->items[ITEM_ElectricPlug];
    if (!held)
        return;
    const float radius = stat(game, STAT_SIZE) * 4 + 12;
    unsigned targets = 6 + 4 * (held - 1);
    for (unsigned i = 0; i < COMBAT_CAPACITY && targets; ++i) {
        const CombatVec offset = offset_to(game, i);
        if (!game->enemies[i].hp || !within(offset, radius))
            continue;
        --targets;
        combat_hit_enemy(game, i, combat_item_damage(game, 0.8f * base_damage(game), 0.5f));
        if (game->enemies[i].hp)
            combat_knock(game, i, offset, stat(game, STAT_KNOCKBACK) * 1.5f);
    }
}

// ItemPhantomShroud.OnEvade.
void triggers_evaded(Combat *game)
{
    const unsigned held = game->items[ITEM_PhantomShroud];
    if (!held)
        return;
    LootState *loot = &game->loot;
    loot->shroud_until = game->run_ticks + ticks(fminf(0.5f * (held - 1) + 3, 6));
    if (loot->shroud_stacks < 4 * held)
        ++loot->shroud_stacks;
    loot->shroud_strike = true;
    combat_refresh_items(game, false);
}

// ItemPhantomShroud.PreAttack: the first attack after an evasion.
float triggers_strike(Combat *game)
{
    if (!game->loot.shroud_strike)
        return 1;
    game->loot.shroud_strike = false;
    return 0.5f * (game->items[ITEM_PhantomShroud] - 1) + 2;
}

bool triggers_time_frozen(const Combat *game)
{
    return game->run_ticks < game->loot.frozen_until;
}

bool triggers_immune(const Combat *game)
{
    return game->run_ticks < game->loot.immune_until;
}

// ItemMirror.ReflectDamage: the hit goes back in a 60 degree cone, and half a second of immunity follows.
bool triggers_reflect(Combat *game, unsigned attacker, float damage)
{
    const unsigned held = game->items[ITEM_Mirror];
    LootState *loot = &game->loot;
    const unsigned cooldown = ticks(held < 4 ? 8.0f - held : 4.0f);
    if (!held || attacker >= COMBAT_CAPACITY || game->run_ticks <= loot->mirror_used + cooldown)
        return false;
    loot->mirror_used = game->run_ticks;
    loot->immune_until = game->run_ticks + ticks(0.5f);
    const CombatVec aim = offset_to(game, attacker);
    const float aim_length = hypotf(aim.x, aim.z);
    const float radius = stat(game, STAT_SIZE) * 10;
    const float reflected = fmaxf(1, roundf((1 + 0.25f * held) * damage * stat(game, STAT_DAMAGE)));
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        const CombatVec offset = offset_to(game, i);
        const float along = offset.x * aim.x + offset.z * aim.z;
        // cos 30
        if (!game->enemies[i].hp || !within(offset, radius) ||
            along < 0.8660254f * hypotf(offset.x, offset.z) * aim_length)
            continue;
        combat_hit_enemy(game, i, (unsigned)reflected);
        if (game->enemies[i].hp)
            combat_knock(game, i, offset, stat(game, STAT_KNOCKBACK) * 3);
    }
    return true;
}

// PlayerHealth.Damage at no health: Za Warudo is spent, health refills and time stops for 15 s.
void triggers_survive(Combat *game)
{
    if (game->health || !game->items[ITEM_ZaWarudo])
        return;
    --game->items[ITEM_ZaWarudo];
    game->loot.frozen_until = game->run_ticks + ticks(15);
    game->health = game->max_health;
}

// A_TakeDamage: ItemCowardsCloak.OnDamage and ItemGoldenShield.OnPlayerTakeDamage.
void triggers_damaged(Combat *game)
{
    LootState *loot = &game->loot;
    const unsigned cloak = game->items[ITEM_CowardsCloak];
    if (cloak) {
        if (loot->cloak_stacks < 2)
            ++loot->cloak_stacks;
        loot->cloak_until = game->run_ticks + ticks(0.5f * cloak - 1 + 3);
        combat_refresh_items(game, false);
    }
    if (game->items[ITEM_GoldenShield] && game->run_ticks >= loot->shield_ready) {
        loot->shield_ready = game->run_ticks + ticks(0.1f);
        // Spawned money is worth the gold stat a piece when picked up.
        game->gold += fmaxf(1, loot->shield_gold) * stat(game, STAT_GOLD);
    }
}
