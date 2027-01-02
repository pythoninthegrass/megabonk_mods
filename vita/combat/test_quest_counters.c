#include "quests.h"
#include "combat_internal.h"
#include "content_data.h"
#include "test_offline_util.h"

#include <stdio.h>
#include <string.h>

static ForestProgress progress, loaded;
static Combat game;

static const ContentQuest *catalog(const char *id)
{
    for (unsigned i = 0; i < CONTENT_QUESTS_COUNT; ++i)
        if (!strcmp(CONTENT_QUESTS[i].id, id))
            return &CONTENT_QUESTS[i];
    assert(!"quest is not in the catalog");
    return NULL;
}

static bool done(const char *quest)
{
    return forest_progress_value(&progress, PROGRESS_QUEST, quest) & PROGRESS_QUEST_DONE;
}

static void start(const CombatCharacter *character, ProgressMap map, unsigned tier)
{
    memset(&progress, 0, sizeof progress);
    memset(&game, 0, sizeof game);
    combat_start_slice(&game, 495261, character, map, tier);
}

static void clear_enemies(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void step(CombatInput input)
{
    game.phase = COMBAT_PLAY;
    combat_tick(&game, input);
}

// One enemy of the kind beside the player, killed by one hit.
static void kill(CombatEnemyKind kind)
{
    clear_enemies();
    game.enemies[0] = (CombatEnemy){{game.player.x + 1.0f, game.player.z}, 1, kind};
    game.live = 1;
    combat_hit_enemy(&game, 0, 1);
    assert(!game.enemies[0].hp);
}

static unsigned stat(RunStat which)
{
    return game.run_stats[which];
}

static void kills_are_counted_by_enemy_and_character(void)
{
    static const struct {
        const CombatCharacter *character;
        unsigned oofie, clank;
    } rows[] = {{&COMBAT_SIR_OOFIE, 1, 0}, {&COMBAT_CL4NK, 0, 1}, {&COMBAT_FOX, 0, 0}};
    for (unsigned r = 0; r < 3; ++r) {
        start(rows[r].character, PROGRESS_MAP_DESERT, 0);
        kill(COMBAT_ENEMY_MUMMY);
        assert(stat(RUN_STAT_KILLS) == 1 && stat(RUN_STAT_SIR_OOFIE_KILLS) == rows[r].oofie &&
               stat(RUN_STAT_CL4NK_KILLS) == rows[r].clank);
        assert(!stat(RUN_STAT_SKELETON_KILLS) && !stat(RUN_STAT_GOBLIN_KILLS));
    }
    static const struct {
        CombatEnemyKind kind;
        ProgressMap map;
        unsigned skeleton, goblin, scorpion;
    } kinds[] = {
        {COMBAT_ENEMY_SKELETON, PROGRESS_MAP_GRAVEYARD, 1, 0, 0},
        {COMBAT_ENEMY_SKELETON_ARMORED, PROGRESS_MAP_GRAVEYARD, 1, 0, 0},
        {COMBAT_ENEMY_GHOUL, PROGRESS_MAP_GRAVEYARD, 0, 0, 0},
        {COMBAT_ENEMY_NORMAL, PROGRESS_MAP_FOREST, 0, 1, 0},
        {COMBAT_ENEMY_GOBLIN_STRONG, PROGRESS_MAP_FOREST, 0, 1, 0},
        {COMBAT_ENEMY_GOBLIN_TANK, PROGRESS_MAP_FOREST, 0, 1, 0},
        {COMBAT_ENEMY_MINIBOSS_SCORPION, PROGRESS_MAP_DESERT, 0, 0, 1},
        {COMBAT_ENEMY_MINIBOSS_GOLEM_SAND, PROGRESS_MAP_DESERT, 0, 0, 0},
        {COMBAT_ENEMY_SCORPION, PROGRESS_MAP_DESERT, 0, 0, 0},
    };
    for (unsigned k = 0; k < sizeof kinds / sizeof *kinds; ++k) {
        start(&COMBAT_FOX, kinds[k].map, 0);
        kill(kinds[k].kind);
        assert(stat(RUN_STAT_SKELETON_KILLS) == kinds[k].skeleton && stat(RUN_STAT_GOBLIN_KILLS) == kinds[k].goblin);
        assert(stat(RUN_STAT_SCORPION_MINIBOSS_KILLS) == kinds[k].scorpion);
    }
}

static void only_the_final_boss_counts_as_one(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    kill(COMBAT_ENEMY_BOSS);
    assert(!stat(RUN_STAT_FINAL_BOSS_KILLS));
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 2);
    game.stage = 2;
    game.final_boss = true;
    kill(COMBAT_ENEMY_BOSS);
    assert(stat(RUN_STAT_FINAL_BOSS_KILLS) == 1);
}

static void a_kill_counts_as_standing_still_only_without_movement(void)
{
    for (unsigned moving = 0; moving < 2; ++moving) {
        start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
        for (unsigned i = 0; i < 5; ++i) {
            clear_enemies();
            game.weapons[0].cooldown = game.weapons[0].wait = 1000000;
            step((CombatInput){.move = {moving, 0}});
        }
        kill(COMBAT_ENEMY_NORMAL);
        assert(stat(RUN_STAT_STANDING_STILL_KILLS) == !moving);
    }
}

static void a_critical_hit_is_counted(void)
{
    for (unsigned critical = 0; critical < 2; ++critical) {
        start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
        game.upgrades.weapon_flat[game.character->weapon.kind][STAT_CRIT_CHANCE] = critical ? 1 : -10;
        game.upgrades.shrine_flat[STAT_CRIT_CHANCE] = critical ? 1 : -10;
        clear_enemies();
        game.enemies[0] = (CombatEnemy){{game.player.x + 1.0f, game.player.z}, 100000, COMBAT_ENEMY_NORMAL};
        game.live = 1;
        for (unsigned i = 0; i < 3 * COMBAT_HZ && game.enemies[0].hp == 100000; ++i)
            step((CombatInput){.aim = {1, 0}});
        assert(game.enemies[0].hp < 100000);
        assert((stat(RUN_STAT_CRITS) > 0) == critical);
    }
}

static void lifesteal_healing_is_counted_and_other_healing_is_not(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.health = 10;
    combat_heal(&game, 5);
    clear_enemies();
    step((CombatInput){0});
    assert(!stat(RUN_STAT_LIFESTEAL_HEALING));
    game.lifesteal_pending = 3;
    step((CombatInput){0});
    assert(stat(RUN_STAT_LIFESTEAL_HEALING) == 3);
}

static void fight_one_enemy(unsigned ticks)
{
    clear_enemies();
    game.enemies[0] = (CombatEnemy){{game.player.x + 1.0f, game.player.z}, 10000000, COMBAT_ENEMY_NORMAL};
    game.live = 1;
    for (unsigned i = 0; i < ticks; ++i) {
        game.hit_cooldown = COMBAT_HZ;
        game.enemies[0].position = (CombatVec){game.player.x + 1.0f, game.player.z};
        step((CombatInput){.aim = {1, 0}});
    }
}

static void ice_cube_freezes_and_moldy_cheese_poison_are_counted(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    fight_one_enemy(5 * COMBAT_HZ);
    assert(!stat(RUN_STAT_ICE_CUBE_FREEZES) && !stat(RUN_STAT_MOLDY_CHEESE_PROCS));

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.items[ITEM_IceCube] = 20;
    fight_one_enemy(20 * COMBAT_HZ);
    assert(stat(RUN_STAT_ICE_CUBE_FREEZES) && stat(RUN_STAT_ICE_CUBE_FREEZES) <= game.statuses[0].freezes);

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.items[ITEM_MoldyCheese] = 5;
    fight_one_enemy(2 * COMBAT_HZ);
    assert(stat(RUN_STAT_MOLDY_CHEESE_PROCS) >= 2 && !(stat(RUN_STAT_MOLDY_CHEESE_PROCS) % 2));
}

// Enemies the character's weapon kills with no other help.
static void fight_weak_enemies(unsigned ticks)
{
    for (unsigned i = 0; i < ticks; ++i) {
        clear_enemies();
        game.enemies[0] = (CombatEnemy){{game.player.x + 1.0f, game.player.z}, 1, COMBAT_ENEMY_NORMAL};
        game.live = 1;
        game.hit_cooldown = COMBAT_HZ;
        step((CombatInput){.aim = {1, 0}});
    }
}

static void kills_are_counted_by_damage_source(void)
{
    static const struct {
        const CombatCharacter *character;
        bool sword, fire;
    } rows[] = {{&COMBAT_SIR_OOFIE, true, false}, {&COMBAT_FOX, false, true}, {&COMBAT_CL4NK, false, false}};
    for (unsigned r = 0; r < 3; ++r) {
        start(rows[r].character, PROGRESS_MAP_FOREST, 0);
        fight_weak_enemies(5 * COMBAT_HZ);
        const unsigned kills = stat(RUN_STAT_KILLS);
        assert(kills && !stat(RUN_STAT_POISON_KILLS));
        assert(stat(RUN_STAT_SWORD_KILLS) == (rows[r].sword ? kills : 0));
        assert(stat(RUN_STAT_FIRE_KILLS) == (rows[r].fire ? kills : 0));

        // A kill that no hit of the weapon or poison tick made has no counted source.
        start(rows[r].character, PROGRESS_MAP_FOREST, 0);
        kill(COMBAT_ENEMY_NORMAL);
        assert(!stat(RUN_STAT_SWORD_KILLS) && !stat(RUN_STAT_FIRE_KILLS) && !stat(RUN_STAT_POISON_KILLS));
    }

    // A poison tick kills.
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    clear_enemies();
    game.enemies[0] = (CombatEnemy){{game.player.x + 30, game.player.z}, 1, COMBAT_ENEMY_NORMAL};
    game.live = 1;
    game.statuses[0] = (CombatStatus){.poison_stacks = 5, .poison_ticks = 4};
    game.weapons[0].cooldown = game.weapons[0].wait = 1000000;
    for (unsigned i = 0; i < COMBAT_HZ && game.enemies[0].hp; ++i)
        step((CombatInput){0});
    assert(stat(RUN_STAT_POISON_KILLS) == 1 && !stat(RUN_STAT_SWORD_KILLS));

    // A blood mark that the weapon's hit sets off owns its own kill.
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    for (unsigned i = 0; i < 5 * COMBAT_HZ && !stat(RUN_STAT_KILLS); ++i) {
        if (!i) {
            clear_enemies();
            game.enemies[0] = (CombatEnemy){{game.player.x + 1.0f, game.player.z}, 1000000, COMBAT_ENEMY_NORMAL};
            game.live = 1;
            game.statuses[0] = (CombatStatus){.mark_stacks = 1, .mark_ticks = 1000000, .mark_damage = 999999};
        }
        game.hit_cooldown = COMBAT_HZ;
        game.enemies[0].position = (CombatVec){game.player.x + 1.0f, game.player.z};
        step((CombatInput){.aim = {1, 0}});
    }
    assert(stat(RUN_STAT_KILLS) == 1 && !stat(RUN_STAT_SWORD_KILLS));
}

static void armor_blocks_are_counted_for_sir_oofie_only(void)
{
    static const CombatCharacter *characters[] = {&COMBAT_SIR_OOFIE, &COMBAT_CL4NK};
    for (unsigned c = 0; c < 2; ++c) {
        start(characters[c], PROGRESS_MAP_FOREST, 0);
        game.upgrades.shrine_flat[STAT_ARMOR] = 0.5f;
        game.upgrades.shrine_flat[STAT_EVASION] = -0.5f;
        clear_enemies();
        game.enemies[0] = (CombatEnemy){game.player, 10000000, COMBAT_ENEMY_NORMAL};
        game.live = 1;
        game.weapons[0].cooldown = game.weapons[0].wait = 1000000;
        for (unsigned i = 0; i < 4 * COMBAT_HZ && !game.hurt; ++i)
            step((CombatInput){0});
        assert(game.hurt && (stat(RUN_STAT_KNIGHT_ARMOR_BLOCKED) > 0) == !c);
    }
}

static void only_paid_chests_and_used_magnet_shrines_count(void)
{
    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    assert(game.chest_count > 1);
    game.gold = 1000000;
    for (unsigned free = 0; free < 2; ++free) {
        game.chests[free].free = free;
        game.chests[free].position = game.player;
        for (unsigned other = 0; other < game.chest_count; ++other)
            if (other != free)
                game.chests[other].position = (CombatVec){game.player.x + 100, game.player.z};
        assert(combat_interact(&game));
        assert(game.phase == COMBAT_CHEST && stat(RUN_STAT_CHESTS_BOUGHT) == 1);
        assert(combat_leave_item(&game));
    }

    start(&COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.chest_count = 0;
    game.altar_count = 1;
    game.altars[0] = (CombatAltar){.position = game.player, .kind = ALTAR_MAGNET};
    assert(combat_interact(&game) && stat(RUN_STAT_MAGNET_SHRINES) == 1);
}

static void every_weapon_counts_the_projectiles_it_fires(void)
{
    static const CombatCharacter *characters[] = {&COMBAT_SIR_OOFIE, &COMBAT_FOX, &COMBAT_CL4NK};
    for (unsigned c = 0; c < 3; ++c) {
        start(characters[c], PROGRESS_MAP_FOREST, 0);
        assert(!stat(RUN_STAT_PROJECTILES));
        fight_one_enemy(5 * COMBAT_HZ);
        assert(stat(RUN_STAT_PROJECTILES) > 1);
    }
}

static void offer_tome(UpgradeId tome, unsigned from)
{
    game.upgrades.level[tome] = (uint8_t)from;
    game.phase = COMBAT_UPGRADE;
    game.offer_count = 1;
    game.offers[0] = (UpgradeOffer){.id = tome, .rarity = RARITY_COMMON};
    assert(combat_choose(&game, 0));
}

static void tome_levels_complete_their_quests(void)
{
    static const struct {
        const char *quest;
        UpgradeId tome;
    } rows[] = {
        {"a_turboSocks", UPGRADE_TOME_AGILITY},     {"a_battery", UPGRADE_TOME_COOLDOWN},
        {"a_leechingCrystal", UPGRADE_TOME_REGEN},  {"a_echoShard", UPGRADE_TOME_XP},
        {"a_sniperRifle", UPGRADE_TOME_PRECISION}, {"a_blackHole", UPGRADE_TOME_KNOCKBACK},
        {"a_megachad", UPGRADE_TOME_DAMAGE},
    };
    for (unsigned r = 0; r < sizeof rows / sizeof *rows; ++r) {
        const unsigned target = (unsigned)catalog(rows[r].quest)->target;
        start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
        offer_tome(rows[r].tome, target - 2);
        quests_apply(&progress, &game);
        assert(!done(rows[r].quest));
        offer_tome(rows[r].tome, target - 1);
        quests_apply(&progress, &game);
        assert(done(rows[r].quest));
    }
}

static void turbo_skates_need_both_tomes_and_chonkplate_needs_the_health(void)
{
    const unsigned target = (unsigned)catalog("a_turboSkates")->target;
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    offer_tome(UPGRADE_TOME_AGILITY, target - 1);
    quests_apply(&progress, &game);
    assert(!done("a_turboSkates"));
    offer_tome(UPGRADE_TOME_COOLDOWN, target - 1);
    quests_apply(&progress, &game);
    assert(done("a_turboSkates"));

    const float health = (float)catalog("a_chonkplate")->target;
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    game.upgrades.shrine_flat[STAT_MAX_HEALTH] = health - (float)game.max_health - 1;
    combat_refresh_items(&game, false);
    quests_apply(&progress, &game);
    assert(game.max_health == (unsigned)health - 1 && !done("a_chonkplate"));
    game.upgrades.shrine_flat[STAT_MAX_HEALTH] += 1;
    combat_refresh_items(&game, false);
    quests_apply(&progress, &game);
    assert(done("a_chonkplate"));
}

static const struct {
    const char *quest;
    RunStat stat;
} COUNTERS[] = {
    {"a_bloodTome", RUN_STAT_KILLS},
    {"a_revolver", RUN_STAT_KILLS},
    {"a_calcium", RUN_STAT_SKELETON_KILLS},
    {"a_ogre", RUN_STAT_GOBLIN_KILLS},
    {"a_armorTome", RUN_STAT_SIR_OOFIE_KILLS},
    {"a_sluttyRocket", RUN_STAT_CL4NK_KILLS},
    {"a_energyCore", RUN_STAT_FINAL_BOSS_KILLS},
    {"a_idleJuice", RUN_STAT_STANDING_STILL_KILLS},
    {"a_forbiddenJuice", RUN_STAT_CRITS},
    {"a_demonicBlade", RUN_STAT_LIFESTEAL_HEALING},
    {"a_frostwalker", RUN_STAT_ICE_CUBE_FREEZES},
    {"a_amog", RUN_STAT_MOLDY_CHEESE_PROCS},
    {"a_aegis", RUN_STAT_KNIGHT_ARMOR_BLOCKED},
    {"a_key", RUN_STAT_CHESTS_BOUGHT},
    {"a_attractionTome", RUN_STAT_MAGNET_SHRINES},
    {"a_cursedDoll", RUN_STAT_DEATHS},
    {"a_quantityTome", RUN_STAT_PROJECTILES},
    {"a_poisonFlask", RUN_STAT_SCORPION_MINIBOSS_KILLS},
    {"a_axe", RUN_STAT_SWORD_KILLS},
    {"a_brassKnuckles", RUN_STAT_SWORD_KILLS},
    {"a_dexecutioner", RUN_STAT_SWORD_KILLS},
    {"a_dragonfire", RUN_STAT_FIRE_KILLS},
    {"a_toxicBarrel", RUN_STAT_POISON_KILLS},
};

static void every_counter_completes_at_its_catalog_target(void)
{
    for (unsigned r = 0; r < sizeof COUNTERS / sizeof *COUNTERS; ++r) {
        const ContentQuest *quest = catalog(COUNTERS[r].quest);
        start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
        assert(forest_progress_set_stat(&progress, quest->stat, (float)quest->target - 2));
        game.run_stats[COUNTERS[r].stat] = 1;
        assert(quests_flush(&progress, &game) && !done(quest->id));
        assert(forest_progress_stat(&progress, quest->stat) == (float)quest->target - 1);
        assert(!game.run_stats[COUNTERS[r].stat]);
        game.run_stats[COUNTERS[r].stat] = 1;
        assert(quests_flush(&progress, &game) && done(quest->id));
        assert(!quests_flush(&progress, &game));
    }
}

static void counters_add_up_across_runs_and_a_relaunch(void)
{
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    progress.runs = progress.best_level = 1;
    game.run_stats[RUN_STAT_KILLS] = 40;
    quests_flush(&progress, &game);
    assert(forest_progress_store_offline("counters", &progress));
    memset(&loaded, 0, sizeof loaded);
    assert(forest_progress_load("counters", &loaded));
    combat_start_slice(&game, 1, &COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    assert(!stat(RUN_STAT_KILLS));
    game.run_stats[RUN_STAT_KILLS] = 2;
    quests_flush(&loaded, &game);
    assert(forest_progress_stat(&loaded, "kills") == 42);
}

static unsigned completed_quests(void)
{
    unsigned count = 0;
    for (unsigned i = 0; i < progress.entry_count; ++i)
        count += progress.entries[i].kind == PROGRESS_QUEST && (progress.entries[i].value & PROGRESS_QUEST_DONE);
    return count;
}

static void completing_quests_completes_the_quest_count_quests(void)
{
    static const char *const rows[] = {"a_refresh",      "a_weaponSlots", "a_skip",       "a_tomeSlots",
                                       "a_banish",       "a_weaponSlots2", "a_tomeSlots2"};
    for (unsigned r = 0; r < 7; ++r) {
        const unsigned target = (unsigned)catalog(rows[r])->target;
        start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
        // The quest count quests below this one complete with it and count toward it.
        for (unsigned i = 0; i + r + 1 < target; ++i) {
            char id[16];
            snprintf(id, sizeof id, "filler%u", i);
            assert(forest_progress_set_value(&progress, PROGRESS_QUEST, id, PROGRESS_QUEST_DONE));
        }
        quests_flush(&progress, &game);
        assert(!done(rows[r]));
        assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "one more", PROGRESS_QUEST_DONE));
        assert(quests_flush(&progress, &game) && done(rows[r]));
        assert(forest_progress_stat(&progress, "questsCompleted") == (float)completed_quests());
    }
}

static void a_run_without_a_map_counts_nothing(void)
{
    start(&COMBAT_FOX, PROGRESS_MAP_FOREST, 0);
    game.forest_active = false;
    game.run_stats[RUN_STAT_KILLS] = 3;
    assert(!quests_flush(&progress, &game) && !progress.entry_count);
}

int main(void)
{
    kills_are_counted_by_enemy_and_character();
    only_the_final_boss_counts_as_one();
    a_kill_counts_as_standing_still_only_without_movement();
    a_critical_hit_is_counted();
    lifesteal_healing_is_counted_and_other_healing_is_not();
    ice_cube_freezes_and_moldy_cheese_poison_are_counted();
    armor_blocks_are_counted_for_sir_oofie_only();
    kills_are_counted_by_damage_source();
    only_paid_chests_and_used_magnet_shrines_count();
    every_weapon_counts_the_projectiles_it_fires();
    tome_levels_complete_their_quests();
    turbo_skates_need_both_tomes_and_chonkplate_needs_the_health();
    every_counter_completes_at_its_catalog_target();
    counters_add_up_across_runs_and_a_relaunch();
    completing_quests_completes_the_quest_count_quests();
    a_run_without_a_map_counts_nothing();
    puts("quest counters ok");
    return 0;
}
