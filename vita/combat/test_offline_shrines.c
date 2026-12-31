// Charge shrines, traced to ChargeShrine, RandomObjectSpawner, EncounterUtility, ItemBeacon and ItemWrench in the pinned build.
#include "combat_internal.h"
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

static void start_map(ProgressMap map)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, map, 0);
    clear_enemies();
    game.weapons[0].cooldown = game.weapons[0].interval = 1000000;
}

// One shrine under the player.
static void start(void)
{
    start_map(PROGRESS_MAP_FOREST);
    game.shrine_count = 1;
    game.shrines[0] = (CombatShrine){.position = game.player};
}

static void tick(void)
{
    clear_enemies();
    game.weapons[0].cooldown = game.weapons[0].wait = 1000000;
    combat_tick(&game, (CombatInput){0});
}

static void ticks_of(unsigned count)
{
    for (unsigned i = 0; i < count && game.phase == COMBAT_PLAY; ++i)
        tick();
}

static void grant(unsigned item, unsigned copies)
{
    for (unsigned i = 0; i < copies; ++i)
        combat_grant_item(&game, item);
}

// Ticks until the shrine completes and returns how many it took.
static unsigned charge(void)
{
    unsigned count = 0;
    while (!game.shrines[0].completed && count < 1000) {
        tick();
        ++count;
    }
    return count;
}

static void open_reward(void)
{
    charge();
    ticks_of(COMBAT_HZ);
    assert(game.phase == COMBAT_SHRINE);
}

static void shrines_stand_in_the_stock_number_apart_from_each_other(void)
{
    static const struct { ProgressMap map; unsigned plain, two_beacons; } CASES[] = {
        {PROGRESS_MAP_FOREST, 15, 19}, {PROGRESS_MAP_DESERT, 15, 19},
        // RoundToInt takes 22.5 to 22 and 28.5 to 28.
        {PROGRESS_MAP_GRAVEYARD, 22, 28},
    };
    for (unsigned c = 0; c < sizeof CASES / sizeof *CASES; ++c) {
        start_map(CASES[c].map);
        // Graveyard starts in its crypt; the map outside is placed on leaving it.
        if (CASES[c].map == PROGRESS_MAP_GRAVEYARD) {
            game.player = game.spawner;
            assert(combat_exit(&game));
        }
        assert(game.shrine_count == CASES[c].plain);
        for (unsigned i = 0; i < game.shrine_count; ++i)
            for (unsigned j = 0; j < i; ++j)
                assert(hypotf(game.shrines[i].position.x - game.shrines[j].position.x,
                              game.shrines[i].position.z - game.shrines[j].position.z) >=
                       10 / COMBAT_PC_UNITS_PER_WORLD_UNIT);
        grant(ITEM_Beacon, 2);
        game.shrine_count = 0;
        game.shrines_placed = false;
        combat_place_shrines(&game);
        assert(game.shrine_count == CASES[c].two_beacons);
    }
}

static void charging_takes_five_seconds_in_a_twelve_and_a_half_unit_zone(void)
{
    start();
    game.shrines[0].position.x = game.player.x + 13 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    ticks_of(10);
    assert(game.shrines[0].progress == 0);
    game.shrines[0].position.x = game.player.x + 12 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    const unsigned taken = charge();
    assert(taken >= 5 * COMBAT_HZ && taken <= 5 * COMBAT_HZ + 1);
    assert(game.phase == COMBAT_PLAY);
    ticks_of(COMBAT_HZ / 2 - 2);
    assert(game.phase == COMBAT_PLAY);
    ticks_of(3);
    assert(game.phase == COMBAT_SHRINE && game.offer_count == 3);
}

static void a_left_shrine_drains_four_times_as_fast(void)
{
    start();
    ticks_of(100);
    assert(close_to(game.shrines[0].progress, 100.0f / (5 * COMBAT_HZ)));
    game.shrines[0].position.x += 20;
    ticks_of(10);
    assert(close_to(game.shrines[0].progress, 60.0f / (5 * COMBAT_HZ)));
    ticks_of(20);
    assert(game.shrines[0].progress == 0 && !game.shrines[0].completed);
}

static void wrenches_shorten_the_charge_down_to_a_fifth_of_a_second(void)
{
    start();
    grant(ITEM_Wrench, 5);
    unsigned taken = charge();
    assert(taken >= 4 * COMBAT_HZ && taken <= 4 * COMBAT_HZ + 1);
    start();
    grant(ITEM_Wrench, 30);
    taken = charge();
    assert(taken >= COMBAT_HZ / 5 && taken <= COMBAT_HZ / 5 + 1);
}

// GetRandomStatValue and the upgradable shrine stats the preview has a system for.
static const struct { UpgradeStat stat; UpgradeModify type; float value; } POOL[] = {
    {STAT_MAX_HEALTH, MODIFY_FLAT, 15}, {STAT_HEALTH_REGEN, MODIFY_FLAT, 20}, {STAT_SHIELD, MODIFY_FLAT, 5},
    {STAT_THORNS, MODIFY_FLAT, 5}, {STAT_ARMOR, MODIFY_FLAT, 0.05f}, {STAT_EVASION, MODIFY_FLAT, 0.05f},
    {STAT_SIZE, MODIFY_ADDITION, 0.08f}, {STAT_DURATION, MODIFY_ADDITION, 0.08f},
    {STAT_PROJECTILE_SPEED, MODIFY_ADDITION, 0.1f}, {STAT_DAMAGE, MODIFY_ADDITION, 0.12f},
    {STAT_ATTACK_SPEED, MODIFY_ADDITION, 0.06f}, {STAT_PROJECTILES, MODIFY_FLAT, 1},
    {STAT_LIFESTEAL, MODIFY_FLAT, 0.06f}, {STAT_CRIT_CHANCE, MODIFY_FLAT, 0.05f},
    {STAT_CRIT_DAMAGE, MODIFY_ADDITION, 0.1f}, {STAT_KNOCKBACK, MODIFY_ADDITION, 0.1f},
    {STAT_MOVE_SPEED, MODIFY_ADDITION, 0.08f}, {STAT_JUMP_HEIGHT, MODIFY_ADDITION, 0.1f},
    {STAT_PICKUP_RANGE, MODIFY_ADDITION, 0.2f}, {STAT_LUCK, MODIFY_FLAT, 0.05f},
    {STAT_GOLD, MODIFY_ADDITION, 0.075f}, {STAT_XP, MODIFY_ADDITION, 0.075f}, {STAT_EXTRA_JUMPS, MODIFY_FLAT, 1},
};
enum { POOL_SIZE = sizeof POOL / sizeof *POOL };

static unsigned pool_index(UpgradeStat stat)
{
    unsigned i = 0;
    while (i < POOL_SIZE && POOL[i].stat != stat)
        ++i;
    assert(i < POOL_SIZE);
    return i;
}

static void roll_again(bool golden)
{
    game.phase = COMBAT_PLAY;
    game.shrines[0] = (CombatShrine){.position = game.player, .golden = golden};
    open_reward();
}

static void rewards_are_three_different_stats_scaled_by_their_rarity(void)
{
    static const float MULTIPLIER[] = {0, 1, 1.2f, 1.4f, 1.6f, 2};
    bool seen[POOL_SIZE] = {0};
    unsigned rarities[RARITY_COUNT] = {0};
    start();
    for (unsigned roll = 0; roll < 200; ++roll) {
        roll_again(false);
        for (unsigned i = 0; i < 3; ++i) {
            const CombatShrineOffer *offer = &game.shrine_offers[i];
            const unsigned row = pool_index(offer->stat);
            seen[row] = true;
            ++rarities[offer->rarity];
            assert(offer->type == POOL[row].type);
            assert(close_to(offer->value, POOL[row].value * MULTIPLIER[offer->rarity]));
            for (unsigned j = 0; j < i; ++j)
                assert(game.shrine_offers[j].stat != offer->stat);
        }
    }
    for (unsigned i = 0; i < POOL_SIZE; ++i)
        assert(seen[i]);
    assert(rarities[RARITY_COMMON] > rarities[RARITY_UNCOMMON] && !rarities[RARITY_NEW]);
}

static void a_golden_shrine_offers_only_legendary(void)
{
    start();
    for (unsigned roll = 0; roll < 20; ++roll) {
        roll_again(true);
        for (unsigned i = 0; i < 3; ++i) {
            const CombatShrineOffer *offer = &game.shrine_offers[i];
            assert(offer->rarity == RARITY_LEGENDARY);
            assert(close_to(offer->value, 2 * POOL[pool_index(offer->stat)].value));
        }
    }
}

static void wrenches_raise_every_offer(void)
{
    start();
    grant(ITEM_Wrench, 4);
    roll_again(true);
    for (unsigned i = 0; i < 3; ++i)
        assert(close_to(game.shrine_offers[i].value, 2.6f * POOL[pool_index(game.shrine_offers[i].stat)].value));
}

static void a_chosen_reward_stays(void)
{
    start();
    for (unsigned roll = 0; roll < 30; ++roll) {
        roll_again(false);
        const CombatShrineOffer offer = game.shrine_offers[1];
        const float flat = game.upgrades.shrine_flat[offer.stat], addition = game.upgrades.shrine_addition[offer.stat];
        const float before = upgrades_stat_raw(&game.upgrades, game.character, offer.stat);
        const unsigned level = game.level, health = game.max_health;
        assert(!combat_choose(&game, 3));
        assert(combat_choose(&game, 1) && game.phase == COMBAT_PLAY && game.level == level);
        if (offer.type == MODIFY_FLAT)
            assert(close_to(game.upgrades.shrine_flat[offer.stat], flat + offer.value));
        else
            assert(close_to(game.upgrades.shrine_addition[offer.stat], addition + offer.value));
        // A stat with no base has nothing for an addition to raise.
        if (before > 0 || offer.type == MODIFY_FLAT)
            assert(upgrades_stat_raw(&game.upgrades, game.character, offer.stat) > before);
        if (offer.stat == STAT_MAX_HEALTH)
            assert(game.max_health > health);
    }
}

static void a_completed_shrine_pays_once(void)
{
    start();
    open_reward();
    assert(combat_choose(&game, 0));
    ticks_of(20 * COMBAT_HZ);
    assert(game.phase == COMBAT_PLAY && game.shrines[0].completed);
}

static void a_beacon_shrine_heals_those_near_it(void)
{
    start();
    grant(ITEM_Beacon, 2);
    open_reward();
    assert(combat_choose(&game, 0));
    game.health_regen = 0;
    game.max_health = 200;
    game.health = 100;
    // Two Beacons heal 5% of 200 twice a second within 12 PC units.
    game.shrines[0].position.x = game.player.x + 11 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    ticks_of(2 * COMBAT_HZ);
    assert(game.health == 140);
    game.health = 100;
    game.shrines[0].position.x = game.player.x + 13 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    ticks_of(2 * COMBAT_HZ);
    assert(game.health == 100);
}

static void a_shrine_completed_without_a_beacon_never_heals(void)
{
    start();
    open_reward();
    assert(combat_choose(&game, 0));
    grant(ITEM_Beacon, 1);
    game.health_regen = 0;
    game.health = 1;
    ticks_of(2 * COMBAT_HZ);
    assert(game.health == 1);
}

static void a_reward_reads_as_the_stat_it_raises(void)
{
    static const struct { UpgradeModifier reward; const char *text; } CASES[] = {
        {{STAT_MAX_HEALTH, MODIFY_FLAT, 15}, "+15 Max Health"}, {{STAT_ARMOR, MODIFY_FLAT, 0.05f}, "+5% Armor"},
        {{STAT_LIFESTEAL, MODIFY_FLAT, 0.06f}, "+6% Lifesteal"}, {{STAT_LUCK, MODIFY_FLAT, 0.1f}, "+10% Luck"},
        {{STAT_DAMAGE, MODIFY_ADDITION, 0.12f}, "+12% Damage"}, {{STAT_EXTRA_JUMPS, MODIFY_FLAT, 1}, "+1 Extra Jumps"},
        {{STAT_JUMP_HEIGHT, MODIFY_ADDITION, 0.1f}, "+10% Jump Height"},
    };
    for (unsigned i = 0; i < sizeof CASES / sizeof *CASES; ++i) {
        char text[64];
        upgrades_describe_reward(&CASES[i].reward, text, sizeof text);
        assert(!strcmp(text, CASES[i].text));
    }
    for (unsigned i = 0; i < POOL_SIZE; ++i) {
        char text[64];
        upgrades_describe_reward(&(UpgradeModifier){POOL[i].stat, POOL[i].type, POOL[i].value}, text, sizeof text);
        assert(!strstr(text, "Stat"));
    }
}

int main(void)
{
    a_reward_reads_as_the_stat_it_raises();
    shrines_stand_in_the_stock_number_apart_from_each_other();
    charging_takes_five_seconds_in_a_twelve_and_a_half_unit_zone();
    a_left_shrine_drains_four_times_as_fast();
    wrenches_shorten_the_charge_down_to_a_fifth_of_a_second();
    rewards_are_three_different_stats_scaled_by_their_rarity();
    a_golden_shrine_offers_only_legendary();
    wrenches_raise_every_offer();
    a_chosen_reward_stays();
    a_completed_shrine_pays_once();
    a_beacon_shrine_heals_those_near_it();
    a_shrine_completed_without_a_beacon_never_heals();
}
