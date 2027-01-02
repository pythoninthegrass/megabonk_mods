// Gold, chest prices, item rarity and XP gain, traced to the pinned build.
#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-4f;
}

static Combat game;

static void clear_enemies(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void start(ProgressMap map)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, map, 0);
    clear_enemies();
    // No pot answers a press meant for a chest.
    game.pot_count = 0;
}

static void kill_one(void)
{
    game.enemies[0] = (CombatEnemy){.hp = 1, .kind = COMBAT_ENEMY_NORMAL};
    defeat_slot(&game, 0);
}

static void take_tome(UpgradeId id, UpgradeStat stat, float amount)
{
    const UpgradeOffer offer = {.id = id, .modifiers = {{stat, MODIFY_ADDITION, amount}}, .modifier_count = 1};
    upgrades_apply(&game.upgrades, &offer);
}

static void collect(unsigned xp)
{
    for (unsigned i = 0; i < xp; ++i)
        game.drops[i] = (CombatDrop){.position = game.player, .active = true};
    combat_tick(&game, (CombatInput){0});
}

static unsigned closed_chest(bool free)
{
    for (unsigned i = 0; i < game.chest_count; ++i)
        if (!game.chests[i].opened && game.chests[i].free == free)
            return i;
    assert(!"no such chest");
    return 0;
}

static void stand_at(unsigned chest)
{
    clear_enemies();
    game.player = game.chests[chest].position;
    game.player_height = forest_surface(&game.forest, game.player.x, game.player.z);
}

// Enemy.GetMoney is 1 for every enemy; ChangeGold multiplies it and keeps the fraction.
static void kills_pay_gold(void)
{
    start(PROGRESS_MAP_FOREST);
    assert(game.gold == 0);
    kill_one();
    assert(close_to(game.gold, 1));
    take_tome(UPGRADE_TOME_GOLDEN, STAT_GOLD, 0.12f);
    for (unsigned i = 0; i < 9; ++i)
        kill_one();
    assert(close_to(game.gold, 1 + 9 * 1.12f));
}

// GetChestPrice: round(30 * 1.22^n + 35n), with a further step past 10, 20, 30, 40 and 50.
static void chest_prices_grow(void)
{
    static const struct { unsigned bought; int price; } rows[] = {
        {0, 30}, {1, 72}, {2, 115}, {10, 569}, {11, 952}, {21, 6538}, {31, 28900}, {41, 166087}, {51, 962390},
    };
    for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i)
        assert(loot_chest_price(rows[i].bought, 1) == rows[i].price);
}

// GetItemRarity weights 70/15/6/1.5, and luck divides the lower rarities down.
static void rarity_follows_luck(void)
{
    float weights[ITEM_RARITIES];
    loot_rarity_weights(0, weights);
    assert(close_to(weights[ITEM_COMMON], 70 / 92.5f) && close_to(weights[ITEM_LEGENDARY], 1.5f / 92.5f));
    loot_rarity_weights(1, weights);
    assert(close_to(weights[ITEM_COMMON], 0.624329f) && close_to(weights[ITEM_RARE], 0.203935f));
    assert(close_to(weights[ITEM_EPIC], 0.124348f) && close_to(weights[ITEM_LEGENDARY], 0.047388f));
}

// A fresh save offers only unlocked items that have an effect.
static void items_come_from_the_unlocked_pool(void)
{
    unsigned lamp = ITEM_COUNT;
    for (unsigned item = 0; item < ITEM_COUNT; ++item) {
        assert(strcmp(loot_item(item)->name, "Anvil"));
        if (!strcmp(loot_item(item)->name, "Overpowered Lamp"))
            lamp = item;
    }
    assert(lamp < ITEM_COUNT && loot_item(lamp)->rarity == ITEM_LEGENDARY && loot_item(lamp)->max_amount == 2);
    unsigned held[ITEM_COUNT] = {0}, seen[ITEM_RARITIES] = {0};
    held[lamp] = 2;
    UpgradeRng rng = {123};
    for (unsigned i = 0; i < 20000; ++i) {
        const unsigned item = loot_roll_item(held, &rng, 0);
        assert(item < ITEM_COUNT && item != lamp);
        ++seen[loot_item(item)->rarity];
    }
    assert(seen[ITEM_COMMON] > 14500 && seen[ITEM_COMMON] < 15800);
    assert(seen[ITEM_LEGENDARY] > 200 && seen[ITEM_LEGENDARY] < 450);
}

// SpawnChests places 46 a stage, half again in Graveyard, away from the portal and the start.
static void every_stage_has_chests(void)
{
    start(PROGRESS_MAP_FOREST);
    assert(game.chest_count == 46);
    unsigned free = 0;
    for (unsigned i = 0; i < game.chest_count; ++i) {
        const float x = game.chests[i].position.x - game.spawner.x, z = game.chests[i].position.z - game.spawner.z;
        assert(x * x + z * z > 25 && !game.chests[i].opened);
        free += game.chests[i].free;
    }
    assert(free > 0 && free < 10);
    start(PROGRESS_MAP_DESERT);
    assert(game.chest_count == 46);
    start(PROGRESS_MAP_GRAVEYARD);
    assert(game.chest_count == 0);
    game.player = game.spawner;
    assert(combat_exit(&game) && game.chest_count == 69);
}

static void a_chest_takes_gold_and_offers_an_item(void)
{
    start(PROGRESS_MAP_FOREST);
    const unsigned first = closed_chest(false);
    stand_at(first);
    assert(combat_nearby_chest(&game) == (int)first && combat_chest_price(&game, first) == 30);
    game.gold = 29.9f;
    assert(!combat_interact(&game) && game.phase == COMBAT_PLAY && !game.chests[first].opened);
    game.gold = 40.5f;
    assert(combat_interact(&game));
    assert(game.phase == COMBAT_CHEST && game.chests[first].opened && game.chests_bought == 1);
    assert(close_to(game.gold, 10.5f) && game.offered_item < ITEM_COUNT);
    const unsigned item = game.offered_item, ticks = game.ticks;
    combat_tick(&game, (CombatInput){0});
    assert(game.ticks == ticks);
    assert(combat_take_item(&game) && game.phase == COMBAT_PLAY && game.items[item] == 1);
    assert(!combat_take_item(&game) && combat_nearby_chest(&game) != (int)first);

    const unsigned second = closed_chest(false);
    stand_at(second);
    assert(combat_chest_price(&game, second) == 72);
    game.gold = 72;
    assert(combat_interact(&game));
    const unsigned discarded = game.offered_item, before = game.items[discarded];
    assert(combat_leave_item(&game) && game.phase == COMBAT_PLAY && game.items[discarded] == before);
    assert(game.gold == 0);

    const unsigned gift = closed_chest(true);
    stand_at(gift);
    assert(combat_chest_price(&game, gift) == 0);
    assert(combat_interact(&game) && game.chests_bought == 2);
    assert(combat_take_item(&game));
}

// A chest on another level, such as across a cliff, is out of reach.
static void a_chest_is_out_of_reach_from_below(void)
{
    start(PROGRESS_MAP_FOREST);
    const unsigned chest = closed_chest(false);
    stand_at(chest);
    assert(combat_nearby_chest(&game) == (int)chest);
    game.player_height -= FOREST_TILE_RISE;
    game.gold = 100;
    assert(combat_nearby_chest(&game) < 0 && !combat_interact(&game) && !game.chests[chest].opened);
}

static void items_and_prices_carry_across_a_portal(void)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 1);
    clear_enemies();
    const unsigned chest = closed_chest(false);
    stand_at(chest);
    game.gold = 100;
    assert(combat_interact(&game));
    const unsigned item = game.offered_item;
    assert(combat_take_item(&game));
    game.player = game.spawner;
    assert(combat_interact(&game));
    defeat_slot(&game, find_slot(&game, COMBAT_ENEMY_BOSS));
    while (game.phase == COMBAT_UPGRADE)
        assert(combat_choose(&game, 0));
    const float gold = game.gold;
    game.player = game.spawner;
    assert(combat_exit(&game) && game.stage == 1);
    assert(game.items[item] == 1 && game.chests_bought == 1 && game.gold == gold);
    assert(game.chest_count == 46 && !game.chests[chest].opened);
}

// PlayerXp.AddXp multiplies by the XP gain stat and carries the fraction.
static void xp_gain_scales_what_is_collected(void)
{
    start(PROGRESS_MAP_FOREST);
    take_tome(UPGRADE_TOME_XP, STAT_XP, 0.5f);
    collect(1);
    assert(game.xp == 1);
    collect(1);
    assert(game.xp == 3);
    collect(1);
    assert(game.xp == 4);
}

static void golden_and_xp_tomes_are_offered(void)
{
    start(PROGRESS_MAP_FOREST);
    UpgradeRng rng = {1};
    bool golden = false, xp = false;
    for (unsigned i = 0; i < 500; ++i) {
        UpgradeOffer offers[UPGRADE_OFFERS];
        const unsigned count = upgrades_roll(&game.upgrades, &rng, 0, offers);
        for (unsigned j = 0; j < count; ++j) {
            golden |= offers[j].id == UPGRADE_TOME_GOLDEN;
            xp |= offers[j].id == UPGRADE_TOME_XP;
        }
    }
    assert(golden && xp);
}

int main(void)
{
    kills_pay_gold();
    chest_prices_grow();
    rarity_follows_luck();
    items_come_from_the_unlocked_pool();
    every_stage_has_chests();
    a_chest_takes_gold_and_offers_an_item();
    a_chest_is_out_of_reach_from_below();
    items_and_prices_carry_across_a_portal();
    xp_gain_scales_what_is_collected();
    golden_and_xp_tomes_are_offered();
    return 0;
}
