#include "quests.h"
#include "content_data.h"
#include "test_offline_util.h"

#include <stdio.h>
#include <string.h>

static ForestProgress progress, loaded;
static Combat game;

static bool done(const ForestProgress *p, const char *quest)
{
    return forest_progress_value(p, PROGRESS_QUEST, quest) & PROGRESS_QUEST_DONE;
}

static void start(const CombatCharacter *character, ProgressMap map, unsigned tier)
{
    memset(&progress, 0, sizeof progress);
    memset(&game, 0, sizeof game);
    combat_start_slice(&game, 495261, character, map, tier);
}

static void kill_boss(void)
{
    game.player = game.spawner;
    assert(combat_interact(&game));
    defeat_slot(&game, find_slot(&game, COMBAT_ENEMY_BOSS));
    assert(game.boss_defeated);
    game.phase = COMBAT_PLAY;
}

static void enter_portal(void)
{
    game.player = game.spawner;
    assert(combat_exit(&game));
}

static void a_clank_completes_on_the_forest_stage_one_boss(void)
{
    for (unsigned tier = 0; tier < 3; ++tier) {
        start(&COMBAT_FOX, PROGRESS_MAP_FOREST, tier);
        assert(!quests_apply(&progress, &game) && !done(&progress, "a_clank"));
        kill_boss();
        assert(quests_apply(&progress, &game) && done(&progress, "a_clank"));
        assert(progress.unlocks & UNLOCK_CL4NK_QUEST);
        assert(!game.quest_events && !quests_apply(&progress, &game));
    }
}

static void a_clank_ignores_other_maps_and_later_stages(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 0);
    kill_boss();
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_clank"));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 1);
    kill_boss();
    game.quest_events = 0;
    enter_portal();
    quests_apply(&progress, &game);
    kill_boss();
    quests_apply(&progress, &game);
    assert(game.stage == 1 && !done(&progress, "a_clank"));
}

static void a_desert_completes_when_cl4nk_enters_forest_stage_two_on_any_tier(void)
{
    for (unsigned tier = 1; tier < 3; ++tier) {
        start(&COMBAT_CL4NK, PROGRESS_MAP_FOREST, tier);
        kill_boss();
        quests_apply(&progress, &game);
        assert(!done(&progress, "a_desert"));
        enter_portal();
        assert(quests_apply(&progress, &game) && done(&progress, "a_desert"));
        assert(forest_progress_slice_unlocked(&progress, PROGRESS_MAP_DESERT, 0));
    }
}

static void a_desert_needs_cl4nk_the_forest_and_the_second_stage(void)
{
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 1);
    kill_boss();
    enter_portal();
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_desert"));

    start(&COMBAT_CL4NK, PROGRESS_MAP_DESERT, 1);
    kill_boss();
    enter_portal();
    quests_apply(&progress, &game);
    assert(game.stage == 1 && !done(&progress, "a_desert"));

    start(&COMBAT_CL4NK, PROGRESS_MAP_FOREST, 2);
    kill_boss();
    enter_portal();
    game.quest_events = 0;
    kill_boss();
    enter_portal();
    quests_apply(&progress, &game);
    assert(game.stage == 2 && !done(&progress, "a_desert"));
}

static const CombatEnemyKind CHAIN[] = {COMBAT_ENEMY_GHOST, COMBAT_ENEMY_GREATER_GHOST, COMBAT_ENEMY_GHOST_PURPLE,
                                        COMBAT_ENEMY_GHOST_RED, COMBAT_ENEMY_SKELETON_KING};

static void run_grave_chain(unsigned steps)
{
    for (unsigned step = 0; step < steps; ++step) {
        game.player = combat_encounter_position(&game, step);
        assert(combat_interact(&game));
        defeat_slot(&game, find_slot(&game, CHAIN[step]));
        game.phase = COMBAT_PLAY;
    }
}

static void a_graveyard_completes_on_the_desert_tier_two_grave_boss(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
    run_grave_chain(COMBAT_GRAVE_STEPS - 1);
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_graveyard"));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
    run_grave_chain(COMBAT_GRAVE_STEPS);
    assert(quests_apply(&progress, &game) && done(&progress, "a_graveyard"));
    assert(forest_progress_slice_unlocked(&progress, PROGRESS_MAP_GRAVEYARD, 0));
}

static void a_graveyard_ignores_the_stage_boss(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 1);
    kill_boss();
    quests_apply(&progress, &game);
    assert(!done(&progress, "a_graveyard"));
}

static unsigned target(const char *quest)
{
    for (unsigned i = 0; i < CONTENT_QUESTS_COUNT; ++i)
        if (!strcmp(CONTENT_QUESTS[i].id, quest))
            return (unsigned)CONTENT_QUESTS[i].target;
    assert(!"quest is not in the catalog");
    return 0;
}

static bool applied(const char *quest)
{
    quests_apply(&progress, &game);
    return done(&progress, quest);
}

static void clear_enemies(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void boss_quests_follow_the_map_and_stage(void)
{
    static const struct {
        const char *quest;
        ProgressMap map;
        unsigned stage;
    } rows[] = {
        {"a_robinette", PROGRESS_MAP_FOREST, 1},
        {"a_chadwell", PROGRESS_MAP_FOREST, 2},
        {"a_ninja", PROGRESS_MAP_DESERT, 0},
        {"a_vlad", PROGRESS_MAP_DESERT, 1},
    };
    for (unsigned r = 0; r < sizeof rows / sizeof *rows; ++r)
        for (unsigned map = PROGRESS_MAP_FOREST; map <= PROGRESS_MAP_DESERT; ++map) {
            start(&COMBAT_SIR_OOFIE, (ProgressMap)map, 2);
            for (unsigned stage = 0; stage < 3; ++stage) {
                assert(game.stage == stage);
                kill_boss();
                quests_apply(&progress, &game);
                const bool reached = map == rows[r].map && stage >= rows[r].stage;
                assert(done(&progress, rows[r].quest) == reached);
                if (stage < 2)
                    enter_portal();
                game.quest_events = 0;
            }
        }
}

static void a_cursed_tome_needs_the_stage_boss_inside_the_run_time(void)
{
    const unsigned limit = target("a_cursedTome") * 60 * COMBAT_HZ;
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.run_ticks = limit - 2 * COMBAT_HZ;
    kill_boss();
    assert(applied("a_cursedTome"));
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.run_ticks = limit;
    kill_boss();
    assert(!applied("a_cursedTome"));
}

static void a_holy_book_needs_an_unhurt_run(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    kill_boss();
    assert(applied("a_holyBook"));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    const unsigned health = game.health;
    const float shield = game.shield;
    clear_enemies();
    game.enemies[0] = (CombatEnemy){game.player, 1000, COMBAT_ENEMY_NORMAL};
    game.live = 1;
    for (unsigned i = 0; i < 4 * COMBAT_HZ && !game.hurt; ++i)
        combat_tick(&game, (CombatInput){0});
    assert(game.hurt && (game.health < health || game.shield < shield));
    assert(game.hurt_tick && game.hurt_tick <= game.run_ticks);
    clear_enemies();
    game.phase = COMBAT_PLAY;
    kill_boss();
    assert(!applied("a_holyBook"));
}

static void a_speed_boi_needs_two_curses(void)
{
    for (unsigned curses = 0; curses <= target("a_speedBoi"); ++curses) {
        start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
        game.boss_curses = curses;
        kill_boss();
        assert(applied("a_speedBoi") == (curses >= target("a_speedBoi")));
    }
}

static void a_gamer_goggles_need_low_health_at_the_boss_kill(void)
{
    for (unsigned extra = 0; extra < 2; ++extra) {
        start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
        game.health = game.max_health * target("a_gamerGoggles") / 100 + extra;
        game.health_regen = 0;
        game.hit_cooldown = 10 * COMBAT_HZ;
        kill_boss();
        assert(applied("a_gamerGoggles") == !extra);
    }
}

static void a_hero_sword_needs_no_items_and_no_shrines(void)
{
    for (unsigned spoiled = 0; spoiled < 3; ++spoiled) {
        start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
        if (spoiled == 1)
            game.items[ITEM_Beacon] = 1;
        if (spoiled == 2)
            game.shrines_charged = 1;
        kill_boss();
        assert(applied("a_heroSword") == !spoiled);
    }
}

static void a_boss_buster_needs_a_fast_boss_kill(void)
{
    const unsigned limit = target("a_bossBuster") * COMBAT_HZ;
    for (unsigned slow = 0; slow < 2; ++slow) {
        start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
        game.player = game.spawner;
        assert(combat_interact(&game));
        game.run_ticks += slow ? limit : limit - 2 * COMBAT_HZ;
        defeat_slot(&game, find_slot(&game, COMBAT_ENEMY_BOSS));
        assert(applied("a_bossBuster") == !slow);
    }
}

static unsigned spawn_desert_miniboss(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_DESERT, 0);
    static const unsigned seconds[] = {CONTENT_STAGE_Desert_1_MINIBOSS_SECONDS};
    game.ticks = seconds[0] * COMBAT_HZ - 1;
    combat_tick(&game, (CombatInput){0});
    unsigned slot = find_slot(&game, COMBAT_ENEMY_MINIBOSS_GOLEM_SAND);
    if (slot == COMBAT_CAPACITY)
        slot = find_slot(&game, COMBAT_ENEMY_MINIBOSS_SCORPION);
    assert(slot < COMBAT_CAPACITY);
    return slot;
}

static void a_tactical_glasses_need_a_fast_miniboss_kill(void)
{
    const unsigned limit = target("a_tacticalGlasses") * COMBAT_HZ;
    for (unsigned slow = 0; slow < 2; ++slow) {
        const unsigned slot = spawn_desert_miniboss();
        game.run_ticks += slow ? limit : limit - 2 * COMBAT_HZ;
        defeat_slot(&game, slot);
        assert(applied("a_tacticalGlasses") == !slow);
    }
    spawn_desert_miniboss();
    clear_enemies();
    game.enemies[0] = (CombatEnemy){game.player, 1, COMBAT_ENEMY_MUMMY};
    game.miniboss_spawn_tick[0] = 0;
    game.live = 1;
    defeat_slot(&game, 0);
    assert(!applied("a_tacticalGlasses"));
}

static void a_step(void)
{
    clear_enemies();
    game.phase = COMBAT_PLAY;
    combat_tick(&game, (CombatInput){0});
}

static void a_aura_needs_time_without_damage(void)
{
    const unsigned limit = target("a_aura") * 60 * COMBAT_HZ;
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.run_ticks = limit - 1;
    a_step();
    assert(!applied("a_aura"));
    a_step();
    assert(applied("a_aura"));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.run_ticks = limit;
    game.hurt_tick = 100;
    a_step();
    assert(!applied("a_aura"));
}

static void the_final_swarm_quests_need_their_survival_times(void)
{
    static const struct {
        const char *quest;
        unsigned unit;
    } rows[] = {{"a_ghost", 1}, {"a_bob", 60}, {"a_soulHarvester", 60}};
    for (unsigned r = 0; r < sizeof rows / sizeof *rows; ++r) {
        const unsigned ticks = target(rows[r].quest) * rows[r].unit * COMBAT_HZ;
        start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
        game.final_swarm = true;
        game.ticks = combat_stage_ticks(&game);
        game.swarm_ticks = ticks - 2;
        a_step();
        assert(!applied(rows[r].quest));
        a_step();
        assert(game.swarm_ticks == ticks && applied(rows[r].quest));
    }
}

static void place_shrines(void)
{
    combat_tick(&game, (CombatInput){0});
    assert(game.shrine_count > 1 && game.shrines_spawned == game.shrine_count);
}

// Brings the shrine to the player, whose footing a teleport would not settle.
static void charge_shrine(unsigned index, bool leave_first)
{
    CombatShrine *shrine = &game.shrines[index];
    shrine->position = game.player;
    a_step();
    assert(shrine->charging);
    if (leave_first) {
        shrine->position.x += 30;
        a_step();
        shrine->position = game.player;
        a_step();
    }
    shrine->progress = 0.9999f;
    a_step();
    assert(shrine->completed);
}

static void a_sucky_magnet_needs_every_charge_shrine(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    place_shrines();
    for (unsigned i = 0; i + 1 < game.shrine_count; ++i)
        charge_shrine(i, false);
    assert(!applied("a_suckyMagnet"));
    charge_shrine(game.shrine_count - 1, false);
    assert(applied("a_suckyMagnet"));
}

static void a_chaos_tome_needs_perfect_charges_on_the_third_stage(void)
{
    for (unsigned variant = 0; variant < 3; ++variant) {
        start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 2);
        game.stage = variant == 2 ? 1 : 2;
        place_shrines();
        for (unsigned i = 0; i < game.shrine_count; ++i)
            charge_shrine(i, variant == 1 && i == 0);
        assert(applied("a_chaosTome") == !variant);
        assert(done(&progress, "a_suckyMagnet"));
    }
}

static void a_scythe_needs_the_graveyard_boss(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    kill_boss();
    assert(!applied("a_scythe"));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_GRAVEYARD, 0);
    game.crypt.area = CRYPT_BOSS_ROOM;
    game.crypt.activated_at = game.ticks;
    for (unsigned i = 0; i < 4 * COMBAT_HZ && !game.boss_spawned; ++i)
        combat_tick(&game, (CombatInput){0});
    for (unsigned i = 0; i < CRYPT_LAMPS; ++i)
        game.crypt.lamps[i].remaining = 10 * COMBAT_HZ;
    game.player = (CombatVec){60, 53};
    defeat_slot(&game, find_slot(&game, COMBAT_ENEMY_BOSS));
    assert(applied("a_scythe"));
    assert(!done(&progress, "a_holyBook") && !done(&progress, "a_bossBuster") && !done(&progress, "a_clank"));
}

static void a_run_without_a_map_completes_nothing(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.forest_active = false;
    game.quest_events = QUEST_EVENT_STAGE_BOSS;
    assert(!quests_apply(&progress, &game) && !progress.entry_count && !game.quest_events);
}

static void completion_keeps_the_claim_and_survives_a_relaunch(void)
{
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    progress.runs = progress.best_level = 1;
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_clank",
                                     PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED));
    kill_boss();
    quests_apply(&progress, &game);
    assert(forest_progress_value(&progress, PROGRESS_QUEST, "a_clank") ==
           (PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED));
    assert(forest_progress_store_offline("relaunch", &progress));
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load("relaunch", &loaded));
    assert(done(&loaded, "a_clank") && loaded.unlocks == (UNLOCK_CL4NK_QUEST | UNLOCK_CL4NK_CLAIMED));
}

enum {
    ALL_UNLOCKS = UNLOCK_CL4NK_QUEST | UNLOCK_CL4NK_CLAIMED | UNLOCK_CL4NK_OWNED | UNLOCK_DESERT | UNLOCK_GRAVEYARD,
};

static void flag_only_unlocks_are_in_the_entries(const ForestProgress *p)
{
    assert(p->flags == (FOREST_TIER_1_CLEAR | GRAVEYARD_CLEAR) && p->unlocks == ALL_UNLOCKS);
    assert(forest_progress_value(p, PROGRESS_QUEST, "a_clank") == (PROGRESS_QUEST_DONE | PROGRESS_QUEST_CLAIMED));
    assert(forest_progress_value(p, PROGRESS_CHARACTER, "Cl4nk") == PROGRESS_OWNED);
    assert(done(p, "a_desert") && done(p, "a_graveyard") && p->entry_count == 4);
}

// The first pass reads the flags from an MFR3 record, which keeps no entry for them.
static void flag_only_saves_keep_their_unlocks(void)
{
    memset(&progress, 0, sizeof progress);
    progress = (ForestProgress){.runs = 2, .best_level = 3,
                                .flags = ALL_UNLOCKS | FOREST_TIER_1_CLEAR | GRAVEYARD_CLEAR};
    assert(forest_progress_store_offline("flags", &progress));
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load("flags", &loaded));
    flag_only_unlocks_are_in_the_entries(&loaded);
    assert(forest_progress_store_offline("flags", &loaded));
    memset(&progress, 0, sizeof progress);
    assert(forest_progress_load("flags", &progress));
    flag_only_unlocks_are_in_the_entries(&progress);
}

static void a_fresh_save_unlocks_nothing(void)
{
    memset(&progress, 0, sizeof progress);
    progress.runs = progress.best_level = 1;
    assert(forest_progress_store_offline("fresh", &progress));
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load("fresh", &loaded));
    assert(!loaded.unlocks && !loaded.entry_count);
    assert(!forest_progress_slice_unlocked(&loaded, PROGRESS_MAP_DESERT, 0));
}

static void removing_an_entry_locks_it_again(void)
{
    memset(&progress, 0, sizeof progress);
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_desert", PROGRESS_QUEST_DONE));
    assert(progress.unlocks == UNLOCK_DESERT);
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_desert", 0));
    assert(!progress.unlocks);
}

int main(void)
{
    a_clank_completes_on_the_forest_stage_one_boss();
    a_clank_ignores_other_maps_and_later_stages();
    a_desert_completes_when_cl4nk_enters_forest_stage_two_on_any_tier();
    a_desert_needs_cl4nk_the_forest_and_the_second_stage();
    a_graveyard_completes_on_the_desert_tier_two_grave_boss();
    a_graveyard_ignores_the_stage_boss();
    boss_quests_follow_the_map_and_stage();
    a_cursed_tome_needs_the_stage_boss_inside_the_run_time();
    a_holy_book_needs_an_unhurt_run();
    a_speed_boi_needs_two_curses();
    a_gamer_goggles_need_low_health_at_the_boss_kill();
    a_hero_sword_needs_no_items_and_no_shrines();
    a_boss_buster_needs_a_fast_boss_kill();
    a_tactical_glasses_need_a_fast_miniboss_kill();
    a_aura_needs_time_without_damage();
    the_final_swarm_quests_need_their_survival_times();
    a_sucky_magnet_needs_every_charge_shrine();
    a_chaos_tome_needs_perfect_charges_on_the_third_stage();
    a_scythe_needs_the_graveyard_boss();
    a_run_without_a_map_completes_nothing();
    completion_keeps_the_claim_and_survives_a_relaunch();
    flag_only_saves_keep_their_unlocks();
    a_fresh_save_unlocks_nothing();
    removing_an_entry_locks_it_again();
    puts("quests ok");
    return 0;
}
