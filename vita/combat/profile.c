#include "benchmark.h"
#include "render.h"
#include <stdio.h>
#include <vr/vr_platform.h>
#ifdef COMBAT_PROFILE_PHASES
#include "profile_timing.h"
#endif
#ifdef COMBAT_DESKTOP
#include "desktop.h"
#include "desktop_pacing.h"
#define REPORT "frames.csv"
#else
#define REPORT "ux0:data/combat-profile/frames.csv"
#endif

bool profile_begin(unsigned count, bool scattered);
const Combat *profile_frame(uint64_t elapsed);

enum { WARMUP = 500000, WINDOW = 5000000, CAPACITY = 1200 };

#ifdef COMBAT_PROFILE_PHASES
typedef struct {
    uint32_t simulation, submission, present, sleep_requested, sleep_actual, overhead;
} PhaseSample;

static bool record_phases(PhaseSample *sample, uint64_t previous, uint64_t now,
                          uint64_t sleep_start, uint64_t sleep_requested, uint64_t end)
{
    const ProfileTiming *timing = &profile_timing;
    const uint64_t stamps[] = {
        previous, now, timing->simulation_start, timing->simulation_end,
        timing->submission_start, timing->submission_end, timing->present_start,
        timing->present_end, sleep_start, end,
    };
    for (unsigned i = 1; i < sizeof stamps / sizeof stamps[0]; ++i)
        if (stamps[i] < stamps[i - 1])
            return false;
    *sample = (PhaseSample){
        .simulation = timing->simulation_end - timing->simulation_start,
        .submission = timing->submission_end - timing->submission_start,
        .present = timing->present_end - timing->present_start,
        .sleep_requested = sleep_requested,
        .sleep_actual = sleep_requested ? end - sleep_start : 0,
    };
    sample->overhead = end - previous - sample->simulation - sample->submission -
                       sample->present - sample->sleep_actual;
    return true;
}
#endif

static bool measure(FILE *out, BenchmarkTrial trial, BenchmarkWorkload *work)
{
    static uint32_t intervals[CAPACITY], scratch[CAPACITY];
#ifdef COMBAT_PROFILE_PHASES
    static PhaseSample phases[CAPACITY];
#endif
    *work = (BenchmarkWorkload){.target_live = trial.count, .live_min = UINT32_MAX, .near_min = UINT32_MAX};
    const char *layout = trial.scattered ? "scattered" : "gathered";
    if (!profile_begin(trial.count, trial.scattered)) {
        vr_log(VR_LOG_ERROR, "trial %u %s %u exceeds simulation capacity %u",
               trial.count, layout, trial.repeat, (unsigned)COMBAT_CAPACITY);
        return false;
    }
    unsigned count = 0;
    uint64_t start = vr_time_us(), last = start, previous = 0, measured = 0, sample = 0;
#ifdef COMBAT_DESKTOP
    DesktopPacer pacer = desktop_pacer_start(start);
#endif
    while (measured < WINDOW) {
        uint64_t now = vr_time_us();
#ifdef COMBAT_PROFILE_PHASES
        uint64_t sleep_requested = 0, sleep_start;
#endif
#ifdef COMBAT_DESKTOP
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_QUIT ||
                (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED))
                return false;
#endif
        const Combat *game = profile_frame(now - last);
        if (!game) {
            vr_log(VR_LOG_ERROR, "trial %u %s %u failed scene allocation or submission",
                   trial.count, layout, trial.repeat);
            return false;
        }
        last = now;
#ifdef COMBAT_DESKTOP
#ifdef COMBAT_PROFILE_PHASES
        profile_timing.present_start = vr_time_us();
#endif
        SDL_RenderPresent(desktop_renderer);
        uint64_t presented = vr_time_us();
        uint64_t requested = desktop_pace(&pacer, presented, vr_time_us, vr_sleep_us);
#ifdef COMBAT_PROFILE_PHASES
        profile_timing.present_end = presented;
        sleep_start = presented;
        sleep_requested = requested;
#else
        (void)requested;
#endif
#endif
        uint64_t end = vr_time_us();
#if defined(COMBAT_PROFILE_PHASES) && !defined(COMBAT_DESKTOP)
        sleep_start = end;
#endif
        if (end - start < WARMUP)
            continue;
        if (previous) {
            if (end <= previous || end - previous > UINT32_MAX || count == CAPACITY)
                return false;
#ifdef COMBAT_PROFILE_PHASES
            if (!record_phases(&phases[count], previous, now, sleep_start, sleep_requested, end))
                return false;
#endif
            intervals[count++] = (uint32_t)(end - previous);
            measured += end - previous;
        }
        previous = end;
        if (measured >= sample && sample < WINDOW) {
            benchmark_sample(work, game);
            sample += 250000;
        }
    }
    BenchmarkSummary stats;
    if (!benchmark_summarize(intervals, count, scratch, CAPACITY, WINDOW, &stats))
        return false;
    for (unsigned i = 0; i < count; ++i) {
#ifdef COMBAT_PROFILE_PHASES
        const PhaseSample *sample = &phases[i];
        fprintf(out, "%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                trial.count, layout, trial.repeat, i, intervals[i], sample->simulation, sample->submission,
                sample->present, sample->sleep_requested, sample->sleep_actual, sample->overhead);
#else
        fprintf(out, "%u,%s,%u,%u,%u\n", trial.count, layout, trial.repeat, i, intervals[i]);
#endif
    }
    vr_log(VR_LOG_INFO, "trial %u %s %u frames=%u us=%u p95=%u p99=%u max=%u late=%u hitch=%u live=%u-%u near=%u/%u",
           trial.count, layout, trial.repeat, count, (unsigned)stats.duration_us, stats.p95_us, stats.p99_us,
           stats.max_us, (unsigned)stats.over_budget, (unsigned)stats.hitches, work->live_min, work->live_max,
           work->near_sum, work->samples);
    return !ferror(out) && fflush(out) == 0;
}

static bool run(FILE *out)
{
    fputs("enemies,layout,repeat,frame,interval_us", out);
#ifdef COMBAT_PROFILE_PHASES
    fputs(",simulation_us,submission_us,present_us,sleep_requested_us,sleep_actual_us,overhead_us", out);
#endif
    fputc('\n', out);
    BenchmarkWorkload pair[2];
    BenchmarkTrial trial;
    for (unsigned i = 0; benchmark_profile_trial(i, &trial); ++i) {
        if (!measure(out, trial, &pair[trial.scattered]))
            return false;
        if (i % 2 && !benchmark_matched_pair(pair[0], pair[1])) {
            vr_log(VR_LOG_ERROR, "trial %u pair %u failed the live-count or crowding check", trial.count, trial.repeat);
            return false;
        }
    }
    return true;
}

int main(void)
{
#ifdef COMBAT_DESKTOP
    if (!desktop_init())
        return 1;
    int width, height;
    SDL_RendererInfo renderer;
    if (SDL_GetRendererOutputSize(desktop_renderer, &width, &height) || SDL_GetRendererInfo(desktop_renderer, &renderer))
        return 1;
    vr_log(VR_LOG_INFO, "%s output=%dx%d", renderer.name, width, height);
#else
    vr_platform_desc platform = {"combat-profile", NULL};
    if (vr_platform_init(&platform) != VR_OK || !render_init())
        return 1;
#endif
    vr_log(VR_LOG_INFO, "profile ready");
    FILE *out = fopen(REPORT, "w");
    bool ok = out && run(out);
    if (out && fclose(out))
        ok = false;
    vr_log(VR_LOG_INFO, "profile %s", ok ? "complete" : "failed");
#ifdef COMBAT_DESKTOP
    desktop_end();
#else
    render_end();
    vr_platform_shutdown();
#endif
    return ok ? 0 : 1;
}
