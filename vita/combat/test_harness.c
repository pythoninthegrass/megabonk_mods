#include "harness.h"
#include "combat_internal.h"

#include <assert.h>
#include <dirent.h>
#include <math.h>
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

static void pool_enemy_kinds_are_reported(void)
{
    static const struct {
        CombatEnemyKind kind;
        const char *name;
    } kinds[] = {
        {COMBAT_ENEMY_ZOMBIE, "zombie"}, {COMBAT_ENEMY_HEAD, "head"},
        {COMBAT_ENEMY_SKELETON, "skeleton"}, {COMBAT_ENEMY_GHOUL, "ghoul"},
        {COMBAT_ENEMY_SKELETON_ARMORED, "skeleton-armored"},
        {COMBAT_ENEMY_SLIME, "slime"},
        {COMBAT_ENEMY_BEE, "bee"},
        {COMBAT_ENEMY_BOOMER_SPIDER, "boomer-spider"},
        {COMBAT_ENEMY_GOLEM, "golem"},
        {COMBAT_ENEMY_GOBLIN_TANK, "goblin-tank"},
        {COMBAT_ENEMY_MINIBOSS_GOLEM, "miniboss-golem"},
        {COMBAT_ENEMY_MINIBOSS_PIG, "miniboss-pig"},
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
    clear_enemies();
    for (unsigned i = 0; i < 5; ++i)
        add_enemy(game.player, 10, kinds[i].kind);
    assert_ok("{\"command\":\"kill-enemies\",\"target\":\"all\"}", "\"truncated\":false");
    for (unsigned i = 0; i < 5; ++i) {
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
    for (unsigned i = 0; i < 20; ++i)
        add_enemy(game.player, 5, COMBAT_ENEMY_NORMAL);
    const unsigned live = game.live;
    const unsigned kills = game.kills;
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
    assert(game.phase == COMBAT_PLAY && !game.boss_spawned && !game.boss_defeated);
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

static void refuses(const char *json, const char *fragment)
{
    static Combat before;
    before = game;
    assert_error(json, fragment);
    assert(!memcmp(&before, &game, sizeof game));
}

static void gold_is_read_and_set_without_moving_counters(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    game.gold = 12.5f;
    assert_ok("{\"command\":\"gold\"}", "\"before\":12,\"after\":12,\"assisted\":false");
    assert(game.gold == 12.5f);
    static unsigned stats[RUN_STAT_COUNT];
    memcpy(stats, game.run_stats, sizeof stats);
    assert_ok("{\"command\":\"gold\",\"amount\":16777216}", "\"before\":12,\"after\":16777216,\"assisted\":true");
    assert(game.gold == 16777216 && !memcmp(stats, game.run_stats, sizeof stats));
    assert_ok("{\"command\":\"gold\",\"amount\":0}", "\"after\":0");
    refuses("{\"command\":\"gold\",\"amount\":-1}", "'amount' must be");
    refuses("{\"command\":\"gold\",\"amount\":16777217}", "'amount' must be");
    refuses("{\"command\":\"gold\",\"amount\":\"max\"}", "'amount' must be");
    refuses("{\"command\":\"gold\",\"amount\":1.5}", "'amount' must be");
}

static void items_are_read_raised_and_lowered_by_name(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    const char *name = loot_item(ITEM_Beer)->name;
    char json[128], expected[128];
    snprintf(json, sizeof json, "{\"command\":\"item\",\"name\":\"%s\"}", name);
    snprintf(expected, sizeof expected, "\"item\":\"%s\",\"before\":0,\"after\":0,\"assisted\":false", name);
    assert_ok(json, expected);
    combat_refresh_items(&game, true);
    const UpgradeState plain = game.upgrades;
    assert_ok("{\"command\":\"item\",\"name\":\"BEER\",\"amount\":3}", "\"before\":0,\"after\":3,\"assisted\":true");
    assert(game.items[ITEM_Beer] == 3 && memcmp(&plain, &game.upgrades, sizeof plain));
    static Combat granted;
    granted = game;
    begin(COMBAT_CHARACTER_OOFIE, 0);
    for (unsigned i = 0; i < 3; ++i)
        combat_grant_item(&game, ITEM_Beer);
    assert(game.max_health == granted.max_health && !memcmp(&game.upgrades, &granted.upgrades, sizeof plain));
    assert_ok("{\"command\":\"item\",\"name\":\"beer\",\"amount\":1}", "\"before\":3,\"after\":1");
    assert_ok("{\"command\":\"item\",\"name\":\"beer\",\"amount\":0}", "\"before\":1,\"after\":0");
    assert(!memcmp(&plain, &game.upgrades, sizeof plain));
    assert_ok("{\"command\":\"item\",\"name\":\"beer\",\"amount\":99}", "\"after\":99");
    refuses("{\"command\":\"item\"}", "'name' must be");
    refuses("{\"command\":\"item\",\"name\":\"\"}", "unknown item");
    refuses("{\"command\":\"item\",\"name\":\"Nonsense\",\"amount\":1}", "unknown item 'Nonsense'");
    refuses("{\"command\":\"item\",\"name\":\"beer\",\"amount\":100}", "'amount' must be");
    refuses("{\"command\":\"item\",\"name\":\"beer\",\"amount\":-1}", "'amount' must be");
}

static void xp_opens_the_normal_level_up_menu(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"xp\",\"amount\":1}", "\"amount\":1,\"level\":1,\"menuOpen\":false,\"assisted\":true");
    assert(game.xp == 1 && game.phase == COMBAT_PLAY);
    view.choice = 2;
    view.banishing = view.banish_refused = true;
    assert_ok("{\"command\":\"xp\",\"amount\":30}", "\"level\":1,\"menuOpen\":true");
    assert(game.phase == COMBAT_UPGRADE && game.offer_count == UPGRADE_OFFERS && game.upgrades.pc_level == 2);
    assert(!view.choice && !view.banishing && !view.banish_refused);
    refuses("{\"command\":\"xp\",\"amount\":1}", "not in play");
    begin(COMBAT_CHARACTER_OOFIE, 0);
    refuses("{\"command\":\"xp\"}", "'amount' must be");
    refuses("{\"command\":\"xp\",\"amount\":0}", "'amount' must be");
    refuses("{\"command\":\"xp\",\"amount\":1000001}", "'amount' must be");
    assert_ok("{\"command\":\"xp\",\"amount\":1000000}", "\"menuOpen\":true");
}

static void open_level_up(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"xp\",\"amount\":7}", "\"menuOpen\":true");
    game.offers[0] = (UpgradeOffer){.id = UPGRADE_TOME_DAMAGE};
    game.offers[1] = (UpgradeOffer){.id = UPGRADE_TOME_HEALTH};
    game.offers[2] = (UpgradeOffer){.id = UPGRADE_TOME_SIZE};
}

static void set_offer_replaces_a_level_up_offer(void)
{
    open_level_up();
    assert_ok("{\"command\":\"set-offer\",\"name\":\"luck tome\",\"slot\":1}",
              "\"window\":\"level-up\",\"slot\":1,\"name\":\"Luck Tome\",\"rarity\":\"new\",\"assisted\":true");
    assert(game.offers[1].id == UPGRADE_TOME_LUCK && game.offers[1].modifier_count == 1);
    assert(game.offers[0].id == UPGRADE_TOME_DAMAGE && game.offers[2].id == UPGRADE_TOME_SIZE);
    assert_ok("{\"command\":\"set-offer\",\"name\":\"Sword\",\"rarity\":\"legendary\"}",
              "\"slot\":0,\"name\":\"Sword\",\"rarity\":\"legendary\"");
    assert(game.offers[0].id == UPGRADE_SWORD && game.offers[0].rarity == RARITY_LEGENDARY &&
           game.offers[0].modifier_count == 2);
    assert_ok("{\"command\":\"set-offer\",\"name\":\"Sword\"}", "\"rarity\":\"common\"");
    assert(game.offers[0].rarity == RARITY_COMMON);
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\",\"slot\":2}", "already in slot 0");
    refuses("{\"command\":\"set-offer\",\"name\":\"Armor Tome\",\"rarity\":\"rare\"}", "not owned");
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\",\"rarity\":\"new\"}", "'rarity' must be");
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\",\"rarity\":3}", "'rarity' must be");
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\",\"slot\":3}", "'slot' must be");
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\",\"slot\":-1}", "'slot' must be");
    refuses("{\"command\":\"set-offer\",\"name\":\"Cursed Tome\"}", "unknown upgrade");
    refuses("{\"command\":\"set-offer\"}", "'name' must be");
    game.upgrades.locked |= UINT32_C(1) << UPGRADE_TOME_ARMOR;
    refuses("{\"command\":\"set-offer\",\"name\":\"Armor Tome\"}", "locked");
    game.upgrades.weapon_slots = 1;
    refuses("{\"command\":\"set-offer\",\"name\":\"Axe\"}", "no free slot");
    game.upgrades.level[UPGRADE_SWORD] = UPGRADE_WEAPON_MAX_LEVEL;
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\"}", "max level");
}

static void set_offer_changes_a_chest_item_and_refuses_other_windows(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\"}", "no window");
    game.phase = COMBAT_CHEST;
    game.offered_item = ITEM_Beer;
    assert_ok("{\"command\":\"set-offer\",\"name\":\"beacon\"}",
              "\"window\":\"chest\",\"slot\":null,\"name\":\"Beacon\",\"rarity\":null,\"assisted\":true");
    assert(game.offered_item == ITEM_Beacon);
    refuses("{\"command\":\"set-offer\",\"name\":\"Beer\",\"slot\":0}", "level-up");
    refuses("{\"command\":\"set-offer\",\"name\":\"Beer\",\"rarity\":\"common\"}", "level-up");
    refuses("{\"command\":\"set-offer\",\"name\":\"Sword\"}", "unknown item");
    game.phase = COMBAT_SHRINE;
    refuses("{\"command\":\"set-offer\",\"name\":\"Beer\"}", "shrine");
}

static void dismiss_offers_chooses_like_dismiss_levelup(void)
{
    open_level_up();
    assert_ok("{\"command\":\"dismiss-offers\",\"choice\":1}",
              "\"windowWasOpen\":true,\"window\":\"level-up\",\"action\":\"choose\",\"closed\":true,\"reason\":null,\"assisted\":true");
    assert(game.upgrades.level[UPGRADE_TOME_HEALTH] == 1 && game.level == 2 && game.phase == COMBAT_PLAY);
    open_level_up();
    refuses("{\"command\":\"dismiss-offers\",\"choice\":3}", "out of range");
    refuses("{\"command\":\"dismiss-offers\",\"choice\":-1}", "'choice' must be");
    refuses("{\"command\":\"dismiss-offers\",\"choice\":0,\"skip\":true}", "'choice' or 'skip'");
    refuses("{\"command\":\"dismiss-offers\",\"skip\":1}", "'skip' must be");
}

static void dismiss_offers_closes_without_a_reward(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"dismiss-offers\"}",
              "\"windowWasOpen\":false,\"window\":null,\"action\":null,\"closed\":false,\"reason\":null,\"assisted\":false");
    assert_ok("{\"command\":\"dismiss-offers\",\"skip\":true}", "\"windowWasOpen\":false");
    open_level_up();
    game.skips = 1;
    unsigned levels[UPGRADE_COUNT];
    memcpy(levels, game.upgrades.level, sizeof levels);
    assert_ok("{\"command\":\"dismiss-offers\"}", "\"action\":\"close\",\"closed\":true,\"reason\":null");
    assert(game.phase == COMBAT_PLAY && game.level == 2 && game.skips == 1 &&
           !memcmp(levels, game.upgrades.level, sizeof levels));

    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert_ok("{\"command\":\"xp\",\"amount\":40}", NULL);
    view.choice = 2;
    assert_ok("{\"command\":\"dismiss-offers\"}", "\"closed\":true,\"reason\":\"the next level-up opened\"");
    assert(game.phase == COMBAT_UPGRADE && game.level == 2 && !view.choice);

    begin(COMBAT_CHARACTER_OOFIE, 0);
    game.phase = COMBAT_CHEST;
    game.offered_item = ITEM_Beer;
    assert_ok("{\"command\":\"dismiss-offers\"}", "\"window\":\"chest\",\"action\":\"close\",\"closed\":true");
    assert(game.phase == COMBAT_PLAY && !game.items[ITEM_Beer]);

    begin(COMBAT_CHARACTER_OOFIE, 0);
    game.altar_count = 1;
    game.altars[0] = (CombatAltar){.position = game.player, .kind = ALTAR_BALANCE};
    assert(combat_interact(&game) && game.phase == COMBAT_SHRINE);
    const UpgradeState before = game.upgrades;
    assert_ok("{\"command\":\"dismiss-offers\"}", "\"window\":\"shrine\",\"action\":\"close\",\"closed\":true");
    assert(game.phase == COMBAT_PLAY && !memcmp(&before, &game.upgrades, sizeof before));
}

static void dismiss_offers_skips_only_a_level_up_with_a_charge(void)
{
    open_level_up();
    assert_ok("{\"command\":\"dismiss-offers\",\"skip\":true}", "\"action\":\"skip\",\"closed\":false,\"reason\":\"no skip");
    assert(game.phase == COMBAT_UPGRADE && game.level == 1);
    game.skips = 1;
    assert_ok("{\"command\":\"dismiss-offers\",\"skip\":true}", "\"action\":\"skip\",\"closed\":true,\"reason\":null");
    assert(game.phase == COMBAT_PLAY && game.level == 2 && !game.skips);
    game.phase = COMBAT_CHEST;
    refuses("{\"command\":\"dismiss-offers\",\"skip\":true}", "level-up");
    begin(COMBAT_CHARACTER_OOFIE, 0);
}

static void spawn_enemy_places_a_group_ahead_of_the_camera(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    assert_ok("{\"command\":\"spawns\",\"enabled\":false}", NULL);
    const CombatVec at = game.player;
    view.yaw = 0;
    assert_ok("{\"command\":\"spawn-enemy\",\"name\":\"goblin strong\",\"distance\":2,\"count\":2}",
              "\"name\":\"GoblinStrong\",\"requested\":2,\"spawned\":2,\"enemies\":[{\"id\":");
    assert(strstr(result, "\"assisted\":true") && game.live == 2);
    assert(game.enemies[0].kind == COMBAT_ENEMY_GOBLIN_STRONG && game.enemies[0].hp == CONTENT_ENEMY_GoblinStrong_HP);
    assert(fabsf(game.enemies[0].position.x - (at.x - 0.7f)) < 1e-3f && fabsf(game.enemies[1].position.x - (at.x + 0.7f)) < 1e-3f);
    assert(fabsf(game.enemies[0].position.z - (at.z - 2)) < 1e-3f);
    clear_enemies();
    view.yaw = 90;
    assert_ok("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"lateral\":1}", "\"requested\":1,\"spawned\":1");
    assert(fabsf(game.enemies[0].position.x - (at.x + 3.5f)) < 1e-3f && fabsf(game.enemies[0].position.z - (at.z + 1)) < 1e-3f);
}

static void spawn_enemy_skips_refused_spots_and_full_fields(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    game.player = (CombatVec){forest_center_x(0), forest_center_z(0)};
    view.yaw = 0;
    assert_ok("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"distance\":30,\"lateral\":-30,\"count\":20}",
              "\"requested\":20,\"spawned\":0,\"enemies\":[],\"assisted\":false");
    assert(game.live == 0);
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    for (unsigned i = 0; i + 1 < COMBAT_CAPACITY; ++i)
        add_enemy(game.player, 5, COMBAT_ENEMY_NORMAL);
    assert_ok("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"distance\":0.5,\"count\":2}", "\"requested\":2,\"spawned\":1");
    assert(game.live == COMBAT_CAPACITY);
    refuses("{\"command\":\"spawn-enemy\"}", "'name' must be");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Nobody\"}", "unknown enemy 'Nobody'");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Ent1\"}", "stage boss");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"GhostKing\"}", "stage boss");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Bandit\"}", "the preview lacks");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"count\":21}", "'count' must be");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"count\":0}", "'count' must be");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"distance\":0}", "'distance' must be");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"distance\":30.5}", "'distance' must be");
    refuses("{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"lateral\":-31}", "'lateral' must be");
}

static void every_kind_but_the_stage_boss_spawns_by_its_content_id(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    for (unsigned kind = 0; kind < COMBAT_ENEMY_KIND_COUNT; ++kind) {
        const char *id = combat_harness_kind_id((CombatEnemyKind)kind);
        assert(!id == (kind == COMBAT_ENEMY_BOSS));
        if (!id)
            continue;
        char json[128];
        clear_enemies();
        snprintf(json, sizeof json, "{\"command\":\"spawn-enemy\",\"name\":\"%s\",\"distance\":0.5}", id);
        assert_ok(json, "\"spawned\":1");
        assert(game.enemies[0].kind == kind && game.enemies[0].hp);
    }
}

static void damage_takes_health_through_the_normal_reactions(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    const unsigned health = game.health;
    game.shield = 10;
    char expected[160];
    snprintf(expected, sizeof expected, "\"requestedDamage\":7,\"actualDamage\":7,\"healthBefore\":%u,\"healthAfter\":%u,"
             "\"blocked\":false,\"reason\":null,\"assisted\":true", health, health - 7);
    assert_ok("{\"command\":\"damage\",\"amount\":7}", expected);
    assert(game.health == health - 7 && game.shield == 10 && game.hurt && game.phase == COMBAT_PLAY);
    assert_ok("{\"command\":\"damage\",\"amount\":99}", NULL);
    assert_ok("{\"command\":\"damage\",\"amount\":99}", NULL);
    assert(game.health == 1 && game.phase == COMBAT_PLAY);
    assert_ok("{\"command\":\"damage\",\"amount\":5}", "\"actualDamage\":0,\"healthBefore\":1,\"healthAfter\":1,"
              "\"blocked\":true,\"reason\":\"nonlethal-floor\"");
    assert_ok("{\"command\":\"damage\",\"amount\":5,\"nonlethal\":false}", "\"actualDamage\":1,\"healthBefore\":1,\"healthAfter\":0");
    assert(game.phase == COMBAT_DEFEAT);
    refuses("{\"command\":\"damage\",\"amount\":5}", "not in play");
}

static void damage_respects_invulnerable_and_the_hit_window(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    const unsigned health = game.health;
    game.hit_cooldown = 9;
    assert_ok("{\"command\":\"damage\",\"amount\":5}", "\"blocked\":true,\"reason\":\"damage-cooldown\",\"assisted\":false");
    game.hit_cooldown = 0;
    game.harness.invulnerable = true;
    assert_ok("{\"command\":\"damage\",\"amount\":5}", "\"blocked\":true,\"reason\":\"invulnerable\"");
    assert(game.health == health && !game.hurt);
    game.harness.invulnerable = false;
    game.items[ITEM_ZaWarudo] = 1;
    game.health = 3;
    assert_ok("{\"command\":\"damage\",\"amount\":5,\"nonlethal\":false}", "\"actualDamage\":3,\"healthBefore\":3");
    assert(game.phase == COMBAT_PLAY && game.health == game.max_health && !game.items[ITEM_ZaWarudo]);
    refuses("{\"command\":\"damage\"}", "'amount' must be");
    refuses("{\"command\":\"damage\",\"amount\":0}", "'amount' must be");
    refuses("{\"command\":\"damage\",\"amount\":100}", "'amount' must be");
    refuses("{\"command\":\"damage\",\"amount\":5,\"nonlethal\":\"no\"}", "'nonlethal' must be");
}

static void enemies_are_listed_nearest_first_with_the_tick_values(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    assert_ok("{\"command\":\"enemies\"}", "\"total\":0,\"truncated\":false,\"enemies\":[],\"assisted\":false");
    add_enemy((CombatVec){game.player.x + 3, game.player.z}, 7, COMBAT_ENEMY_GOBLIN_STRONG);
    add_enemy((CombatVec){game.player.x + 1, game.player.z}, 5, COMBAT_ENEMY_NORMAL);
    char expected[256];
    snprintf(expected, sizeof expected, "\"total\":2,\"truncated\":false,\"enemies\":[{\"id\":%u,\"name\":\"Goblin\","
             "\"position\":[%.2f,%.2f],\"distance\":1.00,\"hp\":5,\"damage\":%d,\"speed\":5.00}", game.forest_enemy_id[1],
             game.player.x + 1, game.player.z, CONTENT_ENEMY_Goblin_DAMAGE);
    assert_ok("{\"command\":\"enemies\"}", expected);
    assert(!game.harness.assisted);
    assert_ok("{\"command\":\"enemies\",\"limit\":1}", "\"total\":2,\"truncated\":true");
    assert(!strstr(result, "GoblinStrong"));
    assert_ok("{\"command\":\"enemies\",\"name\":\"goblinstrong\"}", "\"total\":1,\"truncated\":false,\"enemies\":[{");
    assert(strstr(result, "\"distance\":3.00,\"hp\":7"));
    assert_ok("{\"command\":\"enemies\",\"name\":\"Ent1\"}", "\"total\":0");
    refuses("{\"command\":\"enemies\",\"name\":\"Nobody\"}", "unknown enemy");
    refuses("{\"command\":\"enemies\",\"name\":4}", "'name' must be");
    refuses("{\"command\":\"enemies\",\"limit\":0}", "'limit' must be");
    refuses("{\"command\":\"enemies\",\"limit\":9}", "'limit' must be");
}

static void enemies_name_the_stage_boss_and_report_its_step(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 1);
    clear_enemies();
    game.player = game.spawner;
    assert(combat_interact(&game) && game.boss_spawned);
    char expected[64];
    snprintf(expected, sizeof expected, "\"damage\":%d,\"speed\":7.31", CONTENT_ENEMY_Ent1_DAMAGE);
    assert_ok("{\"command\":\"enemies\",\"name\":\"ent1\"}", "\"name\":\"Ent1\"");
    assert(strstr(result, expected));
    view.map = PROGRESS_MAP_GRAVEYARD;
    view.tier = 0;
    host_start_run(&view, NULL);
    clear_enemies();
    add_enemy((CombatVec){game.player.x + 2, game.player.z}, 9, COMBAT_ENEMY_ZOMBIE);
    snprintf(expected, sizeof expected, "\"speed\":%.2f", CONTENT_ENEMY_Zombie_SPEED);
    assert_ok("{\"command\":\"enemies\"}", expected);
    const CombatVec before = game.enemies[0].position;
    assert_ok("{\"command\":\"spawns\",\"enabled\":false}", NULL);
    game.weapon_count = 0;
    combat_tick(&game, (CombatInput){0});
    const float moved = hypotf(game.enemies[0].position.x - before.x, game.enemies[0].position.z - before.z);
    assert(fabsf(moved * COMBAT_HZ * COMBAT_PC_UNITS_PER_WORLD_UNIT - CONTENT_ENEMY_Zombie_SPEED) < 0.01f);
}

static void the_largest_listings_fit_the_result(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    clear_enemies();
    game.forest_enemy_serial = UINT32_MAX - 30;
    assert_ok("{\"command\":\"spawn-enemy\",\"name\":\"MinibossGolemSand\",\"distance\":0.5,\"count\":20}", "\"requested\":20");
    assert(strlen(result) < HARNESS_MAX_RESULT);
    clear_enemies();
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        add_enemy((CombatVec){-1234.56f, -1234.56f}, UINT32_MAX, COMBAT_ENEMY_MINIBOSS_GOLEM_SAND);
        game.forest_enemy_id[i] = UINT32_MAX;
    }
    assert_ok("{\"command\":\"enemies\"}", "\"truncated\":true");
    assert(strlen(result) < HARNESS_MAX_RESULT);
}

static const char *const SETUP_COMMANDS[] = {
    "{\"command\":\"gold\",\"amount\":50}",
    "{\"command\":\"item\",\"name\":\"Beer\",\"amount\":2}",
    "{\"command\":\"xp\",\"amount\":7}",
    "{\"command\":\"set-offer\",\"name\":\"Sword\",\"slot\":1,\"rarity\":\"epic\"}",
    "{\"command\":\"dismiss-offers\",\"choice\":1}",
    "{\"command\":\"dismiss-offers\",\"skip\":true}",
    "{\"command\":\"spawn-enemy\",\"name\":\"Goblin\",\"distance\":2.5,\"count\":3,\"lateral\":-1}",
    "{\"command\":\"damage\",\"amount\":5,\"nonlethal\":false}",
    "{\"command\":\"timescale\",\"value\":4}",
    "{\"command\":\"enemies\",\"name\":\"Goblin\",\"limit\":3}",
};
enum { SETUP_COMMAND_COUNT = sizeof SETUP_COMMANDS / sizeof *SETUP_COMMANDS };

static void setup_commands_need_a_live_unpaused_run(void)
{
    for (unsigned i = 0; i < SETUP_COMMAND_COUNT; ++i) {
        begin(COMBAT_CHARACTER_OOFIE, 0);
        view.paused = true;
        refuses(SETUP_COMMANDS[i], "paused");
        view.paused = false;
        view.screen = SCREEN_TITLE;
        refuses(SETUP_COMMANDS[i], "no run");
        view.screen = SCREEN_RUN;
        game.phase = COMBAT_DEFEAT;
        assert_error(SETUP_COMMANDS[i], "");
        game.phase = COMBAT_EXITED;
        assert_error(SETUP_COMMANDS[i], "");
    }
}

static void timescale_is_bounded_and_ends_with_the_run(void)
{
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert(harness_scaled_time(&game, 16667) == 16667);
    assert_ok("{\"command\":\"timescale\",\"value\":1}", "\"value\":1,\"assisted\":false");
    assert_ok("{\"command\":\"timescale\",\"value\":10}", "\"value\":10,\"assisted\":true");
    assert(harness_scaled_time(&game, 16667) == 166670);
    refuses("{\"command\":\"timescale\"}", "'value' must be");
    refuses("{\"command\":\"timescale\",\"value\":0}", "'value' must be");
    refuses("{\"command\":\"timescale\",\"value\":11}", "'value' must be");
    refuses("{\"command\":\"timescale\",\"value\":2.5}", "'value' must be");
    begin(COMBAT_CHARACTER_OOFIE, 0);
    assert(harness_scaled_time(&game, 1000) == 1000);
}

// Plays one seeded run to a tick count in frames of 16.667 ms and returns the frames it took.
static unsigned play_scaled(unsigned value, unsigned ticks, Combat *out)
{
    begin(COMBAT_CHARACTER_FOX, 1);
    char json[64];
    snprintf(json, sizeof json, "{\"command\":\"timescale\",\"value\":%u}", value);
    assert_ok(json, NULL);
    assert_ok("{\"command\":\"invulnerable\"}", NULL);
    unsigned accumulator = 0, frames = 0;
    for (; game.run_ticks < ticks; ++frames)
        for (accumulator += harness_scaled_time(&game, 16667) * COMBAT_HZ; accumulator >= 1000000 && game.run_ticks < ticks;
             accumulator -= 1000000) {
            if (game.phase == COMBAT_UPGRADE || game.phase == COMBAT_SHRINE)
                combat_choose(&game, 0);
            combat_tick(&game, (CombatInput){.move = {1, 0.5f}});
        }
    *out = game;
    out->harness.timescale = 0;
    return frames;
}

static void a_seeded_run_is_the_same_at_any_timescale(void)
{
    static Combat plain, fast;
    const unsigned slow_frames = play_scaled(1, 3600, &plain), fast_frames = play_scaled(8, 3600, &fast);
    assert(plain.kills && !memcmp(&plain, &fast, sizeof plain));
    assert(slow_frames >= 3500 && fast_frames <= slow_frames / 7);
}

static void survives_every_truncation(const char *const *commands, unsigned count)
{
    for (unsigned c = 0; c < count; ++c) {
        const size_t full = strlen(commands[c]);
        for (size_t length = 0; length <= full; ++length) {
            begin(COMBAT_CHARACTER_OOFIE, 1);
            char *exact = malloc(length ? length : 1);
            assert(exact);
            memcpy(exact, commands[c], length);
            harness_execute(&host, exact, length, result, sizeof result);
            assert(strlen(result) < HARNESS_MAX_RESULT);
            free(exact);
        }
    }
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
    survives_every_truncation(COMMANDS, sizeof COMMANDS / sizeof *COMMANDS);
    survives_every_truncation(SETUP_COMMANDS, SETUP_COMMAND_COUNT);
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
    pool_enemy_kinds_are_reported();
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
    gold_is_read_and_set_without_moving_counters();
    items_are_read_raised_and_lowered_by_name();
    xp_opens_the_normal_level_up_menu();
    set_offer_replaces_a_level_up_offer();
    set_offer_changes_a_chest_item_and_refuses_other_windows();
    dismiss_offers_chooses_like_dismiss_levelup();
    dismiss_offers_closes_without_a_reward();
    dismiss_offers_skips_only_a_level_up_with_a_charge();
    spawn_enemy_places_a_group_ahead_of_the_camera();
    spawn_enemy_skips_refused_spots_and_full_fields();
    every_kind_but_the_stage_boss_spawns_by_its_content_id();
    damage_takes_health_through_the_normal_reactions();
    damage_respects_invulnerable_and_the_hit_window();
    enemies_are_listed_nearest_first_with_the_tick_values();
    enemies_name_the_stage_boss_and_report_its_step();
    the_largest_listings_fit_the_result();
    setup_commands_need_a_live_unpaused_run();
    timescale_is_bounded_and_ends_with_the_run();
    a_seeded_run_is_the_same_at_any_timescale();
    survives_every_truncation_of_every_command();
    queue_runs_gameplay_commands(argv[1]);
    return 0;
}
