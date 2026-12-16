#include "harness.h"

#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char result[HARNESS_MAX_RESULT];

static bool run(const Combat *game, const CombatView *view, const char *json)
{
    return harness_execute(game, view, json, strlen(json), result, sizeof result);
}

static void assert_error(const Combat *game, const CombatView *view, const char *json, const char *fragment)
{
    assert(!run(game, view, json));
    assert(strstr(result, "\"ok\":false"));
    assert(strstr(result, fragment));
}

static void rejects_malformed_unknown_and_oversized_commands(void)
{
    Combat game = {0};
    CombatView view = {0};
    combat_start_forest_tier(&game, 495261, &COMBAT_SIR_OOFIE, 0);
    assert_error(&game, &view, "", "empty");
    assert_error(&game, &view, "not json", "malformed");
    assert_error(&game, &view, "[]", "malformed");
    assert_error(&game, &view, "{\"command\":", "malformed");
    assert_error(&game, &view, "{\"command\":\"state\"", "malformed");
    assert_error(&game, &view, "{\"command\":\"state\"} trailing", "malformed");
    assert_error(&game, &view, "{\"other\":1}", "missing string field 'command'");
    assert_error(&game, &view, "{\"command\":7}", "missing string field 'command'");
    assert_error(&game, &view, "{\"command\":\"explode\"}", "unknown command 'explode'");
    assert_error(&game, &view, "{\"command\":\"un\\u0000known\"}", "unknown command");

    char deep[HARNESS_MAX_COMMAND];
    memset(deep, '[', sizeof deep);
    deep[sizeof deep - 1] = 0;
    assert_error(&game, &view, deep, "malformed");

    char oversized[HARNESS_MAX_COMMAND + 64];
    memset(oversized, 'a', sizeof oversized);
    memcpy(oversized, "{\"command\":\"state\",\"pad\":\"", 25);
    oversized[sizeof oversized - 2] = '"';
    oversized[sizeof oversized - 1] = '}';
    assert(!harness_execute(&game, &view, oversized, sizeof oversized, result, sizeof result));
    assert(strstr(result, "too large"));

    char name[300];
    memset(name, 'x', sizeof name);
    name[sizeof name - 1] = 0;
    char json[400];
    snprintf(json, sizeof json, "{\"command\":\"%s\"}", name);
    assert(!run(&game, &view, json));
    assert(strlen(result) < HARNESS_MAX_RESULT);
}

static void state_reports_the_run(void)
{
    Combat game = {0};
    CombatView view = {.screen = SCREEN_RUN};
    combat_start_forest_tier(&game, 495261, &COMBAT_SIR_OOFIE, 2);
    game.player = (CombatVec){1.5f, -2.25f};
    game.spawner = (CombatVec){10, 20.5f};
    game.shield = 3;
    game.live = 4;
    game.boss_spawned = true;
    game.portal_open = true;
    assert(run(&game, &view, " { \"command\" : \"state\" , \"ignored\" : [1, {\"a\": \"}\"}] } "));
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
    Combat game = {0};
    CombatView view = {0};
    combat_start_forest_tier(&game, 495261, &COMBAT_SIR_OOFIE, 0);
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
        handled += harness_poll(root, &game, &view);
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
    assert(harness_poll(root, &game, &view) == 0);
}

static void queue_polls_a_bounded_number_of_commands_per_call(const char *root)
{
    Combat game = {0};
    CombatView view = {0};
    combat_start_forest_tier(&game, 495261, &COMBAT_SIR_OOFIE, 0);
    char path[256];
    for (unsigned i = 0; i < HARNESS_POLL_BUDGET + 3; ++i) {
        snprintf(path, sizeof path, "%s/commands/b%03u-state.json", root, i);
        write_file(path, "{\"command\":\"state\"}", 19);
    }
    assert(harness_poll(root, &game, &view) == HARNESS_POLL_BUDGET);
    assert(harness_poll(root, &game, &view) == 3);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    rejects_malformed_unknown_and_oversized_commands();
    state_reports_the_run();
    queue_answers_each_command_and_survives_junk(argv[1]);
    queue_polls_a_bounded_number_of_commands_per_call(argv[1]);
    return 0;
}
