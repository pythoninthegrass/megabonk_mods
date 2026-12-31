// The stat items, each traced to its class in the pinned build.
#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static Combat game;

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-3f;
}

static void clear_enemies(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void start(void)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    clear_enemies();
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

static void idle(unsigned ticks)
{
    for (unsigned i = 0; i < ticks; ++i) {
        clear_enemies();
        combat_tick(&game, (CombatInput){0});
    }
}

// Two copies of each, against a second run without the item.
static float gained(unsigned item, UpgradeStat id)
{
    start();
    const float before = raw(id);
    grant(item, 2);
    return raw(id) - before;
}

static void plain_stats_stack_by_amount(void)
{
    assert(close_to(gained(ITEM_Backpack, STAT_PROJECTILES), 2));
    assert(close_to(gained(ITEM_Clover, STAT_LUCK), 0.2f));
    assert(close_to(gained(ITEM_Medkit, STAT_HEALTH_REGEN), 90));
    assert(close_to(gained(ITEM_Oats, STAT_MAX_HEALTH), 50));
    assert(close_to(gained(ITEM_SlipperyRing, STAT_EVASION), 0.3f));
    start();
    const float damage = stat(STAT_DAMAGE), xp = stat(STAT_XP);
    grant(ITEM_GymSauce, 2);
    assert(close_to(stat(STAT_DAMAGE), damage * 1.2f));
    grant(ITEM_TimeBracelet, 2);
    assert(close_to(stat(STAT_XP), xp + 0.16f));
}

// Beer's maximum health is an Addition, so it takes its share of the level bonus too.
static void beer_trades_health_for_damage(void)
{
    start();
    game.level = 11;
    grant(ITEM_Oats, 1);
    const unsigned health = game.max_health;
    const float damage = stat(STAT_DAMAGE);
    grant(ITEM_Beer, 2);
    assert(close_to(stat(STAT_DAMAGE), damage * 1.4f));
    assert(game.max_health == (unsigned)(health * 0.9f));
}

// BeefyRing: 10 maximum health and 0.002 damage per point of it, sampled once a second.
static void beefy_ring_turns_health_into_damage(void)
{
    start();
    const unsigned health = game.max_health;
    grant(ITEM_BeefyRing, 2);
    assert(game.max_health == health + 20);
    assert(close_to(stat(STAT_DAMAGE), 1 + game.max_health * 0.004f));
    grant(ITEM_Oats, 4);
    idle(COMBAT_HZ);
    assert(close_to(stat(STAT_DAMAGE), 1 + game.max_health * 0.004f));
}

// SpikyShield: armor, and Thorns of 200 per point of undiminished armor, dealt back on a hit that lands.
static void spiky_shield_returns_damage(void)
{
    start();
    const float armor = raw(STAT_ARMOR);
    grant(ITEM_SpikyShield, 2);
    assert(close_to(raw(STAT_ARMOR), armor + 0.2f));
    const float thorns = 2 * 200 * raw(STAT_ARMOR);
    assert(close_to(stat(STAT_THORNS), thorns));

    bool returned = false;
    for (unsigned i = 0; i < 20 && !returned; ++i) {
        clear_enemies();
        game.enemies[0] = (CombatEnemy){.position = game.player, .hp = 100000, .kind = COMBAT_ENEMY_NORMAL};
        game.live = 1;
        game.hit_cooldown = 0;
        game.weapons[0].cooldown = 1000;
        game.shot_ticks = 0;
        const float health = game.health + game.shield;
        combat_tick(&game, (CombatInput){0});
        const unsigned dealt = 100000 - game.enemies[0].hp;
        if (game.health + game.shield < health) {
            const unsigned expected = (unsigned)floorf(thorns);
            assert(dealt == expected || dealt == 2 * expected);
            returned = true;
        } else
            assert(!dealt);
    }
    assert(returned);
}

static unsigned open_chest_of_cards(void)
{
    for (unsigned i = 0; i < game.chest_count; ++i)
        if (!game.chests[i].opened && !game.chests[i].free) {
            clear_enemies();
            game.player = game.chests[i].position;
            game.player_height = forest_surface(&game.forest, game.player.x, game.player.z);
            game.gold = 1000000;
            assert(combat_interact(&game) && combat_leave_item(&game));
            return i;
        }
    assert(!"no chest");
    return 0;
}

// The cards raise their bonus as each chest window opens, so only chests after the card count.
static void credit_cards_grow_with_each_chest(void)
{
    start();
    const float luck = raw(STAT_LUCK), damage = stat(STAT_DAMAGE);
    assert(loot_chest_price(0, stat(STAT_CHEST_PRICE)) == 30);
    grant(ITEM_CreditCardGreen, 2);
    grant(ITEM_CreditCardRed, 2);
    assert(close_to(raw(STAT_LUCK), luck) && close_to(stat(STAT_DAMAGE), damage));
    for (unsigned i = 0; i < game.chest_count; ++i)
        if (!game.chests[i].free) {
            assert(combat_chest_price(&game, i) == 36);
            break;
        }
    open_chest_of_cards();
    open_chest_of_cards();
    assert(close_to(raw(STAT_LUCK), luck + 0.08f));
    assert(close_to(stat(STAT_DAMAGE), damage + 0.1f));
}

static void scarf_counts_only_in_the_air(void)
{
    start();
    const float damage = stat(STAT_DAMAGE);
    grant(ITEM_Scarf, 2);
    idle(1);
    assert(close_to(stat(STAT_DAMAGE), damage));
    combat_tick(&game, (CombatInput){.jump = true});
    assert(game.air_ticks && close_to(stat(STAT_DAMAGE), damage + 1));
    idle(2 * COMBAT_HZ);
    assert(!game.air_ticks && close_to(stat(STAT_DAMAGE), damage));
}

// GiantFork: crit chance, and a roll on each crit to multiply it by 4 plus 0.15 per further copy.
static void giant_fork_megacrits(void)
{
    start();
    const float crit = stat(STAT_CRIT_CHANCE);
    grant(ITEM_GiantFork, 1);
    float chance, multiplier;
    loot_megacrit(game.items, &chance, &multiplier);
    assert(close_to(chance, 0.14f) && close_to(multiplier, 4));
    assert(close_to(stat(STAT_CRIT_CHANCE), crit + 0.15f));
    grant(ITEM_GiantFork, 8);
    loot_megacrit(game.items, &chance, &multiplier);
    assert(close_to(chance, 1.26f) && close_to(multiplier, 5.2f));

    // Nine copies make the Sword's megacrit certain, and 136% crit chance makes every hit at least a crit.
    game.enemies[0] = (CombatEnemy){.hp = 100000, .kind = COMBAT_ENEMY_NORMAL,
                                    .position = {game.player.x + 1.0f, game.player.z}};
    game.live = 1;
    game.weapons[0].cooldown = 0;
    for (unsigned i = 0; i < COMBAT_HZ && game.enemies[0].hp == 100000; ++i)
        combat_tick(&game, (CombatInput){.aim = {1, 0}});
    const float crit_damage = game.character->weapon.damage * stat(STAT_DAMAGE) * 2 * 5.2f;
    assert(100000 - game.enemies[0].hp >= (unsigned)roundf(crit_damage));
}

// Feathers: 15% jump height and one jump in the air per copy, which first cancels any fall.
static void feathers_add_air_jumps(void)
{
    start();
    const float launch = combat_jump_speed(game.character) * 1.3f;
    grant(ITEM_Feathers, 2);
    idle(1);
    combat_tick(&game, (CombatInput){.jump = true});
    const float gravity = launch - game.player_velocity;
    assert(gravity > 0 && gravity < 0.004f);
    idle(5);
    const float rising = game.player_velocity;
    combat_tick(&game, (CombatInput){.jump = true});
    assert(close_to(game.player_velocity, rising + launch - gravity));
    while (game.player_velocity > -0.05f)
        idle(1);
    combat_tick(&game, (CombatInput){.jump = true});
    assert(close_to(game.player_velocity, launch - gravity));
    const float spent = game.player_velocity;
    combat_tick(&game, (CombatInput){.jump = true});
    assert(close_to(game.player_velocity, spent - gravity));
    while (game.air_ticks)
        idle(1);
    combat_tick(&game, (CombatInput){.jump = true});
    idle(1);
    combat_tick(&game, (CombatInput){.jump = true});
    assert(game.player_velocity > launch);
}

static void only_items_with_an_effect_are_offered(void)
{
    static const unsigned APPLIED[] = {
        ITEM_Backpack, ITEM_BeefyRing, ITEM_Beer, ITEM_Clover, ITEM_CreditCardGreen, ITEM_CreditCardRed,
        ITEM_Feathers, ITEM_GiantFork, ITEM_GymSauce, ITEM_Medkit, ITEM_Oats, ITEM_Scarf, ITEM_SlipperyRing,
        ITEM_SpikyShield, ITEM_TimeBracelet, ITEM_Campfire, ITEM_CowardsCloak, ITEM_ElectricPlug,
        ITEM_GoldenShield, ITEM_Mirror, ITEM_PhantomShroud, ITEM_ZaWarudo,
        ITEM_Borgar, ITEM_GoldenGlove,
        ITEM_Bonker, ITEM_SpicyMeatball, ITEM_OverpoweredLamp, ITEM_GlovePower, ITEM_GloveBlood,
        ITEM_MoldyCheese, ITEM_UnstableTransfusion, ITEM_GloveLightning, ITEM_IceCube,
        ITEM_Beacon, ITEM_Wrench,
    };
    unsigned applied = 0;
    for (unsigned item = 0; item < ITEM_COUNT; ++item)
        applied += loot_item_applied(item);
    assert(applied == sizeof APPLIED / sizeof *APPLIED);
    for (unsigned i = 0; i < applied; ++i)
        assert(loot_item_applied(APPLIED[i]));

    unsigned held[ITEM_COUNT] = {0}, seen[ITEM_COUNT] = {0};
    UpgradeRng rng = {7};
    for (unsigned i = 0; i < 20000; ++i)
        ++seen[loot_roll_item(held, &rng, 3)];
    for (unsigned item = 0; item < ITEM_COUNT; ++item)
        assert(!seen[item] == !loot_item_applied(item));
}

int main(void)
{
    plain_stats_stack_by_amount();
    beer_trades_health_for_damage();
    beefy_ring_turns_health_into_damage();
    spiky_shield_returns_damage();
    credit_cards_grow_with_each_chest();
    scarf_counts_only_in_the_air();
    giant_fork_megacrits();
    feathers_add_air_jumps();
    only_items_with_an_effect_are_offered();
    return 0;
}
