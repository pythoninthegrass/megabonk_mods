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

void triggers_tick(Combat *game)
{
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
