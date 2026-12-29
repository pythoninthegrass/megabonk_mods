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

// ItemUtility.TryProc.
static bool try_proc(Combat *game, float chance, float proc_coefficient)
{
    return upgrades_rng_unit(&game->proc_rng) < chance * proc_coefficient;
}

static bool alive_within(const Combat *game, unsigned slot, CombatVec center, float radius)
{
    const CombatVec at = game->enemies[slot].position;
    return game->enemies[slot].hp && within((CombatVec){at.x - center.x, at.z - center.z}, radius);
}

// Debuffs count in global half seconds, and Duration lengthens them.
static unsigned debuff_ticks(const Combat *game, float seconds)
{
    return (unsigned)lrintf(stat(game, STAT_DURATION) * 2 * seconds);
}

static void refresh_ticks(unsigned *left, unsigned ticks_now)
{
    if (*left < ticks_now)
        *left = ticks_now;
}

// EnemyStats.GetCapCC: 15 stuns or freezes an enemy, fading over half an hour once the final swarm is 20 minutes old.
static unsigned control_cap(const Combat *game)
{
    const float late = (float)game->swarm_ticks / COMBAT_HZ - 1200;
    const int cap = 15 - (late > 0 ? (int)(late / 1800 * 15) : 0);
    return cap > 0 ? (unsigned)cap : 0;
}

// Stun or freeze: each application counts against the cap.
static bool control(Combat *game, unsigned slot, unsigned *left, unsigned *applied)
{
    // Enemy.AddDebuff skips an invulnerable enemy.
    if (!game->enemies[slot].hp || game->enemies[slot].kind == COMBAT_ENEMY_OVERTIME_GHOST || ++*applied > control_cap(game))
        return false;
    refresh_ticks(left, debuff_ticks(game, 3));
    game->knockback[slot] = (CombatVec){0, 0};
    return true;
}

bool triggers_held(const Combat *game, unsigned slot)
{
    return game->statuses[slot].stun_ticks || game->statuses[slot].freeze_ticks;
}

static void detonate(Combat *game, unsigned slot)
{
    CombatStatus *status = &game->statuses[slot];
    const unsigned damage = (unsigned)fmaxf(1, roundf(status->mark_damage));
    status->mark_ticks = status->mark_stacks = 0;
    status->mark_damage = 0;
    combat_hit_enemy(game, slot, damage);
}

// DebuffBloodmark.OnEnemyDamaged: the mark goes off as soon as it can finish the enemy.
void triggers_hurt(Combat *game, unsigned slot)
{
    const CombatStatus *status = &game->statuses[slot];
    if (status->mark_stacks && game->enemies[slot].hp <= status->mark_damage)
        detonate(game, slot);
}

static void poison(Combat *game, unsigned slot, unsigned stacks)
{
    if (!game->enemies[slot].hp || !stacks)
        return;
    game->statuses[slot].poison_stacks += stacks;
    refresh_ticks(&game->statuses[slot].poison_ticks, debuff_ticks(game, 5));
}

// DebuffBloodmark.AddStacks.
static void mark(Combat *game, unsigned slot, unsigned stacks)
{
    if (!game->enemies[slot].hp || !stacks)
        return;
    CombatStatus *status = &game->statuses[slot];
    status->mark_stacks += stacks;
    status->mark_damage = 0.75f * base_damage(game) * status->mark_stacks * stat(game, STAT_DAMAGE);
    refresh_ticks(&status->mark_ticks, debuff_ticks(game, 5));
    triggers_hurt(game, slot);
}

// Enemy.DebuffTick, every half second.
static void tick_debuffs(Combat *game)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        CombatStatus *status = &game->statuses[i];
        if (status->stun_ticks)
            --status->stun_ticks;
        if (status->freeze_ticks)
            --status->freeze_ticks;
        if (status->mark_ticks && !--status->mark_ticks && game->enemies[i].hp)
            detonate(game, i);
        if (!status->poison_ticks || !game->enemies[i].hp)
            continue;
        const float damage = status->poison_stacks * fmaxf(1, stat(game, STAT_DAMAGE));
        if (!--status->poison_ticks)
            status->poison_stacks = 0;
        game->hit_source = DAMAGE_POISON;
        combat_hit_enemy(game, i, (unsigned)roundf(damage));
    }
}

// The whole part of a chance is certain stacks; the rest is one roll.
static unsigned rolled_stacks(Combat *game, float total, float proc_coefficient)
{
    const float whole = floorf(total);
    return (unsigned)whole + (total > whole && try_proc(game, total - whole, proc_coefficient));
}

// ItemGlovesLightning.ProcOnHitEffects.
static void lightning_strike(Combat *game, unsigned slot, CombatVec center)
{
    if (!game->items[ITEM_GloveLightning] || game->run_ticks < game->loot.stun_ready || !game->enemies[slot].hp)
        return;
    game->loot.stun_ready = game->run_ticks + 1;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!alive_within(game, i, center, 8))
            continue;
        game->loot.stun_ready = game->run_ticks + ticks(10);
        combat_hit_enemy(game, i, combat_item_damage(game, 3 * base_damage(game), 0));
        control(game, i, &game->statuses[i].stun_ticks, &game->statuses[i].stuns);
    }
}

// ItemIceCube.ProcOnHitEffects; no weapon in the preview deals ice damage, so only its own hit can freeze.
static void ice(Combat *game, unsigned slot, unsigned damage, float proc_coefficient)
{
    const unsigned held = game->items[ITEM_IceCube];
    const float chance = 0.2f * held, freeze = 0.4f * held;
    if (!held || !try_proc(game, chance / (chance + 0.5f), proc_coefficient))
        return;
    combat_hit_enemy(game, slot, (unsigned)fmaxf(1, roundf(0.4f * held * damage)));
    if (try_proc(game, freeze / (freeze + 0.6f), 1) &&
        control(game, slot, &game->statuses[slot].freeze_ticks, &game->statuses[slot].freezes))
        ++game->run_stats[RUN_STAT_ICE_CUBE_FREEZES];
}

// ItemMoldyCheese and ItemUnstableTransfusion.
static void infect(Combat *game, unsigned slot, float proc_coefficient)
{
    const unsigned cheese = game->items[ITEM_MoldyCheese], transfusion = game->items[ITEM_UnstableTransfusion];
    if (cheese) {
        const unsigned stacks = rolled_stacks(game, 0.4f * cheese, proc_coefficient);
        if (game->enemies[slot].hp)
            game->run_stats[RUN_STAT_MOLDY_CHEESE_PROCS] += stacks;
        poison(game, slot, stacks);
    }
    // The transfusion rolls its whole chance before it rolls for stacks.
    if (transfusion && try_proc(game, 0.35f * transfusion, proc_coefficient))
        mark(game, slot, rolled_stacks(game, 0.35f * transfusion, proc_coefficient));
}

// ItemBonker.ProcOnHitEffects: a bonk, then for the first four a tick the hit again on everything near.
static void bonk(Combat *game, unsigned slot, unsigned damage, float proc_coefficient, float knockback)
{
    const unsigned held = game->items[ITEM_Bonker];
    if (!held || !try_proc(game, 0.02f + 0.015f * (held - 1), proc_coefficient))
        return;
    ++game->loot.bonks;
    const CombatVec center = game->enemies[slot].position;
    const float bonked = (20 + 10.0f * (held - 1)) * damage;
    combat_hit_enemy(game, slot, (unsigned)fminf(bonked, 4e9f));
    if (game->loot.bonks >= 5)
        return;
    const float radius = fminf(held + 6.0f, 10);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!alive_within(game, i, center, radius))
            continue;
        combat_hit_enemy(game, i, damage);
        if (game->enemies[i].hp)
            combat_knock(game, i, offset_to(game, i), knockback * 1.25f);
    }
}

// ItemSpicyMeatball.ProcOnHitEffects.
static void explode_meatball(Combat *game, CombatVec center, unsigned damage, float proc_coefficient)
{
    if (!game->items[ITEM_SpicyMeatball] || game->loot.explosions >= 50 || !try_proc(game, 0.25f, proc_coefficient))
        return;
    ++game->loot.explosions;
    const unsigned spread = (unsigned)fmaxf(1, roundf(0.65f * damage));
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        if (alive_within(game, i, center, game->loot.meatball_radius))
            combat_hit_enemy(game, i, spread);
}

// ItemGlovesPower.ProcOnHitEffects.
static void power_blast(Combat *game, CombatVec center, float proc_coefficient)
{
    const unsigned held = game->items[ITEM_GlovePower];
    const float chance = 0.08f * held;
    if (!held || game->run_ticks < game->loot.power_ready ||
        !try_proc(game, chance / (chance + 0.5f), proc_coefficient))
        return;
    game->loot.power_ready = game->run_ticks + ticks(fmaxf(0.2f, fminf(3.2f - 0.2f * held, 1.5f)));
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!alive_within(game, i, center, held * 5.0f + 10))
            continue;
        combat_hit_enemy(game, i, combat_item_damage(game, 1.25f * base_damage(game), 0));
        if (game->enemies[i].hp)
            combat_knock(game, i, offset_to(game, i), 9999);
    }
}

// ItemGlovesBlood.ProcOnHitEffects: no roll; 9 s after it catches anything.
static void blood_drain(Combat *game, CombatVec center)
{
    if (!game->items[ITEM_GloveBlood] || game->run_ticks < game->loot.blood_ready)
        return;
    game->loot.blood_ready = game->run_ticks + 1;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!alive_within(game, i, center, 10))
            continue;
        game->loot.blood_ready = game->run_ticks + ticks(9);
        combat_hit_enemy(game, i, combat_item_damage(game, 3.15f * base_damage(game), 0));
        mark(game, i, game->items[ITEM_GloveBlood]);
        combat_heal(game, lrintf(game->max_health * 0.075f));
    }
}

// ItemInventory.PostDamage: the proc items answer the hit, once more per Overpowered Lamp.
void combat_proc_hit(Combat *game, unsigned slot, unsigned damage, float proc_coefficient, float knockback)
{
    const CombatVec center = game->enemies[slot].position;
    combat_hit_enemy(game, slot, damage);
    if (proc_coefficient <= 0)
        return;
    for (unsigned i = 0; i <= game->items[ITEM_OverpoweredLamp]; ++i) {
        bonk(game, slot, damage, proc_coefficient, knockback);
        explode_meatball(game, center, damage, proc_coefficient);
        power_blast(game, center, proc_coefficient);
        blood_drain(game, center);
        lightning_strike(game, slot, center);
        ice(game, slot, damage, proc_coefficient);
        infect(game, slot, proc_coefficient);
    }
}

void triggers_acquired(Combat *game, unsigned item)
{
    LootState *loot = &game->loot;
    if (item == ITEM_SpicyMeatball) {
        const float radius = stat(game, STAT_SIZE) * (game->items[item] + 3.0f);
        loot->meatball_radius = fmaxf(1, fminf(radius, 8));
    } else if (item == ITEM_GoldenShield) {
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
    LootState *loot = &game->loot;
    loot->bonks = loot->explosions = 0;
    if (game->run_ticks % (COMBAT_HZ / 2) == 0)
        tick_debuffs(game);
    tick_burgers(game);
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
        const float knockback = stat(game, STAT_KNOCKBACK) * 1.5f;
        combat_proc_hit(game, i, combat_item_damage(game, 0.8f * base_damage(game), 0.5f), 0.5f, knockback);
        if (game->enemies[i].hp)
            combat_knock(game, i, offset, knockback);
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
        combat_proc_hit(game, i, (unsigned)reflected, 1, stat(game, STAT_KNOCKBACK) * 3);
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
