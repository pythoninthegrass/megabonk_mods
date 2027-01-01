// The triggered items, each traced to its class in the pinned build.
#include "combat_internal.h"
#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static Combat game;
static CombatCharacter dodger;

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-3f;
}

static void clear_enemies(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void start_as(const CombatCharacter *character)
{
    combat_start_slice(&game, 495261, character, PROGRESS_MAP_FOREST, 0);
    clear_enemies();
    // No attack of the player's own unless a test asks for one.
    game.weapons[0].cooldown = game.weapons[0].interval = 1000000;
}

static void start(void)
{
    start_as(&COMBAT_SIR_OOFIE);
}

static float stat(UpgradeStat id)
{
    return upgrades_stat(&game.upgrades, game.character, id);
}

static float raw(UpgradeStat id)
{
    return upgrades_stat_raw(&game.upgrades, game.character, id);
}

static void grant(unsigned item, unsigned copies)
{
    for (unsigned i = 0; i < copies; ++i)
        combat_grant_item(&game, item);
}

static void tick(void)
{
    game.weapons[0].cooldown = game.weapons[0].wait = 1000000;
    combat_tick(&game, (CombatInput){0});
}

static void idle_seconds(float seconds)
{
    for (unsigned i = 0; i < (unsigned)lroundf(seconds * COMBAT_HZ); ++i) {
        clear_enemies();
        tick();
    }
}

// Puts a sturdy enemy this many PC units from the player along x.
static CombatEnemy *place(unsigned slot, float distance)
{
    CombatEnemy *enemy = &game.enemies[slot];
    if (!enemy->hp)
        ++game.live;
    *enemy = (CombatEnemy){
        {game.player.x + distance / COMBAT_PC_UNITS_PER_WORLD_UNIT, game.player.z}, 100000, COMBAT_ENEMY_NORMAL};
    return enemy;
}

// One contact hit from an enemy in slot 0; other enemies stay where they were put.
static void get_hit(void)
{
    place(0, 0.5f);
    game.hit_cooldown = game.contact_block = game.contact_ready[0] = 0;
    game.health = game.max_health;
    game.shield = 0;
    tick();
}

static void cowards_cloak_speeds_up_a_hurt_player(void)
{
    start();
    const float before = raw(STAT_MOVE_SPEED);
    grant(ITEM_CowardsCloak, 1);
    assert(close_to(raw(STAT_MOVE_SPEED), before * 1.05f));
    const float speed = stat(STAT_MOVE_SPEED);
    get_hit();
    assert(close_to(stat(STAT_MOVE_SPEED), speed * 1.3f));
    get_hit();
    get_hit();
    assert(close_to(stat(STAT_MOVE_SPEED), speed * 1.6f));
    idle_seconds(2.4f);
    assert(close_to(stat(STAT_MOVE_SPEED), speed * 1.6f));
    idle_seconds(0.2f);
    assert(close_to(stat(STAT_MOVE_SPEED), speed));
}

static void phantom_shroud_answers_an_evasion(void)
{
    dodger = COMBAT_SIR_OOFIE;
    dodger.evasion = 1000000;
    start_as(&dodger);
    const float evasion = raw(STAT_EVASION);
    grant(ITEM_PhantomShroud, 1);
    assert(close_to(raw(STAT_EVASION), evasion + 0.05f));
    const float speed = stat(STAT_MOVE_SPEED), damage = stat(STAT_DAMAGE), attack = stat(STAT_ATTACK_SPEED);
    get_hit();
    assert(game.health == game.max_health);
    const float own = 1 + dodger.move_speed_addition;
    assert(close_to(stat(STAT_MOVE_SPEED), speed * (own + 0.5f) / own));
    assert(close_to(stat(STAT_DAMAGE), damage * 1.5f));
    assert(close_to(stat(STAT_ATTACK_SPEED), attack * 1.25f));
    assert(game.loot.shroud_strike);
    for (unsigned i = 0; i < 5; ++i)
        get_hit();
    assert(close_to(stat(STAT_DAMAGE), damage * 3));
    idle_seconds(3.1f);
    assert(close_to(stat(STAT_DAMAGE), damage));
    assert(close_to(stat(STAT_MOVE_SPEED), speed));
}

static void campfire_burns_while_standing_still(void)
{
    start();
    const float regen = raw(STAT_HEALTH_REGEN);
    grant(ITEM_Campfire, 2);
    idle_seconds(0.5f);
    assert(close_to(raw(STAT_HEALTH_REGEN), regen));
    idle_seconds(0.2f);
    assert(close_to(raw(STAT_HEALTH_REGEN), regen + 2200));
    game.player.x += 1.8f / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    idle_seconds(0.1f);
    assert(close_to(raw(STAT_HEALTH_REGEN), regen));
}

static void golden_shield_pays_for_damage(void)
{
    start();
    game.upgrades.pc_level = 30;
    grant(ITEM_GoldenShield, 2);
    const float rate = stat(STAT_GOLD);
    get_hit();
    // (6 + 30 / 5) a copy.
    assert(close_to(game.gold, 24 * rate));
    get_hit();
    assert(close_to(game.gold, 24 * rate));
    idle_seconds(0.2f);
    get_hit();
    assert(close_to(game.gold, 48 * rate));
}

static void electric_plug_shocks_the_nearby(void)
{
    start();
    grant(ITEM_ElectricPlug, 1);
    for (unsigned i = 1; i <= 8; ++i)
        place(i, 8);
    const CombatEnemy *far = place(9, 17);
    get_hit();
    unsigned shocked = 0;
    for (unsigned i = 0; i <= 8; ++i)
        shocked += game.enemies[i].hp < 100000;
    assert(shocked == 6);
    assert(far->hp == 100000);
    // 0.8 of the base damage of 8, with no crit.
    assert(game.enemies[0].hp == 100000 - 6);
}

static void mirror_reflects_a_hit_when_ready(void)
{
    start();
    grant(ITEM_Mirror, 1);
    idle_seconds(7.1f);
    const CombatEnemy *ahead = place(1, 9);
    const CombatEnemy *behind = place(2, -9);
    get_hit();
    assert(game.health == game.max_health);
    assert(ahead->hp < 100000);
    assert(behind->hp == 100000);
    get_hit();
    // Half a second of immunity follows.
    assert(game.health == game.max_health);
    idle_seconds(0.6f);
    get_hit();
    assert(game.health < game.max_health);
}

static void za_warudo_stops_time_at_death(void)
{
    start();
    grant(ITEM_ZaWarudo, 1);
    place(0, 0);
    game.hit_cooldown = 0;
    game.health = 1;
    game.shield = 0;
    tick();
    assert(game.phase == COMBAT_PLAY);
    assert(game.health == game.max_health);
    assert(!game.items[ITEM_ZaWarudo]);
    const CombatEnemy *enemy = place(1, 20);
    const CombatVec at = enemy->position;
    get_hit();
    assert(game.health == game.max_health);
    assert(enemy->position.x == at.x && enemy->position.z == at.z);
    idle_seconds(15);
    get_hit();
    assert(game.health < game.max_health);
}

static void kill(unsigned slot, float distance)
{
    place(slot, distance);
    combat_hit_enemy(&game, slot, UINT32_MAX);
    assert(!game.enemies[slot].hp);
}

// 0.15 a copy of one more gold a kill, the whole part certain.
static void golden_glove_pays_extra_for_kills(void)
{
    start();
    grant(ITEM_GoldenGlove, 7);
    const float rate = stat(STAT_GOLD);
    for (unsigned i = 0; i < 400; ++i)
        kill(1, 10);
    assert(game.gold > 400 * 2 * rate - 0.5f);
    assert(game.gold < 400 * 2.12f * rate);
    start();
    grant(ITEM_GoldenGlove, 1);
    for (unsigned i = 0; i < 400; ++i)
        kill(1, 10);
    assert(game.gold > 430 * rate && game.gold < 490 * rate);
}

// At 100 copies every kill within 35 units drops one: it heals the larger of 208 and 8% of maximum health.
static void borgar_drops_a_heal(void)
{
    start();
    game.items[ITEM_Borgar] = 100;
    game.max_health = 10000;
    game.health = 1;
    kill(1, 36);
    assert(!game.burgers[0].until);
    kill(1, 10);
    assert(game.burgers[0].until);
    game.player = game.burgers[0].position;
    tick();
    assert(game.health == 801);
    assert(!game.burgers[0].until);
    game.max_health = 1000;
    game.health = 1;
    kill(1, 10);
    game.player = game.burgers[0].position;
    tick();
    assert(game.health == 209);
    kill(1, 10);
    idle_seconds(30.1f);
    game.player = game.burgers[0].position;
    game.health = 1;
    tick();
    assert(game.health == 1);
}

static void run_seconds(float seconds)
{
    for (unsigned i = 0; i < (unsigned)lroundf(seconds * COMBAT_HZ); ++i) {
        game.health = game.max_health;
        tick();
    }
}

static unsigned dealt(unsigned slot)
{
    return 100000 - game.enemies[slot].hp;
}

static void strike(float proc)
{
    combat_proc_hit(&game, 1, 100, proc, 0);
}

// A primary 20 units out with neighbors at these distances beyond it.
static void line_up(float near, float far)
{
    clear_enemies();
    place(1, 20);
    place(2, 20 + near);
    place(3, 20 + far);
}

// 0.02 + 0.015 per further copy, for 20 + 10 per further copy times the hit, then the hit again around it.
static void bonker_bonks(void)
{
    start();
    game.items[ITEM_Bonker] = 67;
    line_up(9.5f, 10.5f);
    strike(1);
    assert(dealt(1) == 100 + 68000 + 100);
    assert(dealt(2) == 100 && !dealt(3));
    // Only the first four bonks of a tick splash.
    for (unsigned i = 0; i < 5; ++i) {
        place(1, 20);
        strike(1);
    }
    assert(dealt(2) == 400);
}

static void spicy_meatball_explodes(void)
{
    start();
    grant(ITEM_SpicyMeatball, 1);
    line_up(3.9f, 4.5f);
    // A quarter chance, certain at a proc coefficient of 4.
    strike(4);
    assert(dealt(1) == 165 && dealt(2) == 65 && !dealt(3));
}

static void overpowered_lamp_repeats_the_procs(void)
{
    start();
    grant(ITEM_SpicyMeatball, 1);
    grant(ITEM_OverpoweredLamp, 1);
    line_up(3.9f, 4.5f);
    strike(4);
    assert(dealt(1) == 230 && dealt(2) == 130);
}

static void power_gloves_blast(void)
{
    start();
    grant(ITEM_GlovePower, 1);
    line_up(14, 16);
    strike(100);
    // 1.25 times the base damage of 8, within 15 units.
    assert(dealt(1) == 110 && dealt(2) == 10 && !dealt(3));
    strike(100);
    assert(dealt(2) == 10);
    idle_seconds(1.6f);
    line_up(14, 16);
    strike(100);
    assert(dealt(2) == 10);
}

static void blood_gloves_drain(void)
{
    start();
    grant(ITEM_GloveBlood, 1);
    line_up(9, 11);
    game.max_health = 1000;
    game.health = 1;
    strike(1);
    // 3.15 times the base damage, and 7.5% of maximum health for each enemy caught.
    assert(dealt(1) == 125 && dealt(2) == 25 && !dealt(3));
    assert(game.health == 1 + 2 * 75);
    strike(1);
    assert(dealt(2) == 25);
    // Its own mark, a stack a copy, lands after 5 s.
    run_seconds(5.5f);
    assert(dealt(2) == 25 + 6);
    idle_seconds(3.6f);
    line_up(9, 11);
    strike(1);
    assert(dealt(2) == 25);
}

// 0.4 a copy, the whole part certain: stacks tick twice a second for 5 s, at the damage stat apiece.
static void moldy_cheese_poisons(void)
{
    start();
    grant(ITEM_MoldyCheese, 5);
    place(1, 20);
    strike(1);
    run_seconds(6);
    assert(dealt(1) == 100 + 20);
}

// A stack is three quarters of the base damage, dealt when the mark runs out.
static void transfusion_marks_with_blood(void)
{
    start();
    game.items[ITEM_UnstableTransfusion] = 100;
    place(1, 20);
    strike(1);
    run_seconds(4);
    assert(dealt(1) == 100);
    run_seconds(1.5f);
    assert(dealt(1) == 100 + 210);
    // At once when it would finish the enemy.
    place(1, 20)->hp = 250;
    strike(1);
    assert(!game.enemies[1].hp);
    place(1, 20)->hp = 400;
    strike(1);
    assert(game.enemies[1].hp == 300);
    combat_hit_enemy(&game, 1, 100);
    assert(!game.enemies[1].hp);
}

static bool stays_put(unsigned slot, float seconds)
{
    const CombatVec at = game.enemies[slot].position;
    run_seconds(seconds);
    return game.enemies[slot].position.x == at.x && game.enemies[slot].position.z == at.z;
}

// 3 times the base damage and a 3 s stun within 8 units, then 10 s of rest; an enemy takes 15 stuns.
static void lightning_gloves_stun(void)
{
    start();
    grant(ITEM_GloveLightning, 1);
    line_up(7.5f, 8.5f);
    strike(1);
    assert(dealt(1) == 124 && dealt(2) == 24 && !dealt(3));
    assert(stays_put(2, 2.5f) && !stays_put(3, 0.5f));
    assert(!stays_put(2, 1));
    strike(1);
    assert(dealt(2) == 24);
    for (unsigned i = 1; i < 15; ++i) {
        game.loot.stun_ready = 0;
        strike(1);
    }
    run_seconds(3.5f);
    game.loot.stun_ready = 0;
    place(2, 27.5f);
    strike(1);
    assert(!stays_put(2, 0.5f));
}

// An ice hit for 0.4 a copy of the damage, which may freeze for 3 s.
static void ice_cube_freezes(void)
{
    start();
    game.items[ITEM_IceCube] = 50;
    place(1, 20);
    strike(2);
    assert(dealt(1) == 100 + 2000);
    assert(stays_put(1, 2.5f));
    assert(!stays_put(1, 1));
    // An invulnerable enemy takes no debuff.
    place(2, 20)->kind = COMBAT_ENEMY_OVERTIME_GHOST;
    combat_proc_hit(&game, 2, 100, 2, 0);
    assert(!triggers_held(&game, 2));
}

int main(void)
{
    moldy_cheese_poisons();
    transfusion_marks_with_blood();
    lightning_gloves_stun();
    ice_cube_freezes();
    bonker_bonks();
    spicy_meatball_explodes();
    overpowered_lamp_repeats_the_procs();
    power_gloves_blast();
    blood_gloves_drain();
    golden_glove_pays_extra_for_kills();
    borgar_drops_a_heal();
    cowards_cloak_speeds_up_a_hurt_player();
    phantom_shroud_answers_an_evasion();
    campfire_burns_while_standing_still();
    golden_shield_pays_for_damage();
    electric_plug_shocks_the_nearby();
    mirror_reflects_a_hit_when_ready();
    za_warudo_stops_time_at_death();
    return 0;
}
