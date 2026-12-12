#include "benchmark.h"
#include "render.h"
#include <stdio.h>
#include <vr/vr_platform.h>
#ifdef COMBAT_DESKTOP
#include "desktop.h"
#define REPORT "frames.csv"
#else
#define REPORT "ux0:data/combat-profile/frames.csv"
#endif

void profile_begin(unsigned count, bool scattered);
const Combat *profile_frame(uint64_t elapsed);

enum { WARMUP = 500000, WINDOW = 5000000, CAPACITY = 1200 };

static bool measure(FILE *out, BenchmarkTrial trial, BenchmarkWorkload *work)
{
    static uint32_t intervals[CAPACITY], scratch[CAPACITY];
    *work = (BenchmarkWorkload){.target_live = trial.count, .live_min = UINT32_MAX, .near_min = UINT32_MAX};
    profile_begin(trial.count, trial.scattered);
    unsigned count = 0;
    uint64_t start = vr_time_us(), last = start, previous = 0, measured = 0, sample = 0;
    while (measured < WINDOW) {
        uint64_t now = vr_time_us();
#ifdef COMBAT_DESKTOP
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_QUIT ||
                (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED))
                return false;
#endif
        const Combat *game = profile_frame(now - last);
        last = now;
#ifdef COMBAT_DESKTOP
        SDL_RenderPresent(desktop_renderer);
        uint64_t spent = vr_time_us() - now;
        if (spent < 1000000 / COMBAT_HZ)
            vr_sleep_us(1000000 / COMBAT_HZ - spent);
#endif
        uint64_t end = vr_time_us();
        if (end - start < WARMUP)
            continue;
        if (previous) {
            if (end <= previous || end - previous > UINT32_MAX || count == CAPACITY)
                return false;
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
    const char *layout = trial.scattered ? "scattered" : "gathered";
    for (unsigned i = 0; i < count; ++i)
        fprintf(out, "%u,%s,%u,%u,%u\n", trial.count, layout, trial.repeat, i, intervals[i]);
    vr_log(VR_LOG_INFO, "trial %u %s %u frames=%u us=%u p95=%u p99=%u max=%u late=%u hitch=%u live=%u-%u near=%u/%u",
           trial.count, layout, trial.repeat, count, (unsigned)stats.duration_us, stats.p95_us, stats.p99_us,
           stats.max_us, (unsigned)stats.over_budget, (unsigned)stats.hitches, work->live_min, work->live_max,
           work->near_sum, work->samples);
    return !ferror(out) && fflush(out) == 0;
}

static bool run(FILE *out)
{
    fputs("enemies,layout,repeat,frame,interval_us\n", out);
    BenchmarkWorkload pair[2];
    BenchmarkTrial trial;
    for (unsigned i = 0; benchmark_profile_trial(i, &trial); ++i) {
        if (!measure(out, trial, &pair[trial.scattered]))
            return false;
        if (i % 2 && !benchmark_matched_pair(pair[0], pair[1]))
            return false;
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
