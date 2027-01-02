#include "combat.h"
#include "combat_internal.h"

#include <assert.h>
#include <string.h>

// Leaves the run on a level-up menu paid for by the XP it was handed.
static void open_menu(Combat *game)
{
    assert(game->phase == COMBAT_PLAY);
    game->xp = (int)combat_xp_to_next(game);
    combat_collect_all_xp(game);
}

static void start(Combat *game, uint32_t seed)
{
    combat_start_slice(game, seed, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
}

static bool same_offers(const Combat *a, const Combat *b)
{
    if (a->offer_count != b->offer_count)
        return false;
    for (unsigned i = 0; i < a->offer_count; ++i) {
        const UpgradeOffer *x = &a->offers[i], *y = &b->offers[i];
        if (x->id != y->id || x->rarity != y->rarity || x->modifier_count != y->modifier_count)
            return false;
        for (unsigned m = 0; m < x->modifier_count; ++m)
            if (x->modifiers[m].stat != y->modifiers[m].stat || x->modifiers[m].value != y->modifiers[m].value)
                return false;
    }
    return true;
}

static bool offers_id(const Combat *game, UpgradeId id)
{
    for (unsigned i = 0; i < game->offer_count; ++i)
        if (game->offers[i].id == id)
            return true;
    return false;
}

static unsigned unowned_offer(const Combat *game)
{
    for (unsigned i = 0; i < game->offer_count; ++i)
        if (!game->upgrades.level[game->offers[i].id])
            return i;
    return game->offer_count;
}

// GetShopToolPrice: the first use is free, then 5 * 2^(n - 1) + 15 * (n - 1).
static void each_action_is_priced_by_its_own_uses(void)
{
    static const int price[] = {0, 5, 25, 50, 85, 140, 235};
    Combat game = {0};
    start(&game, 1);
    for (unsigned action = 0; action < LEVELUP_ACTIONS; ++action)
        for (unsigned used = 0; used < sizeof price / sizeof *price; ++used) {
            game.actions_used[action] = used;
            assert(combat_action_price(&game, (LevelupAction)action) == price[used]);
        }
}

static void reroll_spends_a_charge_and_the_next_one_costs_gold(void)
{
    Combat game = {0};
    start(&game, 7);
    game.refreshes = 2;
    game.gold = 4;
    open_menu(&game);
    const unsigned level = game.level;
    const int xp = game.xp;
    assert(combat_action_ready(&game, ACTION_REROLL));
    assert(combat_reroll(&game));
    assert(game.phase == COMBAT_UPGRADE && game.offer_count == UPGRADE_OFFERS);
    assert(game.refreshes == 1 && game.actions_used[ACTION_REROLL] == 1 && game.gold == 4);
    assert(game.level == level && game.xp == xp);

    // The second reroll costs 5 gold.
    const Combat before = game;
    assert(!combat_action_ready(&game, ACTION_REROLL) && !combat_reroll(&game));
    assert(game.refreshes == 1 && game.gold == 4 && same_offers(&game, &before) && game.rng.state == before.rng.state);
    game.gold = 5.5f;
    assert(combat_reroll(&game));
    assert(game.refreshes == 0 && game.actions_used[ACTION_REROLL] == 2 && game.gold == 0.5f);

    game.gold = 1000;
    assert(!combat_action_ready(&game, ACTION_REROLL) && !combat_reroll(&game));
    assert(game.gold == 1000 && game.refreshes == 0);
    assert(combat_action_shown(&game, ACTION_REROLL));
    // The other actions keep their own counts and prices.
    assert(!combat_action_shown(&game, ACTION_SKIP) && !combat_action_shown(&game, ACTION_BANISH));
    assert(combat_action_price(&game, ACTION_SKIP) == 0);
}

static void rerolls_repeat_under_the_same_seed(void)
{
    Combat first = {0}, second = {0};
    Combat *games[] = {&first, &second};
    for (unsigned i = 0; i < 2; ++i) {
        start(games[i], 495261);
        games[i]->refreshes = 6;
        games[i]->gold = 1000;
        open_menu(games[i]);
    }
    assert(same_offers(&first, &second));
    bool changed = false;
    for (unsigned i = 0; i < 6; ++i) {
        const Combat before = first;
        assert(combat_reroll(&first) && combat_reroll(&second));
        assert(same_offers(&first, &second));
        changed |= !same_offers(&first, &before);
    }
    assert(changed);
}

// GetRandomUpgrades draws from the whole pool again, so old offers can come back.
static void reroll_may_repeat_the_old_offers(void)
{
    Combat game = {0};
    start(&game, 3);
    game.upgrades.tome_slots = 0;
    game.upgrades.weapon_slots = 1;
    game.refreshes = 1;
    open_menu(&game);
    assert(game.offer_count == 1 && game.offers[0].id == UPGRADE_SWORD);
    assert(combat_reroll(&game));
    assert(game.offer_count == 1 && game.offers[0].id == UPGRADE_SWORD);
}

static void skip_passes_the_level_up_without_an_upgrade(void)
{
    Combat game = {0};
    start(&game, 11);
    game.skips = 2;
    game.gold = 5;
    open_menu(&game);
    const UpgradeState before = game.upgrades;
    const unsigned level = game.level;
    assert(combat_skip(&game));
    assert(game.phase == COMBAT_PLAY && game.level == level + 1 && game.xp == 0);
    assert(game.skips == 1 && game.actions_used[ACTION_SKIP] == 1 && game.gold == 5);
    assert(!memcmp(game.upgrades.level, before.level, sizeof before.level));

    open_menu(&game);
    assert(combat_skip(&game) && game.skips == 0 && game.gold == 0);
    open_menu(&game);
    game.gold = 100;
    assert(!combat_action_ready(&game, ACTION_SKIP) && !combat_skip(&game));
    assert(game.phase == COMBAT_UPGRADE && game.gold == 100 && game.skips == 0);
}

static void surplus_xp_opens_the_next_menu_after_a_skip(void)
{
    Combat game = {0};
    start(&game, 11);
    game.skips = 1;
    game.xp = (int)combat_xp_table(2);
    combat_collect_all_xp(&game);
    assert(combat_skip(&game));
    assert(game.phase == COMBAT_UPGRADE && game.level == 2);
}

static void banish_takes_an_unowned_upgrade_out_of_the_run(void)
{
    Combat game = {0};
    start(&game, 5);
    game.banishes = 2;
    game.refreshes = 6;
    game.gold = 10000;
    open_menu(&game);
    const unsigned choice = unowned_offer(&game);
    assert(choice < game.offer_count);
    const UpgradeId banished = game.offers[choice].id;
    const unsigned level = game.level;
    assert(combat_banish(&game, choice));
    assert(game.phase == COMBAT_PLAY && game.level == level + 1 && game.xp == 0);
    assert(game.banishes == 1 && game.actions_used[ACTION_BANISH] == 1 && game.gold == 10000);
    assert(!game.upgrades.level[banished]);

    for (unsigned menu = 0; menu < 200; ++menu) {
        open_menu(&game);
        assert(!offers_id(&game, banished));
        if (game.refreshes) {
            assert(combat_reroll(&game));
            assert(!offers_id(&game, banished));
        }
        assert(combat_choose(&game, 0));
    }
    assert(!game.upgrades.level[banished]);

    // The next run starts with the whole pool.
    start(&game, 5);
    assert(!game.upgrades.locked && !game.banishes && !game.actions_used[ACTION_BANISH]);
    bool returned = false;
    for (unsigned menu = 0; menu < 200 && !returned; ++menu) {
        open_menu(&game);
        returned = offers_id(&game, banished);
        assert(combat_choose(&game, 0));
    }
    assert(returned);
}

static void owned_upgrades_cannot_be_banished(void)
{
    Combat game = {0};
    start(&game, 3);
    game.upgrades.tome_slots = 0;
    game.upgrades.weapon_slots = 1;
    game.banishes = 1;
    open_menu(&game);
    assert(game.offers[0].id == UPGRADE_SWORD);
    assert(!combat_banish(&game, 0));
    assert(game.phase == COMBAT_UPGRADE && game.banishes == 1 && !game.upgrades.locked && game.level == 1);
    assert(!combat_banish(&game, game.offer_count));
}

static void banish_needs_a_charge_and_the_price(void)
{
    Combat game = {0};
    start(&game, 5);
    open_menu(&game);
    assert(!combat_action_ready(&game, ACTION_BANISH) && !combat_banish(&game, unowned_offer(&game)));
    game.banishes = 1;
    game.actions_used[ACTION_BANISH] = 1;
    game.gold = 4;
    assert(!combat_action_ready(&game, ACTION_BANISH) && !combat_banish(&game, unowned_offer(&game)));
    assert(game.phase == COMBAT_UPGRADE && game.banishes == 1 && game.gold == 4 && !game.upgrades.locked);
}

// A maxed starting weapon leaves only unowned upgrades, which banishing can use up.
static void an_emptied_pool_levels_without_a_menu(void)
{
    Combat game = {0};
    start(&game, 9);
    game.upgrades.level[UPGRADE_SWORD] = UPGRADE_WEAPON_MAX_LEVEL;
    game.banishes = UPGRADE_COUNT;
    game.gold = 1e9f;
    unsigned smallest = UPGRADE_OFFERS;
    for (unsigned menu = 0; menu < UPGRADE_COUNT; ++menu) {
        open_menu(&game);
        if (game.phase != COMBAT_UPGRADE)
            break;
        assert(game.offer_count >= 1 && game.offer_count <= UPGRADE_OFFERS);
        if (game.offer_count < smallest)
            smallest = game.offer_count;
        // The price doubles past any purse with this many tomes.
        game.actions_used[ACTION_BANISH] = 0;
        assert(combat_banish(&game, 0));
    }
    assert(smallest == 1);
    assert(game.phase == COMBAT_PLAY);

    const unsigned level = game.level;
    game.xp = (int)(combat_xp_table(level + 2) - combat_xp_table(level - 1));
    combat_collect_all_xp(&game);
    assert(game.phase == COMBAT_PLAY && game.level == level + 3 && game.xp == 0);
    assert(game.upgrades.pc_level == level + 2);
}

static void actions_only_work_on_the_level_up_menu(void)
{
    static const CombatPhase phases[] = {COMBAT_PLAY, COMBAT_CHEST, COMBAT_SHRINE, COMBAT_DEFEAT};
    Combat game = {0};
    start(&game, 1);
    game.refreshes = game.skips = game.banishes = 1;
    open_menu(&game);
    for (unsigned i = 0; i < sizeof phases / sizeof *phases; ++i) {
        game.phase = phases[i];
        assert(!combat_reroll(&game) && !combat_skip(&game) && !combat_banish(&game, 0));
        for (unsigned action = 0; action < LEVELUP_ACTIONS; ++action)
            assert(!combat_action_ready(&game, (LevelupAction)action));
    }
    assert(game.refreshes == 1 && game.skips == 1 && game.banishes == 1);
}

int main(void)
{
    each_action_is_priced_by_its_own_uses();
    reroll_spends_a_charge_and_the_next_one_costs_gold();
    rerolls_repeat_under_the_same_seed();
    reroll_may_repeat_the_old_offers();
    skip_passes_the_level_up_without_an_upgrade();
    surplus_xp_opens_the_next_menu_after_a_skip();
    banish_takes_an_unowned_upgrade_out_of_the_run();
    owned_upgrades_cannot_be_banished();
    banish_needs_a_charge_and_the_price();
    an_emptied_pool_levels_without_a_menu();
    actions_only_work_on_the_level_up_menu();
    return 0;
}
