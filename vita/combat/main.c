#include "render.h"
#include "camera.h"
#include "sweep.h"
#include "sprite_budget.h"
#ifdef COMBAT_OFFLINE
#include "quests.h"
#include "unlocks.h"
#include "shop.h"
#endif

#ifdef COMBAT_FOREST_RUN
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define COMBAT_RUNTIME_NAME FOREST_APP_NAME
#else
#define COMBAT_RUNTIME_NAME "combat-runtime"
#endif

#ifdef COMBAT_DESKTOP
#include "desktop.h"
#else
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#endif
#ifdef COMBAT_RUNTIME
#include "runtime.h"
#include <vr/vr_platform.h>
#define BUTTON(name) VR_BTN_##name
#define BUTTON_TURN_LEFT VR_BTN_L
#define BUTTON_TURN_RIGHT VR_BTN_R
#define BUTTON_JUMP VR_BTN_CROSS
#else
#define BUTTON(name) SCE_CTRL_##name
#define BUTTON_TURN_LEFT SCE_CTRL_LTRIGGER
#define BUTTON_TURN_RIGHT SCE_CTRL_RTRIGGER
#define BUTTON_JUMP SCE_CTRL_CROSS
#endif
#ifdef COMBAT_HARNESS
#include "harness.h"
#endif
#ifdef COMBAT_SPRITE_PROBE
#include "sprite_probe_vita.h"
#endif
#ifdef COMBAT_PROFILE_PHASES
#include "profile_timing.h"
ProfileTiming profile_timing;
#endif

enum { TICK_UNITS = 1000000, COUNT_STEP = 24 };

#ifndef COMBAT_DESKTOP
unsigned int _newlib_heap_size_user = COMBAT_HEAP_BYTES;
#endif

static Combat game;
static unsigned accumulator;

static uint64_t clock_us(void)
{
#ifdef COMBAT_DESKTOP
    return vr_time_us();
#else
    return sceKernelGetProcessTimeWide();
#endif
}

#ifdef COMBAT_FOREST_RUN
static bool progress_path(char *path, size_t size)
{
#ifdef COMBAT_DESKTOP
    const char *home = getenv("HOME");
    if (!home || !*home)
        return false;
#ifdef COMBAT_OFFLINE
    int n = snprintf(path, size, "%s/." FOREST_APP_NAME "-progress", home);
#else
    int n = snprintf(path, size, "%s/.megabonk-vita-forest-progress", home);
#endif
#else
    int n = snprintf(path, size, "ux0:data/%s/progress", COMBAT_RUNTIME_NAME);
#endif
    return n > 0 && (size_t)n < size;
}

void combat_view_load_progress(CombatView *view)
{
    char path[768];
    if (progress_path(path, sizeof path))
        forest_progress_load(path, &view->progress);
}

#ifdef COMBAT_OFFLINE
bool combat_view_can_enter(const CombatView *view)
{
#ifdef COMBAT_HARNESS
    (void)view;
    return true;
#else
    return forest_progress_slice_unlocked(&view->progress, view->map, view->tier) &&
           unlock_row(&view->progress, UNLOCK_TAB_CHARACTERS, view->character).state == CONTENT_OWNED;
#endif
}

static bool store_offline_progress(CombatView *view, const ForestProgress *progress)
{
    char path[768];
    view->save_failed = !progress_path(path, sizeof path) || !forest_progress_store_offline(path, progress);
    if (!view->save_failed)
        view->progress_dirty = false;
    return !view->save_failed;
}

static void remember_progress_flag(CombatView *view, uint32_t flag)
{
    if (!(view->progress.flags & flag)) {
        view->progress.flags |= flag;
        store_offline_progress(view, &view->progress);
    }
}
#endif

static void start_forest_run_seeded(const CombatView *view, uint32_t seed)
{
#ifdef COMBAT_OFFLINE
    combat_start_slice(&game, seed, COMBAT_CHARACTERS[view->character], view->map, view->tier);
    game.past_runs = view->progress.runs;
    game.luck_tome_done = forest_progress_value(&view->progress, PROGRESS_QUEST, "a_luckTome") & PROGRESS_QUEST_DONE;
    game.upgrades.locked = unlock_locked_upgrades(&view->progress);
    game.upgrades.weapon_slots = unlock_weapon_slots(&view->progress);
    game.upgrades.tome_slots = shop_tome_slots(&view->progress);
    game.upgrades.silver_addition = shop_silver_addition(&view->progress);
    const ShopCharges charges = shop_charges(&view->progress);
    game.refreshes = charges.refreshes;
    game.skips = charges.skips;
    game.banishes = charges.banishes;
    game.next_silver_tick = (unsigned)ceilf(view->silver_wait * COMBAT_HZ);
#else
    (void)view;
    combat_start_forest(&game, seed);
#endif
#ifndef COMBAT_DESKTOP
    sweep_forest_begin();
#endif
}

static void start_forest_run(const CombatView *view)
{
    start_forest_run_seeded(view, (uint32_t)clock_us());
}

#ifdef COMBAT_OFFLINE
static void keep_silver_wait(CombatView *view)
{
    const unsigned ticks = game.next_silver_tick > game.run_ticks ? game.next_silver_tick - game.run_ticks : 0;
    view->silver_wait = (float)ticks / COMBAT_HZ;
}
#endif

static void save_run(CombatView *view)
{
#ifdef COMBAT_OFFLINE
    keep_silver_wait(view);
    const bool cleared = game.boss_defeated && game.stage == game.tier;
    view->progress.flags |= forest_progress_run_clear_flag(game.map, game.tier, game.stage, game.boss_defeated);
    forest_progress_add_silver(&view->progress, game.silver);
#else
    const bool cleared = game.phase == COMBAT_EXITED;
#endif
    forest_progress_record(&view->progress, cleared, game.kills, game.level);
#ifdef COMBAT_OFFLINE
    game.run_stats[RUN_STAT_DEATHS] += game.phase == COMBAT_DEFEAT;
    quests_flush(&view->progress, &game);
    store_offline_progress(view, &view->progress);
#else
    char path[768];
    view->save_failed = !progress_path(path, sizeof path) || !forest_progress_store(path, &view->progress);
#endif
}
#endif

static void choose_benchmark(CombatView *view, uint32_t pressed)
{
    if ((pressed & BUTTON(LEFT)) && view->count > COUNT_STEP)
        view->count -= COUNT_STEP;
    if ((pressed & BUTTON(RIGHT)) && view->count < COMBAT_BENCHMARK_MAX)
        view->count += COUNT_STEP;
    if (pressed & BUTTON(UP))
        view->scattered = false;
    if (pressed & BUTTON(DOWN))
        view->scattered = true;
    if (pressed & BUTTON(CIRCLE)) {
        view->screen = SCREEN_TITLE;
#ifndef COMBAT_DESKTOP
    } else if (pressed & (BUTTON(TRIANGLE) | BUTTON(SQUARE))) {
        if (sweep_start(&game, (pressed & BUTTON(SQUARE)) != 0))
            view->screen = SCREEN_RUN;
#endif
    } else if ((pressed & BUTTON(CROSS)) && combat_benchmark(&game, view->count, view->scattered)) {
        sweep_cancel();
        view->screen = SCREEN_RUN;
    }
}

#ifdef COMBAT_OFFLINE
// Called right after whatever raised the events, so each condition reads the state at that moment.
static void apply_quests(CombatView *view)
{
    if (game.quest_events && quests_apply(&view->progress, &game))
        view->progress_dirty = true;
}

// A save point: the run's counts join the saved stats.
static void flush_quests(CombatView *view)
{
    if (quests_flush(&view->progress, &game))
        view->progress_dirty = true;
}
#endif

#ifdef COMBAT_OFFLINE
enum { PAUSE_RESUME, PAUSE_QUIT };

// Opening the panel is a save point, as pausing is on the PC.
static void open_pause(CombatView *view)
{
    view->paused = true;
    view->pause_choice = PAUSE_RESUME;
    flush_quests(view);
    if (view->progress_dirty)
        store_offline_progress(view, &view->progress);
}

// Keeps what the PC keeps on leaving a run; only the run's end writes a record.
static void quit_run(CombatView *view)
{
#ifndef COMBAT_DESKTOP
    sweep_forest_end(&game);
#endif
    forest_progress_add_silver(&view->progress, game.silver);
    keep_silver_wait(view);
    flush_quests(view);
    store_offline_progress(view, &view->progress);
    view->paused = false;
    view->screen = SCREEN_TITLE;
    combat_start(&game);
}

static void press_pause_panel(CombatView *view, uint32_t pressed)
{
    if (pressed & BUTTON(CIRCLE)) {
        view->paused = false;
        return;
    }
    if (pressed & BUTTON(UP))
        view->pause_choice = PAUSE_RESUME;
    if (pressed & BUTTON(DOWN))
        view->pause_choice = PAUSE_QUIT;
    if (!(pressed & BUTTON(CROSS)))
        return;
    if (view->pause_choice == PAUSE_QUIT)
        quit_run(view);
    else
        view->paused = false;
}
#endif

#ifdef COMBAT_OFFLINE
static void open_list(CombatView *view, CombatScreen screen)
{
    view->screen = screen;
    view->list_row = 0;
    view->unlock_tab = UNLOCK_TAB_CHARACTERS;
}

static void move_cursor(CombatView *view, uint32_t pressed, unsigned count)
{
    if ((pressed & BUTTON(UP)) && view->list_row > 0)
        --view->list_row;
    if ((pressed & BUTTON(DOWN)) && view->list_row + 1 < count)
        ++view->list_row;
}

// A claim or purchase only happens once it is saved.
static void press_quests(CombatView *view, uint32_t pressed)
{
    const unsigned count = quest_count();
    move_cursor(view, pressed, count);
    if (pressed & BUTTON(LEFT))
        view->list_row = view->list_row > QUEST_PAGE_ROWS ? view->list_row - QUEST_PAGE_ROWS : 0;
    if (pressed & BUTTON(RIGHT))
        view->list_row = view->list_row + QUEST_PAGE_ROWS < count ? view->list_row + QUEST_PAGE_ROWS : count - 1;
    if (pressed & BUTTON(CIRCLE)) {
        view->screen = SCREEN_TITLE;
    } else if (pressed & BUTTON(CROSS)) {
        ForestProgress updated = view->progress;
        if (quest_claim(&updated, quest_row(&updated, view->list_row).id) && store_offline_progress(view, &updated))
            view->progress = updated;
    }
}

// A purchase or refund only happens once it is saved.
static void press_shop(CombatView *view, uint32_t pressed)
{
    move_cursor(view, pressed, SHOP_ENTRY_COUNT);
    if (pressed & BUTTON(CIRCLE)) {
        view->screen = SCREEN_TITLE;
    } else if (pressed & (BUTTON(CROSS) | BUTTON(TRIANGLE))) {
        ForestProgress updated = view->progress;
        const ShopEntry entry = (ShopEntry)view->list_row;
        const bool changed = pressed & BUTTON(CROSS) ? shop_buy(&updated, entry) : shop_refund(&updated, entry);
        if (changed && store_offline_progress(view, &updated))
            view->progress = updated;
    }
}

static void press_unlocks(CombatView *view, uint32_t pressed)
{
    if ((pressed & BUTTON(LEFT)) && view->unlock_tab > 0) {
        --view->unlock_tab;
        view->list_row = 0;
    }
    if ((pressed & BUTTON(RIGHT)) && view->unlock_tab + 1 < UNLOCK_SCREEN_TABS) {
        ++view->unlock_tab;
        view->list_row = 0;
    }
    if (view->unlock_tab == SHOP_TAB) {
        press_shop(view, pressed);
        return;
    }
    const UnlockTab tab = (UnlockTab)view->unlock_tab;
    move_cursor(view, pressed, unlock_count(tab));
    if (pressed & BUTTON(CIRCLE)) {
        view->screen = SCREEN_TITLE;
    } else if (pressed & BUTTON(CROSS)) {
        ForestProgress updated = view->progress;
        if (unlock_buy(&updated, tab, view->list_row) && store_offline_progress(view, &updated))
            view->progress = updated;
    }
}
#endif

#ifdef COMBAT_OFFLINE
// The nearest action button the menu shows past `from`, or -1.
static int next_action(int from, int step)
{
    for (int action = from + step; action >= 0 && action < LEVELUP_ACTIONS; action += step)
        if (combat_action_shown(&game, (LevelupAction)action))
            return action;
    return -1;
}

static void confirm_offer(CombatView *view)
{
    if (!view->banishing) {
        if (combat_choose(&game, view->choice))
            view->choice = 0;
        return;
    }
    if (combat_banish(&game, view->choice)) {
        view->choice = 0;
    } else {
        view->banish_refused = true;
        view->choice = game.offer_count + ACTION_BANISH;
    }
    view->banishing = false;
}

static void confirm_action(CombatView *view, LevelupAction action)
{
    if (action == ACTION_REROLL) {
        if (combat_reroll(&game))
            view->choice = game.offer_count + ACTION_REROLL;
    } else if (action == ACTION_SKIP) {
        if (combat_skip(&game))
            view->choice = 0;
    } else if (combat_action_ready(&game, ACTION_BANISH)) {
        view->banishing = true;
        view->choice = 0;
    }
}

// The cursor runs down the offers, then along the row of action buttons.
static void press_level_up(CombatView *view, unsigned pressed)
{
    if (pressed)
        view->banish_refused = false;
    if (view->banishing && (pressed & BUTTON(CIRCLE))) {
        view->banishing = false;
        view->choice = game.offer_count + ACTION_BANISH;
        return;
    }
    if (view->choice < game.offer_count) {
        if ((pressed & BUTTON(UP)) && view->choice > 0)
            --view->choice;
        if (pressed & BUTTON(DOWN)) {
            const int first = view->banishing ? -1 : next_action(-1, 1);
            if (view->choice + 1 < game.offer_count)
                ++view->choice;
            else if (first >= 0)
                view->choice = game.offer_count + (unsigned)first;
        }
    } else if (pressed & BUTTON(UP)) {
        view->choice = game.offer_count - 1;
    } else if (pressed & (BUTTON(LEFT) | BUTTON(RIGHT))) {
        const int to = next_action((int)(view->choice - game.offer_count), pressed & BUTTON(LEFT) ? -1 : 1);
        if (to >= 0)
            view->choice = game.offer_count + (unsigned)to;
    }
    if (!(pressed & BUTTON(CROSS)))
        return;
    if (view->choice < game.offer_count)
        confirm_offer(view);
    else
        confirm_action(view, (LevelupAction)(view->choice - game.offer_count));
}
#endif

static void press_interact(CombatView *view)
{
    if (combat_interact(&game)) {
        // A shrine can open a menu from a press, so the cursor starts over.
        view->choice = 0;
        return;
    }
    (void)view;
    combat_exit(&game);
}

static bool handle_buttons(CombatView *view, uint32_t pressed)
{
#ifdef COMBAT_OFFLINE
    // A run in play pauses on Start; the PC refuses to pause over its level-up and chest windows.
    if (view->screen == SCREEN_RUN && game.phase != COMBAT_DEFEAT && game.phase != COMBAT_EXITED) {
        if (game.phase == COMBAT_PLAY && (pressed & BUTTON(START))) {
            if (view->paused)
                view->paused = false;
            else
                open_pause(view);
            return true;
        }
        if (view->paused) {
            press_pause_panel(view, pressed);
            return true;
        }
        pressed &= ~(uint32_t)BUTTON(START);
    }
#endif
    if (pressed & BUTTON(START)) {
        if (view->screen == SCREEN_TITLE)
            return false;
#if defined(COMBAT_FOREST_RUN) && !defined(COMBAT_DESKTOP)
        if (game.forest_active)
            sweep_forest_end(&game);
#endif
        sweep_cancel();
#ifdef COMBAT_OFFLINE
        flush_quests(view);
        if (view->progress_dirty)
            store_offline_progress(view, &view->progress);
#endif
        view->screen = SCREEN_TITLE;
        combat_start(&game);
        return true;
    }
    switch (view->screen) {
    case SCREEN_TITLE:
#ifndef COMBAT_OFFLINE
        if (pressed & BUTTON(TRIANGLE)) {
            view->screen = SCREEN_BENCHMARK;
            break;
        }
#else
        if (pressed & (BUTTON(TRIANGLE) | BUTTON(SQUARE))) {
            open_list(view, pressed & BUTTON(TRIANGLE) ? SCREEN_QUESTS : SCREEN_UNLOCKS);
            break;
        }
#endif
        if (pressed & BUTTON(CROSS)) {
#ifdef COMBAT_FOREST_RUN
            view->screen = SCREEN_CHARACTER;
#else
            combat_start(&game);
            combat_seed(&game, (uint32_t)clock_us());
            view->screen = SCREEN_RUN;
#endif
        }
        break;
#ifdef COMBAT_FOREST_RUN
    case SCREEN_CHARACTER:
#ifdef COMBAT_OFFLINE
        if ((pressed & BUTTON(LEFT)) && view->character > 0)
            --view->character;
        if ((pressed & BUTTON(RIGHT)) && view->character + 1 < COMBAT_CHARACTER_COUNT)
            ++view->character;
        if ((pressed & BUTTON(UP)) && view->tier > 0)
            --view->tier;
        if ((pressed & BUTTON(DOWN)) && view->tier < 2)
            ++view->tier;
        if ((pressed & BUTTON_TURN_LEFT) && view->map > PROGRESS_MAP_FOREST)
            --view->map;
        if ((pressed & BUTTON_TURN_RIGHT) && view->map < PROGRESS_MAP_GRAVEYARD)
            ++view->map;
#endif
        if (pressed & BUTTON(CIRCLE))
            view->screen = SCREEN_TITLE;
        else if (pressed & BUTTON(CROSS)) {
#ifdef COMBAT_OFFLINE
            if (!combat_view_can_enter(view))
                break;
#endif
            start_forest_run(view);
            view->screen = SCREEN_RUN;
        }
        break;
#endif
#ifdef COMBAT_OFFLINE
    case SCREEN_QUESTS:
        press_quests(view, pressed);
        break;
    case SCREEN_UNLOCKS:
        press_unlocks(view, pressed);
        break;
#endif
    case SCREEN_BENCHMARK:
        choose_benchmark(view, pressed);
        break;
    case SCREEN_RUN:
        if (sweep_active())
            break;
        if (game.benchmark && (pressed & BUTTON(SQUARE))) {
            sweep_cancel();
            combat_benchmark(&game, view->count, view->scattered);
        }
        if (!game.benchmark && (pressed & BUTTON(SQUARE)))
            press_interact(view);
        if ((game.phase == COMBAT_DEFEAT || game.phase == COMBAT_EXITED) && (pressed & BUTTON(CROSS))) {
#ifdef COMBAT_FOREST_RUN
            start_forest_run(view);
#else
            combat_start(&game);
#endif
        }
#ifdef COMBAT_OFFLINE
        if (game.phase == COMBAT_UPGRADE) {
            press_level_up(view, pressed);
        } else if (game.phase == COMBAT_SHRINE) {
#else
        if (game.phase == COMBAT_UPGRADE) {
#endif
            if ((pressed & BUTTON(UP)) && view->choice > 0)
                --view->choice;
            if ((pressed & BUTTON(DOWN)) && view->choice + 1 < game.offer_count)
                ++view->choice;
            // Surplus XP can open the next menu at once, so the cursor starts over.
            if ((pressed & BUTTON(CROSS)) && combat_choose(&game, view->choice))
                view->choice = 0;
        }
#ifdef COMBAT_OFFLINE
        else if (game.phase == COMBAT_CHEST) {
            if (pressed & BUTTON(CROSS))
                combat_take_item(&game);
            else if (pressed & BUTTON(TRIANGLE))
                combat_leave_item(&game);
        }
#endif
        break;
    }
    return true;
}

#ifdef COMBAT_HARNESS
enum { HARNESS_POLL_FRAMES = 15 };

static void harness_start_run(CombatView *view, const uint32_t *seed)
{
#if defined(COMBAT_FOREST_RUN) && !defined(COMBAT_DESKTOP)
    if (game.forest_active)
        sweep_forest_end(&game);
#endif
#ifdef COMBAT_OFFLINE
    // A restart ends the run it replaces.
    flush_quests(view);
    if (view->progress_dirty)
        store_offline_progress(view, &view->progress);
#endif
#ifdef COMBAT_OFFLINE
    view->paused = false;
    view->banishing = view->banish_refused = false;
#endif
    view->choice = 0;
    start_forest_run_seeded(view, seed ? *seed : (uint32_t)clock_us());
    view->screen = SCREEN_RUN;
    accumulator = 0;
}

static void harness_interact(CombatView *view)
{
    press_interact(view);
}

static void harness_frame(CombatView *view)
{
    static unsigned frame;
    static bool ready, failed;
#ifdef COMBAT_DESKTOP
    const char *root = getenv("COMBAT_HARNESS_DIR");
#else
    const char *root = "ux0:data/" COMBAT_RUNTIME_NAME "/harness";
#endif
    if (failed || !root || !*root || frame++ % HARNESS_POLL_FRAMES)
        return;
    if (!ready && !(ready = harness_open(root))) {
        failed = true;
        return;
    }
    const HarnessHost host = {&game, view, harness_start_run, harness_interact};
    harness_poll(root, &host);
}
#endif

#ifdef COMBAT_OFFLINE
// The right stick is the look stick, so aim follows the last move direction and the sim never sees look input.
static CombatInput camera_relative_input(CombatView *view, uint32_t held, CombatInput input, uint64_t elapsed)
{
    const CombatVec look = input.aim;
    if (game.run_ticks == 0) {
        view->yaw = 0;
        view->pitch_offset = 0;
    }
    if (view->screen == SCREEN_RUN && game.phase == COMBAT_PLAY && !view->paused && !game.benchmark) {
        const float seconds = (elapsed > 100000 ? 100000 : (unsigned)elapsed) / 1e6f;
        const float turn = !!(held & BUTTON_TURN_RIGHT) - !!(held & BUTTON_TURN_LEFT) + look.x;
        view->yaw = camera_turn(view->yaw, fmaxf(-1.0f, fminf(1.0f, turn)), seconds);
        view->pitch_offset = camera_tilt(view->pitch_offset, look.z, seconds);
    }
    camera_rotate_input(view->yaw, input.move.x, input.move.z, &input.move.x, &input.move.z);
    input.aim = input.move;
    return input;
}
#endif

static bool advance_frame(CombatView *view, uint32_t pressed, uint32_t held, CombatInput input, uint64_t elapsed)
{
#ifdef COMBAT_OFFLINE
    input = camera_relative_input(view, held, input, elapsed);
#else
    (void)held;
#endif
#ifdef COMBAT_OFFLINE
    const bool was_paused = view->paused;
#else
    const bool was_paused = false;
#endif
    const bool was_running = view->screen == SCREEN_RUN && game.phase == COMBAT_PLAY && !was_paused;
    const unsigned previous_tick = game.ticks;
#ifdef COMBAT_OFFLINE
    // A press is kept until a tick consumes it, and only presses made while a run is in play count.
    static bool jump_pending;
    jump_pending = was_running && (jump_pending || (pressed & BUTTON_JUMP));
#endif
#ifdef COMBAT_HARNESS
    harness_frame(view);
#endif
    if (!handle_buttons(view, pressed))
        return false;
#ifdef COMBAT_OFFLINE
    if (view->screen != SCREEN_RUN)
        view->silver_wait = fmaxf(0, view->silver_wait - (elapsed > 100000 ? 100000 : (unsigned)elapsed) / 1e6f);
#endif
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.simulation_start = vr_time_us();
#endif
#ifdef COMBAT_OFFLINE
    const bool paused = view->paused;
#else
    const bool paused = false;
#endif
    if (was_running && !paused && view->screen == SCREEN_RUN && game.ticks == previous_tick) {
        unsigned simulated = elapsed > 100000 ? 100000 : (unsigned)elapsed;
#ifdef COMBAT_HARNESS
        simulated = harness_scaled_time(&game, simulated);
#endif
        accumulator += simulated * COMBAT_HZ;
        while (accumulator >= TICK_UNITS && game.phase == COMBAT_PLAY) {
            accumulator -= TICK_UNITS;
#ifdef COMBAT_OFFLINE
            input.jump = jump_pending;
            jump_pending = false;
#endif
            combat_tick(&game, input);
#ifdef COMBAT_OFFLINE
            apply_quests(view);
#endif
#ifdef COMBAT_OFFLINE
            if (game.phase == COMBAT_UPGRADE || game.phase == COMBAT_SHRINE)
#else
            if (game.phase == COMBAT_UPGRADE)
#endif
            {
                view->choice = 0;
#ifdef COMBAT_OFFLINE
                view->banishing = view->banish_refused = false;
#endif
            }
        }
    } else if (!paused && !was_paused) {
        // A pause keeps the partial tick for the resume.
        accumulator = 0;
    }
#ifdef COMBAT_PROFILE_PHASES
    profile_timing.simulation_end = vr_time_us();
#endif
#ifndef COMBAT_DESKTOP
    sweep_update(&game);
#endif
    if (game.ticks < previous_tick)
        accumulator = 0;
#ifdef COMBAT_FOREST_RUN
#ifdef COMBAT_OFFLINE
    // Events from a press, or raised between frames.
    apply_quests(view);
    if (was_running && game.crypt.area == CRYPT_BOSS_ROOM && game.boss_defeated)
        remember_progress_flag(view, GRAVEYARD_CLEAR);
#endif
    if (was_running && game.forest_active && (game.phase == COMBAT_DEFEAT || game.phase == COMBAT_EXITED)) {
#ifndef COMBAT_DESKTOP
        sweep_forest_end(&game);
#endif
        save_run(view);
    }
#ifdef COMBAT_OFFLINE
    // The PC writes completions when the game next pauses; a level-up, chest or shrine menu is that pause here.
    if (was_running && game.phase != COMBAT_PLAY) {
        flush_quests(view);
        if (view->progress_dirty)
            store_offline_progress(view, &view->progress);
    }
#endif
#ifndef COMBAT_DESKTOP
#ifdef COMBAT_OFFLINE
    sweep_forest_pause(view->paused);
#endif
    if (game.forest_active)
        sweep_forest_sample();
#endif
#endif
    bool rendered = render_frame(&game, view);
#ifdef COMBAT_PROFILE
    return rendered;
#else
    (void)rendered;
    return true;
#endif
}

#ifdef COMBAT_DESKTOP
Combat *desktop_game(void)
{
    return &game;
}

bool desktop_step(CombatView *view, uint64_t elapsed)
{
    static uint32_t previous;
    vr_input_state pad;
    vr_input_poll(&pad);
    if (!desktop_keyboard(&pad))
        return false;
    uint32_t pressed = runtime_pressed(&pad, previous);
    previous = pad.buttons;
    return advance_frame(view, pressed, pad.buttons, runtime_input(&pad), elapsed);
}
#elif !defined(COMBAT_PROFILE)
#ifdef COMBAT_SPRITE_PROBE
enum { PROBE_SEED = 1, PROBE_FAST_FORWARD_SECONDS = 60 };

// Keeps an unattended run alive and in play.
static void probe_hold_run(void)
{
    game.health = game.max_health;
    if (game.phase == COMBAT_UPGRADE || game.phase == COMBAT_SHRINE)
        combat_choose(&game, 0);
    else if (game.phase == COMBAT_CHEST)
        combat_leave_item(&game);
}

// The same seeded Forest run, a minute in, for every step.
static void probe_start_forest(CombatView *view)
{
    start_forest_run_seeded(view, PROBE_SEED);
    for (unsigned i = 0; i < PROBE_FAST_FORWARD_SECONDS * COMBAT_HZ; ++i) {
        probe_hold_run();
        combat_tick(&game, (CombatInput){0});
    }
    view->screen = SCREEN_RUN;
    accumulator = 0;
}
#endif

int main(void)
{
    sweep_memory_baseline();
#ifdef COMBAT_RUNTIME
    vr_platform_desc platform = {COMBAT_RUNTIME_NAME, NULL};
    if (vr_platform_init(&platform) != VR_OK || !render_init())
        return 1;
    vr_input_state pad;
    vr_log(VR_LOG_INFO, "Combat ready");
#else
    if (sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE) < 0 || !render_init())
        return 1;
    SceCtrlData pad = {.lx = 128, .ly = 128, .rx = 128, .ry = 128};
#endif
    CombatView view = {.screen = SCREEN_TITLE, .count = 48};
#ifdef COMBAT_FOREST_RUN
    combat_view_load_progress(&view);
#endif
    combat_start(&game);
#ifdef COMBAT_SPRITE_PROBE
    sprite_probe_init();
#endif
    uint32_t previous_buttons = 0;
    uint64_t last = clock_us();
    for (;;) {
#ifdef COMBAT_RUNTIME
        vr_input_poll(&pad);
        uint32_t pressed = runtime_pressed(&pad, previous_buttons);
        bool changed = previous_buttons != pad.buttons;
#else
        SceCtrlData sample;
        if (sceCtrlPeekBufferPositive(0, &sample, 1) > 0)
            pad = sample;
        uint32_t pressed = pad.buttons & ~previous_buttons;
#endif
        previous_buttons = pad.buttons;
        uint64_t now = clock_us(), elapsed = now - last;
        last = now;
#ifdef COMBAT_RUNTIME
        const unsigned previous_tick = game.ticks;
        const CombatInput input = sweep_active() ? (CombatInput){0} : runtime_input(&pad);
#else
        const CombatInput input = sweep_active() ? (CombatInput){0} : (CombatInput){
            .move = {combat_axis(pad.lx), combat_axis(pad.ly)},
            .aim = {combat_axis(pad.rx), combat_axis(pad.ry)},
        };
#endif
#ifdef COMBAT_SPRITE_PROBE
        if (sprite_probe_take_restart()) {
            probe_start_forest(&view);
            last = clock_us();
            elapsed = 0;
        }
        if (view.screen == SCREEN_RUN)
            probe_hold_run();
#endif
        if (!advance_frame(&view, pressed, pad.buttons, input, elapsed))
            break;
#ifdef COMBAT_RUNTIME
        if (!sweep_active() && (changed || (game.ticks != previous_tick && game.ticks % 30 == 0)))
            vr_log(VR_LOG_INFO, "screen=%d phase=%d tick=%u x100=%d z100=%d live=%u",
                   view.screen, game.phase, game.ticks, (int)(100 * game.player.x), (int)(100 * game.player.z), game.live);
#endif
    }
    render_end();
#ifdef COMBAT_RUNTIME
    vr_platform_shutdown();
#endif
    return 0;
}
#endif

#ifdef COMBAT_PROFILE
bool profile_begin(unsigned count, bool scattered)
{
    accumulator = 0;
    return combat_benchmark(&game, count, scattered);
}

const Combat *profile_frame(uint64_t elapsed)
{
    CombatView view = {.screen = SCREEN_RUN};
    return advance_frame(&view, 0, 0, (CombatInput){0}, elapsed) ? &game : NULL;
}
#endif
