// Pots, traced to RandomObjectPlacer, InteractablePot, Pickup and AchievementTracker in the pinned build.
#include "combat_internal.h"
#include "quests.h"
#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static Combat game;

static void start(ProgressMap map)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, map, 0);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    game.weapons[0].cooldown = game.weapons[0].interval = 1000000;
}

static void forest_and_desert_place_forty_small_and_fifteen_big(void)
{
    static const ProgressMap MAPS[] = {PROGRESS_MAP_FOREST, PROGRESS_MAP_DESERT};
    for (unsigned m = 0; m < 2; ++m) {
        start(MAPS[m]);
        pots_place(&game);
        unsigned big = 0;
        for (unsigned i = 0; i < game.pot_count; ++i)
            big += game.pots[i].big;
        assert(game.pot_count == 55 && big == 15);
    }
    // Graveyard's own list has only silver pots, which the preview does not have.
    start(PROGRESS_MAP_GRAVEYARD);
    pots_place(&game);
    assert(!game.pot_count);
}

static void pot_at_player(bool big)
{
    game.pots_placed = true;
    game.chest_count = game.altar_count = game.shrine_count = 0;
    game.pot_count = 1;
    game.pots[0] = (CombatPot){.position = game.player, .big = big};
}

// 45% XP, 45% gold and 10% a health drop of 33% of the ceiling; every pot adds luck.
static void breaking_pays_one_of_three_and_adds_luck(void)
{
    unsigned xp = 0, gold = 0, health = 0;
    for (uint32_t seed = 1; seed <= 2000; ++seed) {
        const bool big = seed & 1;
        start(PROGRESS_MAP_FOREST);
        game.pot_rng.state = seed * 2654435761u;
        pot_at_player(big);
        game.max_health = 100;
        game.health = 10;
        const float luck = upgrades_stat(&game.upgrades, game.character, STAT_LUCK);
        const float before_gold = game.gold;
        const int before_xp = game.xp;
        const unsigned level = game.level;
        assert(combat_nearby_pot(&game) == 0 && combat_interact(&game));
        assert(game.pots[0].broken && game.pots_broken == 1);
        const float gained = upgrades_stat(&game.upgrades, game.character, STAT_LUCK) - luck;
        // 0.005 * (stage * 0.5 + 0.5), half as much again when big.
        assert(fabsf(gained - (big ? 0.00375f : 0.0025f)) < 1e-5f);
        if (game.health != 10) {
            assert(game.health == 43);
            ++health;
        } else if (game.gold != before_gold) {
            ++gold;
        } else {
            assert(game.xp != before_xp || game.level != level);
            ++xp;
        }
        // A broken pot is gone.
        assert(combat_nearby_pot(&game) < 0);
    }
    assert(xp > 820 && xp < 980 && gold > 820 && gold < 980 && health > 150 && health < 250);
}

static bool done(ForestProgress *progress, const char *id)
{
    return forest_progress_value(progress, PROGRESS_QUEST, id) & PROGRESS_QUEST_DONE;
}

static void twenty_pots_in_a_run_complete_the_xp_tome_quest(void)
{
    static ForestProgress progress;
    progress = (ForestProgress){0};
    start(PROGRESS_MAP_FOREST);
    for (unsigned i = 1; i <= 20; ++i) {
        pot_at_player(false);
        game.phase = COMBAT_PLAY;
        assert(combat_interact(&game));
        quests_apply(&progress, &game);
        assert(done(&progress, "a_xpTome") == (i == 20));
    }
}

// One kill in 10000 drops the quest object, and using it completes a_luckTome.
static void a_kill_can_drop_the_luck_tome_quest(void)
{
    static ForestProgress progress;
    progress = (ForestProgress){0};
    start(PROGRESS_MAP_FOREST);
    unsigned kills = 0;
    while (!game.luck_drop_active && kills < 200000) {
        game.enemies[0] = (CombatEnemy){.position = {game.player.x + 20, game.player.z}, .hp = 1};
        game.live = 1;
        game.phase = COMBAT_PLAY;
        combat_hit_enemy(&game, 0, 1);
        ++kills;
    }
    assert(game.luck_drop_active && kills > 100);
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_luckTome"));
    game.chest_count = game.altar_count = game.shrine_count = game.pot_count = 0;
    game.player = game.luck_drop;
    game.player_height = forest_surface(&game.forest, game.player.x, game.player.z);
    game.phase = COMBAT_PLAY;
    assert(combat_interact(&game) && !game.luck_drop_active);
    quests_apply(&progress, &game);
    assert(done(&progress, "a_luckTome"));
}

// The quest object is left behind with its stage.
static void a_stage_change_leaves_the_luck_drop_behind(void)
{
    start(PROGRESS_MAP_FOREST);
    game.stage = 0;
    game.pot_count = game.chest_count = game.altar_count = game.shrine_count = 0;
    game.pots_placed = game.chests_placed = game.altars_placed = game.shrines_placed = true;
    game.luck_drop_spawned = game.luck_drop_active = true;
    game.luck_drop = (CombatVec){game.player.x + 30, game.player.z};
    game.boss_defeated = game.portal_open = true;
    game.player = game.spawner;
    assert(combat_exit(&game) && game.stage == 1);
    assert(!game.luck_drop_active);
}

static void the_axe_at_level_ten_completes_the_duration_tome_quest(void)
{
    static ForestProgress progress;
    progress = (ForestProgress){0};
    start(PROGRESS_MAP_FOREST);
    game.upgrades.level[UPGRADE_AXE] = 9;
    game.quest_events |= QUEST_EVENT_BUILD;
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_durationTome"));
    game.upgrades.level[UPGRADE_AXE] = 10;
    game.quest_events |= QUEST_EVENT_BUILD;
    quests_apply(&progress, &game);
    assert(done(&progress, "a_durationTome"));
}

int main(void)
{
    forest_and_desert_place_forty_small_and_fifteen_big();
    breaking_pays_one_of_three_and_adds_luck();
    twenty_pots_in_a_run_complete_the_xp_tome_quest();
    a_kill_can_drop_the_luck_tome_quest();
    a_stage_change_leaves_the_luck_drop_behind();
    the_axe_at_level_ten_completes_the_duration_tome_quest();
    return 0;
}
