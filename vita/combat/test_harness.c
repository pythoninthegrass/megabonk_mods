#include "harness.h"

#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char result[HARNESS_MAX_RESULT];
static Combat game;
static CombatView view;

RenderDesertStats render_desert_stats(void)
{
    return (RenderDesertStats){.billboards = 12, .scenery = 11, .terrain_vertices = 90,
        .water_vertices = 12, .textured_surface = true};
}

static void host_start_run(CombatView *target, const uint32_t *seed)
{
    combat_start_slice(&game, seed ? *seed : 495261, COMBAT_CHARACTERS[target->character], target->map, target->tier);
    target->screen = SCREEN_RUN;
}

static void host_interact(CombatView *target)
{
    (void)target;
    if (!combat_interact(&game))
        combat_exit(&game);
}

static const HarnessHost host = {&game, &view, host_start_run, host_interact};

static void begin(unsigned character, unsigned tier)
{
    memset(&view, 0, sizeof view);
    view.character = character;
    view.tier = tier;
    host_start_run(&view, NULL);
}

static bool run(const char *json)
{
    return harness_execute(&host, json, strlen(json), result, sizeof result);
}

static void assert_ok(const char *json, const char *fragment)
{
    const bool ok = run(json);
    if (!ok)
        fprintf(stderr, "%s -> %s\n", json, result);
    assert(ok);
    assert(strstr(result, "\"ok\":true"));
    assert(!fragment || strstr(result, fragment));
}

static void assert_error(const char *json, const char *fragment)
{
    const bool ok = run(json);
    assert(!ok);
    assert(strstr(result, "\"ok\":false"));
    assert(strstr(result, fragment));
}

static void tick(unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        if (game.phase == COMBAT_UPGRADE)
            combat_choose(&game, 0);
        combat_tick(&game, (CombatInput){0});
    }
}

static void clear_enemies(void)
{
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
}

static void add_enemy(CombatVec at, unsigned hp, CombatEnemyKind kind)
{
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!game.enemies[i].hp) {
            game.enemies[i] = (CombatEnemy){at, hp, kind};
            ++game.live;
            return;
        }
    }
    assert(false);
}

static void rejects_malformed_unknown_and_oversized_commands(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_error("", "empty");
    assert_error("not json", "malformed");
    assert_error("[]", "malformed");
    assert_error("{\"command\":", "malformed");
    assert_error("{\"command\":\"state\"", "malformed");
    assert_error("{\"command\":\"state\"} trailing", "malformed");
    assert_error("{\"other\":1}", "missing string field 'command'");
    assert_error("{\"command\":7}", "missing string field 'command'");
    assert_error("{\"command\":\"explode\"}", "unknown command 'explode'");
    assert_error("{\"command\":\"un\\u0000known\"}", "unknown command");

    char deep[HARNESS_MAX_COMMAND];
    memset(deep, '[', sizeof deep);
    deep[sizeof deep - 1] = 0;
    assert_error(deep, "malformed");

    char oversized[HARNESS_MAX_COMMAND + 64];
    memset(oversized, 'a', sizeof oversized);
    memcpy(oversized, "{\"command\":\"state\",\"pad\":\"", 25);
    oversized[sizeof oversized - 2] = '"';
    oversized[sizeof oversized - 1] = '}';
    assert(!harness_execute(&host, oversized, sizeof oversized, result, sizeof result));
    assert(strstr(result, "too large"));

    char name[300];
    memset(name, 'x', sizeof name);
    name[sizeof name - 1] = 0;
    char json[400];
    snprintf(json, sizeof json, "{\"command\":\"%s\"}", name);
    assert(!run(json));
    assert(strlen(result) < HARNESS_MAX_RESULT);
}

static void state_reports_the_run(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 2);
    game.player = (CombatVec){1.5f, -2.25f};
    game.spawner = (CombatVec){10, 20.5f};
    game.shield = 3;
    game.live = 4;
    game.boss_spawned = true;
    game.portal_open = true;
    assert(run(" { \"command\" : \"state\" , \"ignored\" : [1, {\"a\": \"}\"}] } "));
    assert(strstr(result, "\"command\":\"state\""));
    assert(strstr(result, "\"ok\":true"));
    assert(strstr(result, "\"position\":[1.50,-2.25]"));
    assert(strstr(result, "\"shrine\":[10.00,20.50]"));
    assert(strstr(result, "\"tier\":2"));
    assert(strstr(result, "\"stage\":0"));
    assert(strstr(result, "\"character\":\"Sir Oofie\""));
    assert(strstr(result, "\"shield\":3"));
    assert(strstr(result, "\"enemies\":4"));
    assert(strstr(result, "\"bossSpawned\":true"));
    assert(strstr(result, "\"bossDefeated\":false"));
    assert(strstr(result, "\"portalOpen\":true"));
    assert(strstr(result, "\"finalArena\":false"));
    char health[32];
    snprintf(health, sizeof health, "\"health\":%u", game.health);
    assert(strstr(result, health));
    assert(strlen(result) < HARNESS_MAX_RESULT);
}

static void write_file(const char *path, const char *text, size_t length)
{
    FILE *file = fopen(path, "wb");
    assert(file);
    assert(fwrite(text, 1, length, file) == length);
    assert(fclose(file) == 0);
}

static void read_file(const char *path, char *out, size_t size)
{
    FILE *file = fopen(path, "rb");
    assert(file);
    size_t n = fread(out, 1, size - 1, file);
    out[n] = 0;
    fclose(file);
}

static void queue_answers_each_command_and_survives_junk(const char *root)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    char path[256];
    const char *folders[] = {"commands", "processing", "done", "rejected", "results"};
    assert(harness_open(root));
    for (unsigned i = 0; i < 5; ++i) {
        snprintf(path, sizeof path, "%s/%s", root, folders[i]);
        struct stat info;
        assert(stat(path, &info) == 0 && S_ISDIR(info.st_mode));
    }

    char big[HARNESS_MAX_COMMAND * 4];
    memset(big, 'z', sizeof big);
    snprintf(path, sizeof path, "%s/commands/1-state.json", root);
    write_file(path, "{\"command\":\"state\"}", 19);
    snprintf(path, sizeof path, "%s/commands/2-bogus.json", root);
    write_file(path, "{\"command\":\"bogus\"}", 19);
    snprintf(path, sizeof path, "%s/commands/3-big.json", root);
    write_file(path, big, sizeof big);
    snprintf(path, sizeof path, "%s/commands/4-skipped.tmp", root);
    write_file(path, "{\"command\":\"state\"}", 19);

    unsigned handled = 0;
    for (unsigned i = 0; i < 8; ++i)
        handled += harness_poll(root, &host);
    assert(handled == 3);

    char text[HARNESS_MAX_RESULT];
    snprintf(path, sizeof path, "%s/done/1-state.json", root);
    assert(access(path, F_OK) == 0);
    snprintf(path, sizeof path, "%s/results/1-state.json", root);
    read_file(path, text, sizeof text);
    assert(strstr(text, "\"ok\":true"));
    snprintf(path, sizeof path, "%s/rejected/2-bogus.json", root);
    assert(access(path, F_OK) == 0);
    snprintf(path, sizeof path, "%s/results/2-bogus.json", root);
    read_file(path, text, sizeof text);
    assert(strstr(text, "unknown command"));
    snprintf(path, sizeof path, "%s/rejected/3-big.json", root);
    assert(access(path, F_OK) == 0);
    snprintf(path, sizeof path, "%s/results/3-big.json", root);
    read_file(path, text, sizeof text);
    assert(strstr(text, "too large"));
    snprintf(path, sizeof path, "%s/commands/4-skipped.tmp", root);
    assert(access(path, F_OK) == 0);
    assert(harness_poll(root, &host) == 0);
}

static void queue_polls_a_bounded_number_of_commands_per_call(const char *root)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    char path[256];
    for (unsigned i = 0; i < HARNESS_POLL_BUDGET + 3; ++i) {
        snprintf(path, sizeof path, "%s/commands/b%03u-state.json", root, i);
        write_file(path, "{\"command\":\"state\"}", 19);
    }
    assert(harness_poll(root, &host) == HARNESS_POLL_BUDGET);
    assert(harness_poll(root, &host) == 3);
}

static void rejects_bad_argument_types_and_shapes(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_error("{\"command\":\"spawns\"}", "missing boolean field 'enabled'");
    assert_error("{\"command\":\"spawns\",\"enabled\":\"yes\"}", "missing boolean field 'enabled'");
    assert_error("{\"command\":\"spawns\",\"enabled\":1}", "missing boolean field 'enabled'");
    assert_error("{\"command\":\"spawns\",\"nested\":{\"enabled\":true}}", "missing boolean field 'enabled'");
    assert_error("{\"command\":\"teleport\"}", "exactly one of 'position'");
    assert_error("{\"command\":\"teleport\",\"position\":[1,2],\"cell\":[1,2]}", "exactly one of 'position'");
    assert_error("{\"command\":\"teleport\",\"position\":[1,2,3]}", "'position' must be an array of 2 numbers");
    assert_error("{\"command\":\"teleport\",\"position\":[1]}", "'position' must be an array of 2 numbers");
    assert_error("{\"command\":\"teleport\",\"position\":[\"a\",1]}", "'position' must be an array of 2 numbers");
    assert_error("{\"command\":\"teleport\",\"position\":[1e999,1]}", "'position' must be an array of 2 numbers");
    assert_error("{\"command\":\"teleport\",\"position\":5}", "'position' must be an array of 2 numbers");
    assert_error("{\"command\":\"teleport\",\"cell\":[1.5,2]}", "'cell' must be an array of 2 integers");
    assert_error("{\"command\":\"teleport\",\"cell\":[1,2,3]}", "'cell' must be an array of 2 integers");
    assert_error("{\"command\":\"kill-enemies\"}", "'target' must be one of nearest, all, bosses");
    assert_error("{\"command\":\"kill-enemies\",\"target\":\"everyone\"}", "'target' must be one of nearest, all, bosses");
    assert_error("{\"command\":\"dismiss-levelup\",\"choice\":-1}", "'choice' must be a non-negative integer");
    assert_error("{\"command\":\"dismiss-levelup\",\"choice\":\"x\"}", "'choice' must be a non-negative integer");
    assert_error("{\"command\":\"interact\",\"type\":\"\"}", "'type' must be a non-empty string");
    assert_error("{\"command\":\"interact\",\"maxDistance\":0}", "'maxDistance' must be a positive number");
    assert_error("{\"command\":\"interact\",\"maxDistance\":\"far\"}", "'maxDistance' must be a positive number");
    assert_error("{\"command\":\"interact\",\"force\":\"yes\"}", "'force' must be a boolean");
    assert_error("{\"command\":\"load-level\",\"tier\":1.5}", "'tier' must be an integer");
    assert_error("{\"command\":\"load-level\",\"stageIndex\":\"0\"}", "'stageIndex' must be an integer");
    assert_error("{\"command\":\"load-level\",\"character\":7}", "'character' must be a string");
    assert_error("{\"command\":\"load-level\",\"seed\":1.5}", "'seed' must be an integer");
}

static void commands_need_a_run(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 1);
    view.screen = SCREEN_TITLE;
    assert_error("{\"command\":\"teleport\",\"position\":[20,20]}", "no run");
    assert_error("{\"command\":\"kill-enemies\",\"target\":\"all\"}", "no run");
    assert_error("{\"command\":\"interact\"}", "no run");
    assert_error("{\"command\":\"freeze\"}", "no run");
    assert_error("{\"command\":\"dismiss-levelup\"}", "no run");
    assert(!game.harness.assisted);
}

static void teleport_moves_the_player_by_position_or_cell_and_refuses_what_the_game_would(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"teleport\",\"position\":[20,20.5]}", "\"position\":[20.00,20.50],\"cell\":[2,2]");
    assert(strstr(result, "\"assisted\":true"));
    assert(game.player.x == 20 && game.player.z == 20.5f);
    assert(game.harness.assisted);
    view.pitch_offset = -30;
    view.yaw = 40;
    assert_ok("{\"command\":\"teleport\",\"cell\":[3,4]}", "\"position\":[28.00,36.00],\"cell\":[3,4]");
    assert(game.player.x == 28 && game.player.z == 36);
    assert(view.pitch_offset == 0 && view.yaw == 40);
    assert_ok("{\"command\":\"state\"}", "\"position\":[28.00,36.00]");
    assert(strstr(result, "\"height\":"));

    const CombatVec before = game.player;
    assert_error("{\"command\":\"teleport\",\"position\":[-5,3]}", "outside the map");
    assert_error("{\"command\":\"teleport\",\"position\":[1000,1000]}", "outside the map");
    assert_error("{\"command\":\"teleport\",\"cell\":[15,0]}", "outside the map");
    assert_error("{\"command\":\"teleport\",\"cell\":[0,-1]}", "outside the map");
    assert(game.player.x == before.x && game.player.z == before.z);

    game.phase = COMBAT_DEFEAT;
    assert_error("{\"command\":\"teleport\",\"cell\":[1,1]}", "not in play");
    game.phase = COMBAT_UPGRADE;
    assert_error("{\"command\":\"teleport\",\"cell\":[1,1]}", "not in play");
    game.phase = COMBAT_EXITED;
    assert_error("{\"command\":\"teleport\",\"cell\":[1,1]}", "not in play");
    assert(game.player.x == before.x && game.player.z == before.z);
}

static void teleport_refused_commands_leave_the_run_unlabeled(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_error("{\"command\":\"teleport\",\"cell\":[15,15]}", "outside the map");
    assert_ok("{\"command\":\"state\"}", "\"assisted\":false");
    assert(!game.harness.assisted);
}

static unsigned damage_budget(void)
{
    return game.health + game.shield;
}

static void invulnerable_blocks_enemy_damage_until_vulnerable(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    add_enemy(game.player, 100000, COMBAT_ENEMY_NORMAL);
    const unsigned budget = damage_budget();
    assert_ok("{\"command\":\"invulnerable\"}", "\"invulnerable\":true");
    assert(strstr(result, "\"assisted\":true"));
    tick(400);
    assert(damage_budget() == budget);
    assert(game.phase == COMBAT_PLAY);
    assert_ok("{\"command\":\"vulnerable\"}", "\"invulnerable\":false");
    tick(1);
    assert(damage_budget() < budget);
    assert_ok("{\"command\":\"state\"}", "\"invulnerable\":false");
}

static void invulnerable_survives_a_lethal_hit_and_a_new_run_clears_it(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    add_enemy(game.player, 100000, COMBAT_ENEMY_NORMAL);
    game.shield = 0;
    game.health = 1;
    assert_ok("{\"command\":\"invulnerable\"}", NULL);
    tick(200);
    assert(game.health == 1 && game.phase == COMBAT_PLAY);
    assert_ok("{\"command\":\"state\"}", "\"invulnerable\":true");
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert(!game.harness.invulnerable && !game.harness.assisted);
}

static void spawns_off_stops_new_enemies_and_on_restores_them(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"invulnerable\"}", NULL);
    assert_ok("{\"command\":\"spawns\",\"enabled\":false}", "\"spawns\":false");
    assert(strstr(result, "\"assisted\":true"));
    const unsigned spawned = game.spawn_index;
    tick(COMBAT_HZ * 5);
    assert(game.spawn_index == spawned);
    assert_ok("{\"command\":\"spawns\",\"enabled\":true}", "\"spawns\":true");
    tick(COMBAT_HZ * 5);
    assert(game.spawn_index > spawned);
}

static void desert_teleport_takes_world_positions_and_has_no_cells(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    view.map = PROGRESS_MAP_DESERT;
    host_start_run(&view, NULL);
    assert_ok("{\"command\":\"teleport\",\"position\":[-40,25]}", "\"position\":[-40.00,25.00],\"cell\":null");
    assert_error("{\"command\":\"teleport\",\"cell\":[3,4]}", "no cells on Desert");
    assert_error("{\"command\":\"teleport\",\"position\":[200,0]}", "outside the map");
    assert(game.player.x == -40 && game.player.z == 25);
    assert_ok("{\"command\":\"state\"}", "\"desertRender\":{\"billboards\":12,\"scenery\":11,"
        "\"terrainVertices\":90,\"waterVertices\":12,\"texturedSurface\":true}");
}

static void freeze_stops_the_simulation_until_resume(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"state\"}", "\"frozen\":false");
    assert_ok("{\"command\":\"freeze\"}", "\"frozen\":true");
    assert(strstr(result, "\"assisted\":true"));
    const unsigned ticks = game.ticks, spawned = game.spawn_index;
    tick(COMBAT_HZ * 5);
    assert(game.ticks == ticks && game.spawn_index == spawned);
    assert_ok("{\"command\":\"state\"}", "\"frozen\":true");
    assert_ok("{\"command\":\"teleport\",\"cell\":[3,3]}", "\"cell\":[3,3]");
    assert_ok("{\"command\":\"resume\"}", "\"frozen\":false");
    tick(10);
    assert(game.ticks == ticks + 10);
    assert_ok("{\"command\":\"freeze\"}", "\"frozen\":true");
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert(!game.harness.frozen);
}

static void spawns_off_also_stops_the_final_swarm(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"invulnerable\"}", NULL);
    assert_ok("{\"command\":\"spawns\",\"enabled\":false}", NULL);
    game.ticks = combat_stage_ticks(&game);
    const unsigned spawned = game.spawn_index;
    tick(COMBAT_HZ * 3);
    assert(game.final_swarm);
    assert(game.spawn_index == spawned);
}

static void unsent_commands_leave_the_simulation_identical(void)
{
    static Combat plain;
    begin(COMBAT_CHARACTER_FOX, 1);
    plain = game;
    assert_ok("{\"command\":\"state\"}", NULL);
    assert_ok("{\"command\":\"vulnerable\"}", NULL);
    assert_ok("{\"command\":\"spawns\",\"enabled\":true}", NULL);
    assert(!game.harness.assisted && !game.harness.invulnerable && !game.harness.spawns_off);
    CombatInput input = {.move = {1, 0.5f}, .aim = {0, 1}};
    for (unsigned i = 0; i < 1500; ++i) {
        combat_tick(&plain, input);
        combat_tick(&game, input);
        assert(game.ticks == plain.ticks && game.live == plain.live && game.health == plain.health &&
               game.shield == plain.shield && game.spawn_index == plain.spawn_index && game.kills == plain.kills &&
               game.phase == plain.phase && game.player.x == plain.player.x && game.player.z == plain.player.z &&
               game.rng.state == plain.rng.state);
    }
}

static void graveyard_enemy_kinds_are_reported(void)
{
    static const struct {
        CombatEnemyKind kind;
        const char *name;
    } kinds[] = {
        {COMBAT_ENEMY_ZOMBIE, "zombie"}, {COMBAT_ENEMY_HEAD, "head"},
        {COMBAT_ENEMY_SKELETON, "skeleton"}, {COMBAT_ENEMY_GHOUL, "ghoul"},
        {COMBAT_ENEMY_SKELETON_ARMORED, "skeleton-armored"},
    };
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    for (unsigned i = 0; i < sizeof kinds / sizeof kinds[0]; ++i)
        add_enemy(game.player, 10, kinds[i].kind);
    assert_ok("{\"command\":\"state\"}", "\"enemyKinds\":{");
    assert(!game.harness.assisted && game.live == sizeof kinds / sizeof kinds[0]);
    for (unsigned i = 0; i < sizeof kinds / sizeof kinds[0]; ++i) {
        char expected[48];
        snprintf(expected, sizeof expected, "\"%s\":1", kinds[i].name);
        assert(strstr(result, expected));
    }
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"all\"}", "\"truncated\":false");
    for (unsigned i = 0; i < sizeof kinds / sizeof kinds[0]; ++i) {
        char expected[48];
        snprintf(expected, sizeof expected, "\"name\":\"%s\"", kinds[i].name);
        assert(strstr(result, expected));
    }
}

static void kill_enemies_uses_the_game_kill_rules(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 1);
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"bosses\"}", "\"found\":0,\"killed\":0,\"bossesFound\":0");
    assert(!game.harness.assisted);
    const unsigned live = game.live;
    const unsigned kills = game.kills;
    assert(live > 2);
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"nearest\"}", "\"target\":\"nearest\",\"found\":1,\"killed\":1");
    assert(strstr(result, "\"assisted\":true"));
    assert(game.live == live - 1 && game.kills == kills + 1);
    unsigned dropped = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        dropped += game.drops[i].active;
    assert(dropped == 1);

    char expected[64];
    snprintf(expected, sizeof expected, "\"found\":%u,\"killed\":%u", game.live, game.live);
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"all\"}", expected);
    assert(game.live == 0);
    assert(strstr(result, "\"truncated\":true"));
    unsigned listed = 0;
    for (const char *at = result; (at = strstr(at, "\"hpBefore\"")); ++at)
        ++listed;
    assert(listed > 0 && listed < live);
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"all\"}", "\"found\":0,\"killed\":0");
    assert(strstr(result, "\"truncated\":false"));
}

static void kill_enemies_bosses_runs_the_boss_defeat_rules(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 1);
    game.player = game.spawner;
    assert(combat_interact(&game));
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"bosses\"}", "\"found\":1,\"killed\":1,\"bossesFound\":1");
    assert(strstr(result, "\"stageBossDied\":true"));
    assert(strstr(result, "\"boss\":true"));
    assert(game.boss_defeated && game.portal_open);
}

static void interact_reports_what_the_game_would_do(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 1);
    game.player = (CombatVec){game.spawner.x + 40, game.spawner.z};
    assert_ok("{\"command\":\"interact\"}", "\"interacted\":false");
    assert(strstr(result, "\"type\":\"shrine\""));
    assert(strstr(result, "\"canInteract\":false"));
    assert(strstr(result, "\"reason\":\"the game refuses"));
    assert(strstr(result, "\"candidates\":1"));
    assert(!game.boss_spawned && !game.harness.assisted);

    assert_error("{\"command\":\"interact\",\"force\":true}", "unsupported");
    assert_error("{\"command\":\"interact\",\"type\":\"portal\"}", "no interactable matched");
    assert_error("{\"command\":\"interact\",\"maxDistance\":3}", "no interactable matched");
    assert(!game.boss_spawned);

    game.player = game.spawner;
    assert_ok("{\"command\":\"interact\",\"type\":\"SHR\",\"maxDistance\":3}", "\"interacted\":true");
    assert(strstr(result, "\"type\":\"shrine\""));
    assert(strstr(result, "\"canInteract\":true"));
    assert(strstr(result, "\"assisted\":true"));
    assert(game.boss_spawned && game.harness.assisted);
    assert_error("{\"command\":\"interact\"}", "no interactable matched");

    game.phase = COMBAT_DEFEAT;
    assert_error("{\"command\":\"interact\"}", "no interactable matched");
}

static void interact_takes_the_stage_portal_through_the_host(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 1);
    game.player = game.spawner;
    assert_ok("{\"command\":\"interact\"}", "\"type\":\"shrine\"");
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"bosses\"}", NULL);
    game.player = (CombatVec){game.spawner.x + 40, game.spawner.z};
    assert_ok("{\"command\":\"interact\",\"type\":\"portal\"}", "\"interacted\":false");
    assert(game.stage == 0);
    game.player = game.spawner;
    assert_ok("{\"command\":\"interact\",\"type\":\"portal\"}", "\"interacted\":true");
    assert(game.stage == 1 && !game.boss_spawned);
}

static void dismiss_levelup_picks_an_offer_or_reports_no_dialog(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    assert_ok("{\"command\":\"dismiss-levelup\"}", "\"dialogWasOpen\":false,\"chosen\":null");
    assert(!game.harness.assisted);
    for (unsigned i = 0; i < combat_xp_to_next(&game); ++i)
        game.drops[i] = (CombatDrop){.position = game.player, .active = true};
    tick(1);
    assert(game.phase == COMBAT_UPGRADE && game.offer_count > 1);
    assert_error("{\"command\":\"dismiss-levelup\",\"choice\":9}", "out of range");
    assert(game.phase == COMBAT_UPGRADE);
    const unsigned level = game.level;
    char expected[128];
    snprintf(expected, sizeof expected, "\"dialogWasOpen\":true,\"chosen\":\"%s\"", upgrade_name(game.offers[1].id));
    assert_ok("{\"command\":\"dismiss-levelup\",\"choice\":1}", expected);
    assert(strstr(result, "\"assisted\":true"));
    assert(game.phase == COMBAT_PLAY && game.level == level + 1);
    assert_ok("{\"command\":\"dismiss-levelup\"}", "\"dialogWasOpen\":false");
}

static void load_level_starts_a_run_for_a_character_tier_and_stage(void)
{
    memset(&view, 0, sizeof view);
    assert_ok("{\"command\":\"load-level\",\"character\":\"Fox\",\"tier\":1,\"seed\":424242}", "\"character\":\"Fox\"");
    assert(strstr(result, "\"tier\":1,\"stage\":0"));
    assert(strstr(result, "\"assisted\":true"));
    assert(view.screen == SCREEN_RUN && view.character == COMBAT_CHARACTER_FOX && view.tier == 1);
    assert(game.character == &COMBAT_FOX && game.tier == 1 && game.stage == 0 && game.forest_seed == 424242);
    assert(game.harness.assisted && game.phase == COMBAT_PLAY);
    assert_ok("{\"command\":\"state\"}", "\"assisted\":true");

    assert_ok("{\"command\":\"load-level\",\"character\":\"cl4nk\",\"tier\":1,\"stageIndex\":1}", "\"stage\":1");
    assert(game.character == &COMBAT_CL4NK && game.tier == 1 && game.stage == 1);
    assert(game.phase == COMBAT_PLAY && !game.boss_spawned && !game.boss_defeated && game.live > 0);
    assert(game.player.x == forest_center_x(game.forest.start) && game.player.z == forest_center_z(game.forest.start));

    assert_ok("{\"command\":\"load-level\",\"tier\":2,\"stageIndex\":2}", "\"stage\":2");
    assert(game.tier == 2 && game.stage == 2 && combat_has_final_portal(&game));
    assert(game.character == &COMBAT_CL4NK);

    assert_ok("{\"command\":\"load-level\"}", "\"tier\":2,\"stage\":0");
    assert(game.tier == 2 && game.stage == 0);
}

static void load_level_picks_the_map_by_the_pc_map_number(void)
{
    memset(&view, 0, sizeof view);
    assert_ok("{\"command\":\"load-level\",\"map\":2,\"tier\":1}", "\"tier\":1");
    assert(game.map == PROGRESS_MAP_DESERT && view.map == PROGRESS_MAP_DESERT);
    assert_ok("{\"command\":\"load-level\",\"map\":8}", "\"stage\":0");
    assert(game.map == PROGRESS_MAP_GRAVEYARD);
    assert_ok("{\"command\":\"load-level\",\"map\":1}", "\"stage\":0");
    assert(game.map == PROGRESS_MAP_FOREST);
}

static void interact_starts_an_encounter_when_the_player_stands_at_it(void)
{
    memset(&view, 0, sizeof view);
    view.map = PROGRESS_MAP_GRAVEYARD;
    host_start_run(&view, NULL);
    assert_ok("{\"command\":\"state\"}", "\"area\":\"normal\"");
    game.player = game.spawner;
    assert_ok("{\"command\":\"interact\",\"type\":\"crypt-leave\"}", "\"interacted\":true");
    assert_ok("{\"command\":\"state\"}", "\"area\":\"outdoor\"");
    CombatVec at;
    assert(combat_next_encounter(&game, &at));
    assert_ok("{\"command\":\"state\"}", "\"encounter\":[");
    assert_ok("{\"command\":\"interact\",\"type\":\"encounter\"}", "\"interacted\":false");
    assert(!game.fight_active);
    game.player = at;
    assert_ok("{\"command\":\"interact\",\"type\":\"encounter\"}", "\"interacted\":true");
    assert(game.fight_active && game.harness.assisted);
    assert_error("{\"command\":\"interact\",\"type\":\"encounter\"}", "no interactable matched");

    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert(!combat_next_encounter(&game, &at));
    assert_ok("{\"command\":\"state\"}", "\"encounter\":null");
    assert_error("{\"command\":\"interact\",\"type\":\"encounter\"}", "no interactable matched");
}

static void load_level_refuses_what_the_preview_lacks(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    const unsigned ticks = game.ticks;
    assert_error("{\"command\":\"load-level\",\"tier\":3}", "unsupported tier 3");
    assert_error("{\"command\":\"load-level\",\"tier\":-1}", "unsupported tier -1");
    assert_error("{\"command\":\"load-level\",\"tier\":1,\"stageIndex\":2}", "unsupported stage 2 for tier 1");
    assert_error("{\"command\":\"load-level\",\"stageIndex\":-1}", "unsupported stage -1");
    assert_error("{\"command\":\"load-level\",\"character\":\"Calcium\"}", "unsupported character 'Calcium'");
    assert_error("{\"command\":\"load-level\",\"map\":64}", "unsupported map 64");
    assert_error("{\"command\":\"load-level\",\"map\":\"Desert\"}", "'map' must be an integer");
    assert_error("{\"command\":\"load-level\",\"path\":\"levels/x.json\"}", "unsupported field 'path'");
    assert(game.ticks == ticks && game.tier == 0 && !game.harness.assisted);
}

static void survives_every_truncation_of_every_command(void)
{
    static const char *const COMMANDS[] = {
        "{\"command\":\"teleport\",\"position\":[20.5,-3e2],\"x\":[[1],{\"a\":\"\\u00e9\"}]}",
        "{\"command\":\"teleport\",\"cell\":[3,4]}",
        "{\"command\":\"kill-enemies\",\"target\":\"all\"}",
        "{\"command\":\"interact\",\"type\":\"shrine\",\"maxDistance\":8.5,\"force\":false}",
        "{\"command\":\"interact\",\"type\":\"encounter\"}",
        "{\"command\":\"load-level\",\"map\":8,\"tier\":1}",
        "{\"command\":\"dismiss-levelup\",\"choice\":2}",
        "{\"command\":\"spawns\",\"enabled\":true}",
        "{\"command\":\"freeze\"}",
        "{\"command\":\"resume\"}",
        "{\"command\":\"load-level\",\"character\":\"fox\",\"tier\":1,\"stageIndex\":1,\"seed\":-7}",
    };
    for (unsigned c = 0; c < sizeof COMMANDS / sizeof *COMMANDS; ++c) {
        const size_t full = strlen(COMMANDS[c]);
        for (size_t length = 0; length <= full; ++length) {
            begin(COMBAT_CHARACTER_OOFIE, 1);
            char *exact = malloc(length ? length : 1);
            assert(exact);
            memcpy(exact, COMMANDS[c], length);
            harness_execute(&host, exact, length, result, sizeof result);
            assert(strlen(result) < HARNESS_MAX_RESULT);
            free(exact);
        }
    }
}

static void chests_are_reported_opened_and_taken(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    unsigned chest = 0;
    while (game.chests[chest].free)
        ++chest;
    assert_ok("{\"command\":\"state\"}", "\"gold\":0,\"chests\":46,\"nextChest\":[");
    assert(strstr(result, "\"offered\":null,\"items\":{}"));
    assert_ok("{\"command\":\"interact\",\"type\":\"chest\"}", "\"interacted\":false");
    game.player = game.chests[chest].position;
    game.player_height = forest_surface(&game.forest, game.player.x, game.player.z);
    assert_ok("{\"command\":\"interact\",\"type\":\"chest\"}", "\"interacted\":false");
    assert(!game.harness.assisted);
    game.gold = 30;
    assert_ok("{\"command\":\"interact\",\"type\":\"chest\"}", "\"interacted\":true");
    assert(game.phase == COMBAT_CHEST && game.harness.assisted);
    char expected[128];
    const unsigned item = game.offered_item;
    snprintf(expected, sizeof expected, "\"offered\":\"%s\"", loot_item(item)->name);
    assert_ok("{\"command\":\"state\"}", expected);
    snprintf(expected, sizeof expected, "\"dialogWasOpen\":true,\"chosen\":\"%s\"", loot_item(item)->name);
    assert_ok("{\"command\":\"dismiss-levelup\"}", expected);
    assert(game.phase == COMBAT_PLAY && game.items[item] == 1);
    snprintf(expected, sizeof expected, "\"items\":{\"%s\":1}", loot_item(item)->name);
    assert_ok("{\"command\":\"state\"}", expected);
}

static void pots_are_reported_and_broken(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    assert_ok("{\"command\":\"state\"}", "\"pots\":55,\"brokenPots\":0,\"nextPot\":[");
    assert_ok("{\"command\":\"interact\",\"type\":\"pot\"}", "\"interacted\":false");
    assert(!game.harness.assisted);
    game.chest_count = game.altar_count = game.shrine_count = 0;
    game.player = game.pots[0].position;
    game.player_height = forest_surface(&game.forest, game.player.x, game.player.z);
    assert_ok("{\"command\":\"interact\",\"type\":\"pot\"}", "\"interacted\":true");
    assert(game.pots_broken == 1 && game.harness.assisted);
    assert_ok("{\"command\":\"state\"}", "\"brokenPots\":1");
    game.pots[0].health_at = 0;
    assert_ok("{\"command\":\"state\"}", "\"healthPickups\":[]");
    game.pots[0].health_at = 1;
    assert_ok("{\"command\":\"state\"}", "\"healthPickups\":[[");
}

static void shrines_are_reported_charged_and_chosen(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    assert_ok("{\"command\":\"state\"}", "\"shrines\":15,\"nextShrine\":[");
    assert(strstr(result, "\"charge\":0.00,\"shrineOffers\":null"));
    game.player = game.shrines[0].position;
    game.player_height = forest_surface(&game.forest, game.player.x, game.player.z);
    for (unsigned i = 0; i < 7 * COMBAT_HZ && game.phase == COMBAT_PLAY; ++i) {
        clear_enemies();
        combat_tick(&game, (CombatInput){0});
    }
    assert(game.phase == COMBAT_SHRINE);
    assert_ok("{\"command\":\"state\"}", "\"shrineOffers\":[\"+");
    char reward[64], expected[128];
    upgrades_describe_reward(&(UpgradeModifier){game.shrine_offers[2].stat, game.shrine_offers[2].type,
                                                game.shrine_offers[2].value}, reward, sizeof reward);
    snprintf(expected, sizeof expected, "\"dialogWasOpen\":true,\"chosen\":\"%s\"", reward);
    assert_ok("{\"command\":\"dismiss-levelup\",\"choice\":2}", expected);
    assert(game.phase == COMBAT_PLAY && game.harness.assisted);
}

static void pressed_shrines_are_reported_used_and_chosen(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    combat_tick(&game, (CombatInput){0});
    assert_ok("{\"command\":\"state\"}", "\"bossCurses\":0,\"altars\":");
    assert(strstr(result, "\"nextAltar\":{\"type\":"));
    game.altar_count = 1;
    game.altars[0] = (CombatAltar){.position = game.player, .kind = ALTAR_MAGNET};
    assert_ok("{\"command\":\"interact\",\"type\":\"magnet\"}", "\"interacted\":true,\"name\":\"magnet shrine\"");
    assert(game.altars[0].used && game.harness.assisted);
    assert_ok("{\"command\":\"interact\",\"type\":\"magnet\"}", "\"interacted\":false");
    game.altars[0] = (CombatAltar){.position = game.player, .kind = ALTAR_BALANCE};
    assert_ok("{\"command\":\"interact\",\"type\":\"balance\"}", "\"interacted\":true");
    assert_ok("{\"command\":\"state\"}", "\"shrineOffers\":[\"x2 ");
    assert(strstr(result, ", x0.5 "));
    char reward[64], expected[128];
    shrines_describe(&game, 1, reward, sizeof reward);
    snprintf(expected, sizeof expected, "\"dialogWasOpen\":true,\"chosen\":\"%s\"", reward);
    assert_ok("{\"command\":\"dismiss-levelup\",\"choice\":1}", expected);
    assert(game.phase == COMBAT_PLAY);
    game.altars[0] = (CombatAltar){.position = game.player, .kind = ALTAR_MOAI};
    assert_ok("{\"command\":\"interact\",\"type\":\"moai\"}", "\"interacted\":true");
    shrines_describe(&game, 0, reward, sizeof reward);
    assert(!strcmp(reward, loot_item(game.shrine_offers[0].item)->name));
    assert_ok("{\"command\":\"dismiss-levelup\",\"choice\":0}", "\"dialogWasOpen\":true");
    game.altars[0] = (CombatAltar){.position = game.player, .kind = ALTAR_CURSED};
    assert_ok("{\"command\":\"interact\",\"type\":\"cursed\"}", "\"interacted\":true");
    assert_ok("{\"command\":\"state\"}", "\"bossCurses\":1,");
}

static void a_paused_run_is_reported_and_not_changed(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"state\"}", "\"paused\":false");
    view.paused = true;
    assert_ok("{\"command\":\"state\"}", "\"paused\":true");
    const CombatVec before = game.player;
    assert_error("{\"command\":\"teleport\",\"cell\":[1,1]}", "paused");
    assert_error("{\"command\":\"kill-enemies\",\"target\":\"all\"}", "paused");
    assert_error("{\"command\":\"interact\"}", "paused");
    assert(game.player.x == before.x && game.player.z == before.z && !game.harness.assisted);
}

static void queue_runs_gameplay_commands(const char *root)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    char path[256], text[HARNESS_MAX_RESULT];
    snprintf(path, sizeof path, "%s/commands/q1-teleport.json", root);
    write_file(path, "{\"command\":\"teleport\",\"cell\":[5,6]}", strlen("{\"command\":\"teleport\",\"cell\":[5,6]}"));
    snprintf(path, sizeof path, "%s/commands/q2-load.json", root);
    write_file(path, "{\"command\":\"load-level\",\"tier\":9}", strlen("{\"command\":\"load-level\",\"tier\":9}"));
    unsigned handled = 0;
    for (unsigned i = 0; i < 4; ++i)
        handled += harness_poll(root, &host);
    assert(handled == 2);
    snprintf(path, sizeof path, "%s/results/q1-teleport.json", root);
    read_file(path, text, sizeof text);
    assert(game.player.x == 44 && game.player.z == 52);
    snprintf(path, sizeof path, "%s/done/q1-teleport.json", root);
    assert(access(path, F_OK) == 0);
    snprintf(path, sizeof path, "%s/results/q1-teleport.json", root);
    read_file(path, text, sizeof text);
    assert(strstr(text, "\"command\":\"teleport\"") && strstr(text, "\"ok\":true"));
    snprintf(path, sizeof path, "%s/rejected/q2-load.json", root);
    assert(access(path, F_OK) == 0);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    rejects_malformed_unknown_and_oversized_commands();
    state_reports_the_run();
    queue_answers_each_command_and_survives_junk(argv[1]);
    queue_polls_a_bounded_number_of_commands_per_call(argv[1]);
    rejects_bad_argument_types_and_shapes();
    commands_need_a_run();
    a_paused_run_is_reported_and_not_changed();
    teleport_moves_the_player_by_position_or_cell_and_refuses_what_the_game_would();
    desert_teleport_takes_world_positions_and_has_no_cells();
    teleport_refused_commands_leave_the_run_unlabeled();
    invulnerable_blocks_enemy_damage_until_vulnerable();
    invulnerable_survives_a_lethal_hit_and_a_new_run_clears_it();
    spawns_off_stops_new_enemies_and_on_restores_them();
    spawns_off_also_stops_the_final_swarm();
    freeze_stops_the_simulation_until_resume();
    unsent_commands_leave_the_simulation_identical();
    graveyard_enemy_kinds_are_reported();
    kill_enemies_uses_the_game_kill_rules();
    kill_enemies_bosses_runs_the_boss_defeat_rules();
    interact_reports_what_the_game_would_do();
    interact_takes_the_stage_portal_through_the_host();
    dismiss_levelup_picks_an_offer_or_reports_no_dialog();
    load_level_starts_a_run_for_a_character_tier_and_stage();
    load_level_picks_the_map_by_the_pc_map_number();
    interact_starts_an_encounter_when_the_player_stands_at_it();
    load_level_refuses_what_the_preview_lacks();
    chests_are_reported_opened_and_taken();
    pots_are_reported_and_broken();
    pressed_shrines_are_reported_used_and_chosen();
    shrines_are_reported_charged_and_chosen();
    survives_every_truncation_of_every_command();
    queue_runs_gameplay_commands(argv[1]);
    return 0;
}
