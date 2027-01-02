#include "harness.h"

#include <assert.h>
#include <string.h>

static Combat game;
static CombatView view;
static char result[HARNESS_MAX_RESULT];

static void start_run(CombatView *target, const uint32_t *seed)
{
    combat_start_forest(&game, seed ? *seed : 495261);
    target->screen = SCREEN_RUN;
}

static void interact(CombatView *target)
{
    (void)target;
}

int main(void)
{
    static const char *const COMMANDS[] = {
        "{\"command\":\"gold\"}", "{\"command\":\"item\",\"name\":\"Beer\"}", "{\"command\":\"xp\",\"amount\":7}",
        "{\"command\":\"set-offer\",\"name\":\"Sword\"}", "{\"command\":\"dismiss-offers\"}",
        "{\"command\":\"spawn-enemy\",\"name\":\"Goblin\"}", "{\"command\":\"damage\",\"amount\":5}",
        "{\"command\":\"timescale\",\"value\":2}", "{\"command\":\"enemies\"}",
    };
    static Combat before;
    const HarnessHost host = {&game, &view, start_run, interact};
    start_run(&view, NULL);
    before = game;
    for (unsigned i = 0; i < sizeof COMMANDS / sizeof *COMMANDS; ++i) {
        assert(!harness_execute(&host, COMMANDS[i], strlen(COMMANDS[i]), result, sizeof result));
        assert(strstr(result, "\"error\":\"unsupported: needs the offline build\""));
        assert(!memcmp(&before, &game, sizeof game));
    }
    assert(harness_scaled_time(&game, 16667) == 16667);
    assert(harness_execute(&host, "{\"command\":\"state\"}", 19, result, sizeof result));
    return 0;
}
