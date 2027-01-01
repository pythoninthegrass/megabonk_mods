// PC health and damage units and the defensive stats, with expected values traced to the pinned build.
#include "test_offline_util.h"

#include "content_tables.h"

#include <math.h>

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-4f;
}

static void quiet_tick(Combat *game, unsigned ticks)
{
    for (unsigned i = 0; i < ticks; ++i) {
        for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
            game->enemies[slot].hp = 0;
        game->live = 0;
        combat_tick(game, (CombatInput){0});
    }
}

// One contact from an enemy of this kind, with the window, the block and its cooldown cleared.
static void touch(Combat *game, CombatEnemyKind kind)
{
    for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
        game->enemies[slot].hp = 0;
    game->enemies[0] = (CombatEnemy){game->player, 100000, kind};
    game->live = 1;
    game->hit_cooldown = game->contact_block = game->contact_ready[0] = 0;
    game->weapons[0].cooldown = 1000;
    combat_tick(game, (CombatInput){0});
}

static void choose(Combat *game, UpgradeId id, UpgradeStat stat, UpgradeModify type, float value)
{
    game->phase = COMBAT_UPGRADE;
    game->offers[0] = (UpgradeOffer){.id = id, .modifiers = {{stat, type, value}}, .modifier_count = 1};
    game->offer_count = 1;
    assert(combat_choose(game, 0));
}

static Combat start(const CombatCharacter *character)
{
    static Combat game;
    combat_start_slice(&game, 495261, character, PROGRESS_MAP_FOREST, 0);
    return game;
}

// PlayerHealth's constructor: full health, an empty shield and Shield as its ceiling.
static void vitals_start_in_pc_units(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    assert(game.health == 150 && game.max_health == 150 && game.shield == 0 && game.max_shield == 0);
    game = start(&COMBAT_FOX);
    assert(game.health == 100 && game.max_health == 100 && game.max_shield == 0);
    game = start(&COMBAT_CL4NK);
    assert(game.health == 40 && game.max_health == 40 && game.shield == 0 && game.max_shield == 50);
}

// CheckFinalValue: Armor v/(v+0.75)*0.999, Evasion v/(v+1)*0.999 over base 0.01.
static void armor_and_evasion_use_the_pc_curves(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    assert(close_to(upgrades_stat(&game.upgrades, game.character, STAT_ARMOR), 0.15f / 0.9f * 0.999f));
    assert(close_to(upgrades_stat(&game.upgrades, game.character, STAT_EVASION), 0.01f / 1.01f * 0.999f));
    game = start(&COMBAT_FOX);
    assert(upgrades_stat(&game.upgrades, game.character, STAT_ARMOR) == 0);
    assert(close_to(upgrades_stat(&game.upgrades, game.character, STAT_EVASION), 0.06f / 1.06f * 0.999f));
    choose(&game, UPGRADE_TOME_EVASION, STAT_EVASION, MODIFY_FLAT, 0.1f);
    assert(close_to(upgrades_stat(&game.upgrades, game.character, STAT_EVASION), 0.16f / 1.16f * 0.999f));
}

// EnemyData damage through GetPlayerDamage, truncated by PlayerHealth.Damage.
static void contact_takes_the_enemy_damage_less_armor(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    touch(&game, COMBAT_ENEMY_NORMAL);
    assert(game.health == 137);
    game = start(&COMBAT_FOX);
    touch(&game, COMBAT_ENEMY_NORMAL);
    assert(game.health == 85);
    touch(&game, COMBAT_ENEMY_GOBLIN_STRONG);
    assert(game.health == 60);
    touch(&game, COMBAT_ENEMY_MUMMY);
    assert(game.health == 60 - CONTENT_ENEMY_Mummy_DAMAGE);
    touch(&game, COMBAT_ENEMY_OVERTIME_GHOST);
    assert(game.health == 0 && game.phase == COMBAT_DEFEAT);
}

static void the_forest_normals_are_goblins(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    for (unsigned i = 0; i < 20; ++i) {
        const bool strong = i % 4 == 3;
        assert(game.enemies[i].kind == (strong ? COMBAT_ENEMY_GOBLIN_STRONG : COMBAT_ENEMY_NORMAL));
        assert(game.enemies[i].hp == (strong ? CONTENT_ENEMY_GoblinStrong_HP : CONTENT_ENEMY_Goblin_HP));
    }
}

static void final_swarm_ghosts_keep_their_base_health(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    quiet_tick(&game, 1);
    game.final_swarm = true;
    game.swarm_ticks = 90 * COMBAT_HZ - 1;
    quiet_tick(&game, 1);
    const unsigned ghost = find_slot(&game, COMBAT_ENEMY_GREATER_GHOST);
    assert(ghost < COMBAT_CAPACITY && game.enemies[ghost].hp == CONTENT_ENEMY_GreaterGhost_HP);
}

// Damage empties a shield holding anything at all and the excess is lost.
static void a_shield_absorbs_the_whole_hit(void)
{
    Combat game = start(&COMBAT_CL4NK);
    game.shield = 50;
    touch(&game, COMBAT_ENEMY_NORMAL);
    assert(game.shield == 35 && game.health == 40);
    game.shield = 1.5f;
    touch(&game, COMBAT_ENEMY_NORMAL);
    assert(game.shield == 0 && game.health == 40);
}

// Six seconds after the start or the last hit, max(2.5 * HealthRegen, 25) per second up to the maximum.
static void the_shield_recharges_after_six_quiet_seconds(void)
{
    Combat game = start(&COMBAT_CL4NK);
    quiet_tick(&game, 6 * COMBAT_HZ - 1);
    assert(game.shield == 0);
    quiet_tick(&game, COMBAT_HZ);
    assert(fabsf(game.shield - 25) < 0.5f);
    quiet_tick(&game, 2 * COMBAT_HZ);
    assert(game.shield == 50);
    touch(&game, COMBAT_ENEMY_NORMAL);
    assert(game.shield == 35);
    quiet_tick(&game, 6 * COMBAT_HZ - 1);
    assert(game.shield == 35);
    quiet_tick(&game, COMBAT_HZ);
    assert(game.shield == 50);
}

static void a_shield_tome_raises_the_ceiling(void)
{
    Combat game = start(&COMBAT_FOX);
    choose(&game, UPGRADE_TOME_SHIELD, STAT_SHIELD, MODIFY_FLAT, 25);
    assert(game.max_shield == 25 && game.shield == 0);
    quiet_tick(&game, 8 * COMBAT_HZ);
    assert(game.shield == 25);
}

// Base HealthRegen is 10 health a minute: one point every six seconds.
static void health_regenerates(void)
{
    Combat game = start(&COMBAT_FOX);
    game.health = 50;
    quiet_tick(&game, 6 * COMBAT_HZ - 1);
    assert(game.health == 50);
    quiet_tick(&game, 1);
    assert(game.health == 51);
    quiet_tick(&game, 54 * COMBAT_HZ);
    assert(game.health == 60);
}

static void a_regen_tome_heals_faster(void)
{
    Combat game = start(&COMBAT_FOX);
    game.health = 50;
    choose(&game, UPGRADE_TOME_REGEN, STAT_HEALTH_REGEN, MODIFY_FLAT, 40);
    const unsigned before = game.health;
    quiet_tick(&game, 60 * COMBAT_HZ);
    assert(game.health == before + 50);
}

// OnLevelUp sets a flat MaxHealth bonus equal to the PC level, and UpdateMaxValues heals the gain.
static void levels_and_health_tomes_raise_max_health(void)
{
    Combat game = start(&COMBAT_FOX);
    game.health = 50;
    choose(&game, UPGRADE_TOME_SILVER, STAT_SILVER, MODIFY_ADDITION, 0.12f);
    assert(game.level == 2 && game.max_health == 101 && game.health == 51);
    choose(&game, UPGRADE_TOME_HEALTH, STAT_MAX_HEALTH, MODIFY_FLAT, 25);
    assert(game.level == 3 && game.max_health == 127 && game.health == 77);
}

// OnEnemyDamaged: floor(Lifesteal) health per enemy hit plus one more on the fraction's roll, applied next tick.
static void lifesteal_heals_on_a_hit(void)
{
    CombatCharacter leech = COMBAT_FOX;
    leech.lifesteal = 1;
    Combat game = start(&leech);
    game.health = 50;
    for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
        game.enemies[slot].hp = 0;
    game.enemies[0] = (CombatEnemy){{game.player.x + 3.0f, game.player.z}, 100000, COMBAT_ENEMY_NORMAL};
    game.live = 1;
    for (unsigned i = 0; i < 120 && game.enemies[0].hp == 100000; ++i)
        combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.enemies[0].hp < 100000 && game.health == 50);
    quiet_tick(&game, 1);
    assert(game.health == 51);
}

static unsigned blocked_of(Combat *game, unsigned trials)
{
    unsigned blocked = 0;
    for (unsigned i = 0; i < trials; ++i) {
        game->health = game->max_health;
        touch(game, COMBAT_ENEMY_NORMAL);
        blocked += game->health == game->max_health;
    }
    return blocked;
}

// Fox evades 5.65% of hits and 13.8% with one Evasion tome.
static void evasion_blocks_hits(void)
{
    Combat game = start(&COMBAT_FOX);
    const unsigned plain = blocked_of(&game, 4000);
    assert(plain > 160 && plain < 300);
    choose(&game, UPGRADE_TOME_EVASION, STAT_EVASION, MODIFY_FLAT, 0.1f);
    const unsigned with_tome = blocked_of(&game, 4000);
    assert(with_tome > 470 && with_tome < 630);
}

static void the_forest_stage_bosses_have_pc_health_and_damage(void)
{
    Combat game = start(&COMBAT_FOX);
    game.player = game.spawner;
    assert(combat_interact(&game));
    const unsigned boss = find_slot(&game, COMBAT_ENEMY_BOSS);
    assert(game.enemies[boss].hp == CONTENT_ENEMY_Ent1_HP);
    touch(&game, COMBAT_ENEMY_BOSS);
    assert(game.health == 100 - CONTENT_ENEMY_Ent1_DAMAGE);
}

int main(void)
{
    vitals_start_in_pc_units();
    armor_and_evasion_use_the_pc_curves();
    contact_takes_the_enemy_damage_less_armor();
    the_forest_normals_are_goblins();
    final_swarm_ghosts_keep_their_base_health();
    a_shield_absorbs_the_whole_hit();
    the_shield_recharges_after_six_quiet_seconds();
    a_shield_tome_raises_the_ceiling();
    health_regenerates();
    a_regen_tome_heals_faster();
    levels_and_health_tomes_raise_max_health();
    lifesteal_heals_on_a_hit();
    evasion_blocks_hits();
    the_forest_stage_bosses_have_pc_health_and_damage();
}
