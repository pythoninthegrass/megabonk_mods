#include "sweep.h"
#include "benchmark.h"
#ifdef COMBAT_FOREST_RUN
#include "forest_pacing.h"
#endif

#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

#include <psp2/display.h>
#include <psp2/gxm.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/power.h>

enum { WARMUP_US = 500000, WINDOW_US = 5000000, CAPACITY = 600 };

static const char root[] = "ux0:data/megabonk-vita-combat";
static char directory[112], status[96];
static unsigned index, trial_count;
static bool active, measuring, gate_mode;
static uint64_t trial_start, window_start, next_sample;
static BenchmarkTrial trial;
static BenchmarkWorkload workload;
static SceKernelFreeMemorySizeInfo baseline, minimum;
static bool memory_valid, baseline_valid;
static int first_clocks[4], last_clocks[4];
static atomic_bool capture;
static unsigned frame_count, display_errors;
static uint64_t timestamps[CAPACITY];
static uint32_t vcounts[CAPACITY], intervals[CAPACITY], scratch[CAPACITY];
static void *queued_base;

#ifdef COMBAT_FOREST_RUN
static atomic_bool forest_capture;
static ForestPacing forest_pacing;
static uint64_t forest_first_time, forest_last_time, forest_next_sample;
static uint32_t forest_last_vcount, forest_display_errors;
static SceKernelFreeMemorySizeInfo forest_minimum;
static bool forest_memory_valid;
static int forest_first_clocks[4];
#ifdef COMBAT_OFFLINE
static bool forest_paused, forest_resumed;
#endif

static void record_forest_vblank(bool valid, uint32_t vcount)
{
#ifdef COMBAT_OFFLINE
    if (forest_paused)
        return;
#endif
    uint64_t now = sceKernelGetProcessTimeWide();
    if (!valid || (forest_last_time && (vcount == forest_last_vcount || now <= forest_last_time))) {
        ++forest_display_errors;
        return;
    }
#ifdef COMBAT_OFFLINE
    // The first frame after a pause moves the start, so elapsed time leaves the pause out.
    if (forest_resumed && forest_last_time) {
        forest_resumed = false;
        forest_first_time += now - forest_last_time;
        forest_last_time = now;
        forest_last_vcount = vcount;
        return;
    }
    forest_resumed = false;
#endif
    if (forest_last_time) {
        uint64_t interval = now - forest_last_time;
        forest_pacing_add(&forest_pacing, interval > UINT32_MAX ? UINT32_MAX : (uint32_t)interval,
                          forest_pacing_vblanks(forest_last_vcount, vcount));
    } else {
        forest_first_time = now;
    }
    forest_last_time = now;
    forest_last_vcount = vcount;
}
#endif

int __real_sceDisplaySetFrameBuf(const SceDisplayFrameBuf *, SceDisplaySetBufSync);
int __real_sceDisplayWaitVblankStart(void);

int __wrap_sceDisplaySetFrameBuf(const SceDisplayFrameBuf *frame, SceDisplaySetBufSync sync)
{
    int result = __real_sceDisplaySetFrameBuf(frame, sync);
    queued_base = result >= 0 && frame && sync == SCE_DISPLAY_SETBUF_NEXTFRAME ? frame->base : NULL;
    return result;
}

int __wrap_sceDisplayWaitVblankStart(void)
{
    int result = __real_sceDisplayWaitVblankStart();
    const bool benchmark_capture = atomic_load(&capture);
#ifdef COMBAT_FOREST_RUN
    const bool run_capture = atomic_load(&forest_capture);
    if (!benchmark_capture && !run_capture)
#else
    if (!benchmark_capture)
#endif
        return result;
    SceDisplayFrameBuf current = {.size = sizeof(current)};
    const int vcount = sceDisplayGetVcount();
    const bool valid = result >= 0 && queued_base && vcount >= 0 &&
        sceDisplayGetFrameBuf(&current, SCE_DISPLAY_SETBUF_IMMEDIATE) >= 0 &&
        current.base == queued_base && current.width == 960 && current.height == 544;
#ifdef COMBAT_FOREST_RUN
    if (run_capture)
        record_forest_vblank(valid, (uint32_t)vcount);
    if (!benchmark_capture)
        return result;
#endif
    if (!valid || frame_count == CAPACITY || (frame_count && (uint32_t)vcount == vcounts[frame_count - 1])) {
        ++display_errors;
        return result;
    }
    timestamps[frame_count] = sceKernelGetProcessTimeWide();
    vcounts[frame_count++] = (uint32_t)vcount;
    return result;
}

static bool read_memory(SceKernelFreeMemorySizeInfo *info)
{
    info->size = sizeof(*info);
    return sceKernelGetFreeMemorySize(info) >= 0 && info->size_user >= 0 && info->size_cdram >= 0;
}

void sweep_memory_baseline(void)
{
    baseline_valid = read_memory(&baseline);
    minimum = baseline;
}

static void sample_memory(void)
{
    SceKernelFreeMemorySizeInfo info;
    if (!read_memory(&info)) {
        memory_valid = false;
        return;
    }
    if (info.size_user < minimum.size_user)
        minimum.size_user = info.size_user;
    if (info.size_cdram < minimum.size_cdram)
        minimum.size_cdram = info.size_cdram;
}

static void clocks(int out[4])
{
    out[0] = scePowerGetArmClockFrequency();
    out[1] = scePowerGetBusClockFrequency();
    out[2] = scePowerGetGpuClockFrequency();
    out[3] = scePowerGetGpuXbarClockFrequency();
}

#ifdef COMBAT_FOREST_RUN
void sweep_forest_sample(void)
{
    uint64_t now = sceKernelGetProcessTimeWide();
    if (!atomic_load(&forest_capture) || now < forest_next_sample)
        return;
    forest_next_sample = now + 250000;
    SceKernelFreeMemorySizeInfo info;
    if (!read_memory(&info)) {
        forest_memory_valid = false;
        return;
    }
    if (info.size_user < forest_minimum.size_user)
        forest_minimum.size_user = info.size_user;
    if (info.size_cdram < forest_minimum.size_cdram)
        forest_minimum.size_cdram = info.size_cdram;
}

void sweep_forest_begin(void)
{
    sceGxmDisplayQueueFinish();
    forest_pacing = (ForestPacing){0};
    forest_first_time = forest_last_time = 0;
#ifdef COMBAT_OFFLINE
    forest_paused = forest_resumed = false;
#endif
    forest_next_sample = 0;
    forest_display_errors = 0;
    forest_minimum = baseline;
    forest_memory_valid = baseline_valid;
    clocks(forest_first_clocks);
    atomic_store(&forest_capture, true);
    sweep_forest_sample();
}

#ifdef COMBAT_OFFLINE
void sweep_forest_pause(bool paused)
{
    forest_resumed |= forest_paused && !paused;
    forest_paused = paused;
}

#endif
void sweep_forest_end(const Combat *game)
{
    if (!atomic_load(&forest_capture))
        return;
    forest_next_sample = 0;
    sweep_forest_sample();
    sceGxmDisplayQueueFinish();
    atomic_store(&forest_capture, false);
    const char *outcome = game->phase == COMBAT_EXITED ? "portal" : game->phase == COMBAT_DEFEAT ? "defeat" : "abandoned";
    int last_clocks[4];
    clocks(last_clocks);
    FILE *out = fopen("ux0:data/" FOREST_APP_NAME "/run-metrics.csv", "a+");
    if (!out)
        return;
    if (fseek(out, 0, SEEK_END) == 0 && ftell(out) == 0)
        fputs("seed,outcome,stage_ticks,kills,level,elapsed_us,intervals,display_errors,missed_vblanks,p95_upper_us,p99_upper_us,max_us,over_33300,over_50000,memory_valid,initial_free_main,initial_free_cdram,min_free_main,min_free_cdram,arm_start,bus_start,gpu_start,xbar_start,arm_end,bus_end,gpu_end,xbar_end\n", out);
    fprintf(out, "%u,%s,%u,%u,%u,%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            game->forest_seed, outcome, game->ticks, game->kills, game->level,
            (unsigned long long)(forest_last_time - forest_first_time), forest_pacing.intervals,
            forest_display_errors, forest_pacing.missed, forest_pacing_percentile(&forest_pacing, 95),
            forest_pacing_percentile(&forest_pacing, 99), forest_pacing.maximum, forest_pacing.late, forest_pacing.hitches,
            (unsigned)forest_memory_valid, baseline.size_user, baseline.size_cdram, forest_minimum.size_user,
            forest_minimum.size_cdram, forest_first_clocks[0], forest_first_clocks[1], forest_first_clocks[2],
            forest_first_clocks[3], last_clocks[0], last_clocks[1], last_clocks[2], last_clocks[3]);
    fclose(out);
}
#endif

static void end_capture(void)
{
    sceGxmDisplayQueueFinish();
    atomic_store(&capture, false);
    measuring = false;
}

static void start_trial(Combat *game)
{
    if (gate_mode)
        benchmark_gate_trial(index, &trial);
    else
        benchmark_trial(index, &trial);
    combat_benchmark(game, trial.count, trial.scattered);
    workload = (BenchmarkWorkload){.target_live = trial.count, .live_min = UINT32_MAX, .near_min = UINT32_MAX};
    frame_count = display_errors = 0;
    memory_valid = baseline_valid;
    minimum = baseline;
    sample_memory();
    trial_start = sceKernelGetProcessTimeWide();
    snprintf(status, sizeof(status), "Trial %u/%u", index + 1, trial_count);
}

bool sweep_start(Combat *game, bool gate)
{
    mkdir(root, 0777);
    snprintf(directory, sizeof(directory), "%s/%s-%lld", root, gate ? "gate" : "pilot", (long long)time(NULL));
    if (mkdir(directory, 0777) < 0) {
        snprintf(status, sizeof(status), "Cannot create report folder");
        return false;
    }
    active = true;
    index = 0;
    gate_mode = gate;
    trial_count = gate ? BENCHMARK_GATE_TRIALS : BENCHMARK_TRIALS;
    start_trial(game);
    return true;
}

bool sweep_active(void)
{
    return active;
}

void sweep_cancel(void)
{
    if (measuring)
        end_capture();
    active = false;
    status[0] = '\0';
}

const char *sweep_status(void)
{
    return status;
}

static bool write_trial(void)
{
    char path[144], pending[148];
    snprintf(path, sizeof(path), "%s/%02u.csv", directory, index + 1);
    snprintf(pending, sizeof(pending), "%s.tmp", path);
    FILE *out = fopen(pending, "w");
    if (!out)
        return false;
    size_t count = 0;
    for (unsigned i = 1; i < frame_count; ++i) {
        const uint64_t interval = timestamps[i] - timestamps[i - 1];
        if (!interval || interval > UINT32_MAX)
            ++display_errors;
        else
            intervals[count++] = (uint32_t)interval;
    }
    BenchmarkSummary summary = {0};
    int summary_valid = !display_errors &&
        benchmark_summarize(intervals, count, scratch, CAPACITY, WINDOW_US, &summary);
    fprintf(out, "# mode=%s trial=%u repeat=%u enemies=%u layout=%s width=960 height=544\n",
            gate_mode ? "gate" : "pilot", index + 1, trial.repeat, trial.count, trial.scattered ? "scattered" : "gathered");
    fprintf(out, "# clock_start_mhz=%d/%d/%d/%d clock_end_mhz=%d/%d/%d/%d\n",
            first_clocks[0], first_clocks[1], first_clocks[2], first_clocks[3],
            last_clocks[0], last_clocks[1], last_clocks[2], last_clocks[3]);
    fprintf(out, "# live_min=%u live_max=%u near_radius=8 near_min=%u near_sum=%u density_samples=%u gate_density_met=%d\n",
            workload.live_min, workload.live_max, workload.samples ? workload.near_min : 0,
            workload.near_sum, workload.samples, benchmark_gate_density(workload));
    fprintf(out, "# memory_valid=%d main_initial_free=%d main_min_free=%d cdram_initial_free=%d cdram_min_free=%d\n",
            memory_valid, baseline.size_user, minimum.size_user, baseline.size_cdram, minimum.size_cdram);
    fprintf(out, "# timing=verified_display_latch_after_vblank summary_valid=%d display_errors=%u requested_us=%u intervals=%u duration_us=%" PRIu64
                 " p95_us=%u p99_us=%u max_us=%u over_33300_us=%u hitches_over_50000_us=%u\n",
            summary_valid, display_errors, WINDOW_US, (unsigned)count, summary.duration_us,
            summary.p95_us, summary.p99_us, summary.max_us,
            (unsigned)summary.over_budget, (unsigned)summary.hitches);
    fputs("vcount,observed_process_us\n", out);
    for (unsigned i = 0; i < frame_count; ++i)
        fprintf(out, "%u,%" PRIu64 "\n", vcounts[i], timestamps[i]);
    const bool ok = !ferror(out);
    return fclose(out) == 0 && ok && rename(pending, path) == 0;
}

void sweep_update(Combat *game)
{
    if (!active)
        return;
    uint64_t now = sceKernelGetProcessTimeWide();
    if (!measuring && now - trial_start >= WARMUP_US) {
        sceGxmDisplayQueueFinish();
        clocks(first_clocks);
        window_start = next_sample = sceKernelGetProcessTimeWide();
        measuring = true;
        atomic_store(&capture, true);
    }
    if (!measuring)
        return;
    if (now >= next_sample) {
        benchmark_sample(&workload, game);
        sample_memory();
        next_sample += 250000;
    }
    if (now < window_start + WINDOW_US + 100000)
        return;
    end_capture();
    clocks(last_clocks);
    if (!write_trial()) {
        snprintf(status, sizeof(status), "Could not save trial %u", index + 1);
        active = false;
    } else if (++index == trial_count) {
        snprintf(status, sizeof(status), "%s saved", gate_mode ? "Gate check" : "Pilot sweep");
        active = false;
    } else {
        start_trial(game);
    }
}
