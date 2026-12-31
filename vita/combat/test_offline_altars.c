// The pressed shrines, traced to SpawnInteractables, InteractableShrine*, EncounterUtility and SpawnStageBoss in the pinned build.
#include "combat_internal.h"
#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static Combat game;

static void clear_enemies(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void tick(void)
{
    clear_enemies();
    game.weapons[0].cooldown = game.weapons[0].wait = 1000000;
    combat_tick(&game, (CombatInput){0});
}

// The pressed shrines are placed on the first tick outdoors, so the caller can say how many runs came before.
static void start_map(ProgressMap map, unsigned past_runs, uint32_t seed)
{
    combat_start_slice(&game, seed, &COMBAT_SIR_OOFIE, map, 0);
    game.past_runs = past_runs;
    game.weapons[0].cooldown = game.weapons[0].interval = 1000000;
    if (map == PROGRESS_MAP_GRAVEYARD) {
        game.player = game.spawner;
        assert(combat_exit(&game));
    }
    tick();
}

// One shrine of a kind under the player.
static void start(AltarKind kind)
{
    start_map(PROGRESS_MAP_FOREST, 0, 495261);
    game.chest_count = game.shrine_count = 0;
    game.altar_count = 1;
    game.altars[0] = (CombatAltar){.position = game.player, .kind = kind};
}

static void the_spawner_draws_evenly_from_the_maps_prefabs(void)
{
    // 14 draws a map, twice on Graveyard; Challenge, Shady Guy and, under three runs, Cursed place nothing here.
    static const struct { ProgressMap map; unsigned runs, draws, prefabs; bool kind[ALTAR_KINDS]; } CASES[] = {
        {PROGRESS_MAP_FOREST, 2, 14, 4, {[ALTAR_MAGNET] = true, [ALTAR_MOAI] = true}},
        {PROGRESS_MAP_FOREST, 3, 14, 5, {[ALTAR_MAGNET] = true, [ALTAR_MOAI] = true, [ALTAR_CURSED] = true}},
        {PROGRESS_MAP_DESERT, 3, 14, 5, {[ALTAR_MAGNET] = true, [ALTAR_MOAI] = true, [ALTAR_CURSED] = true}},
        // Graveyard's own boss room is not the spawner the curse feeds.
        {PROGRESS_MAP_GRAVEYARD, 3, 28, 6, {[ALTAR_MAGNET] = true, [ALTAR_MOAI] = true, [ALTAR_BALANCE] = true}},
    };
    for (unsigned c = 0; c < sizeof CASES / sizeof *CASES; ++c) {
        unsigned total[ALTAR_KINDS] = {0};
        enum { SEEDS = 40 };
        for (uint32_t seed = 1; seed <= SEEDS; ++seed) {
            start_map(CASES[c].map, CASES[c].runs, seed);
            assert(game.altar_count <= CASES[c].draws);
            for (unsigned i = 0; i < game.altar_count; ++i)
                ++total[game.altars[i].kind];
        }
        const float each = (float)SEEDS * CASES[c].draws / CASES[c].prefabs;
        for (unsigned kind = 0; kind < ALTAR_KINDS; ++kind) {
            if (CASES[c].kind[kind])
                assert(total[kind] > 0.75f * each && total[kind] < 1.25f * each);
            else
                assert(!total[kind]);
        }
    }
}

static void a_magnet_shrine_takes_every_drop_once(void)
{
    start(ALTAR_MAGNET);
    game.drops[0] = (CombatDrop){.position = {game.player.x + 30, game.player.z}, .active = true};
    const int xp = game.xp;
    assert(combat_interact(&game) && game.altars[0].used);
    assert(game.xp > xp && !game.drops[0].active);
    assert(combat_nearby_altar(&game) < 0 && !combat_interact(&game));
}

static void a_shrine_out_of_reach_stays(void)
{
    start(ALTAR_MAGNET);
    game.altars[0].position.x += 3;
    assert(combat_nearby_altar(&game) < 0);
}

static void a_moai_offers_two_different_items_and_gives_the_chosen_one(void)
{
    start(ALTAR_MOAI);
    unsigned common = 0;
    for (unsigned roll = 0; roll < 200; ++roll) {
        game.phase = COMBAT_PLAY;
        game.altars[0].used = false;
        assert(combat_interact(&game));
        assert(game.phase == COMBAT_SHRINE && game.reward == REWARD_MOAI && game.offer_count == 2);
        assert(game.shrine_offers[0].item != game.shrine_offers[1].item);
        common += loot_item(game.shrine_offers[0].item)->rarity == ITEM_COMMON;
    }
    assert(common > 100);
    const unsigned item = game.shrine_offers[1].item, held = game.items[item];
    assert(!combat_choose(&game, 2));
    assert(combat_choose(&game, 1) && game.phase == COMBAT_PLAY && game.items[item] == held + 1);
}

// The charge shrine's stats, which leaves out the two with a whole-number step.
static bool in_balance_pool(UpgradeStat stat)
{
    static const UpgradeStat POOL[] = {
        STAT_MAX_HEALTH, STAT_HEALTH_REGEN, STAT_SHIELD, STAT_THORNS, STAT_ARMOR, STAT_EVASION, STAT_SIZE,
        STAT_DURATION, STAT_PROJECTILE_SPEED, STAT_DAMAGE, STAT_ATTACK_SPEED, STAT_LIFESTEAL, STAT_CRIT_CHANCE,
        STAT_CRIT_DAMAGE, STAT_KNOCKBACK, STAT_MOVE_SPEED, STAT_JUMP_HEIGHT, STAT_PICKUP_RANGE, STAT_LUCK,
        STAT_GOLD, STAT_XP,
    };
    for (unsigned i = 0; i < sizeof POOL / sizeof *POOL; ++i)
        if (POOL[i] == stat)
            return true;
    return false;
}

static void a_balance_shrine_offers_two_trades_between_four_stats(void)
{
    start(ALTAR_BALANCE);
    for (unsigned roll = 0; roll < 200; ++roll) {
        game.phase = COMBAT_PLAY;
        game.altars[0].used = false;
        assert(combat_interact(&game));
        assert(game.phase == COMBAT_SHRINE && game.reward == REWARD_BALANCE && game.offer_count == 2);
        const UpgradeStat drawn[] = {game.shrine_offers[0].stat, game.shrine_offers[0].lowered,
                                     game.shrine_offers[1].stat, game.shrine_offers[1].lowered};
        for (unsigned i = 0; i < 4; ++i) {
            assert(in_balance_pool(drawn[i]));
            for (unsigned j = 0; j < i; ++j)
                assert(drawn[i] != drawn[j]);
        }
    }
}

static void a_trade_doubles_one_stat_and_halves_another(void)
{
    start(ALTAR_BALANCE);
    assert(combat_interact(&game));
    game.shrine_offers[0] = (CombatShrineOffer){.stat = STAT_DAMAGE, .lowered = STAT_MAX_HEALTH};
    const float damage = upgrades_stat_raw(&game.upgrades, game.character, STAT_DAMAGE);
    const unsigned health = game.max_health;
    assert(combat_choose(&game, 0) && game.phase == COMBAT_PLAY);
    assert(fabsf(upgrades_stat_raw(&game.upgrades, game.character, STAT_DAMAGE) - 2 * damage) < 1e-4f);
    assert(game.max_health == health / 2 && game.health <= game.max_health);
}

static unsigned bosses(void)
{
    unsigned count = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        count += game.enemies[i].hp && game.enemies[i].kind == COMBAT_ENEMY_BOSS;
    return count;
}

static void each_curse_adds_a_boss_and_all_must_fall(void)
{
    start(ALTAR_CURSED);
    for (unsigned i = 0; i < 2; ++i) {
        game.altars[0].used = false;
        assert(combat_interact(&game));
    }
    assert(game.boss_curses == 2);
    clear_enemies();
    game.player = game.spawner;
    assert(combat_interact(&game));
    assert(bosses() == 3);
    for (unsigned left = 3; left; --left) {
        assert(!game.boss_defeated && !game.portal_open);
        const unsigned slot = find_slot(&game, COMBAT_ENEMY_BOSS);
        combat_hit_enemy(&game, slot, 1000000);
        assert(bosses() == left - 1);
    }
    assert(game.boss_defeated);
}

int main(void)
{
    the_spawner_draws_evenly_from_the_maps_prefabs();
    a_magnet_shrine_takes_every_drop_once();
    a_shrine_out_of_reach_stays();
    a_moai_offers_two_different_items_and_gives_the_chosen_one();
    a_balance_shrine_offers_two_trades_between_four_stats();
    a_trade_doubles_one_stat_and_halves_another();
    each_curse_adds_a_boss_and_all_must_fall();
}
