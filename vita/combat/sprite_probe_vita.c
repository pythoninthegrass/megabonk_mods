#include "sprite_probe_vita.h"
#include "forest.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

#include <psp2/gxm.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <vita2d.h>

#define PROBE_ROOT "ux0:data/" FOREST_APP_NAME "/"

enum { BOOT_US = 2000000, WARMUP_US = 500000, MEASURE_US = 3000000, SAMPLES = 8192 };

typedef struct { unsigned interval, draw, submit, present; } Sample;

static ProbeConfig config;
static ProbeLadder ladder;
static Sample samples[SAMPLES];
static unsigned intervals[SAMPLES];
static unsigned sample_count, frame, capacity, count;
static uint64_t step_start, last_end, submit_start, submit_end, draw_us, boot;
static size_t pool_used;
static bool restart, measuring;

static void probe_log(const char *format, ...)
{
    FILE *out = fopen(PROBE_ROOT "probe.log", "a");
    if (!out)
        return;
    va_list args;
    va_start(args, format);
    vfprintf(out, format, args);
    va_end(args);
    fputc('\n', out);
    fclose(out);
}

static uint64_t now_us(void)
{
    return sceKernelGetProcessTimeWide();
}

static void load_config(void)
{
    char text[256] = "";
    FILE *in = fopen(PROBE_ROOT "probe.cfg", "r");
    if (in) {
        text[fread(text, 1, sizeof text - 1, in)] = '\0';
        fclose(in);
    }
    probe_config_parse(text, &config);
}

int __real_sceGxmCreateContext(const SceGxmContextParams *, SceGxmContext **);

// libvita2d fixes its ring sizes, so a larger VDM ring is substituted as it creates the context.
int __wrap_sceGxmCreateContext(const SceGxmContextParams *params, SceGxmContext **context)
{
    load_config();
    SceGxmContextParams changed = *params;
    if (config.ring_kib) {
        const unsigned bytes = config.ring_kib * 1024;
        const SceUID block = sceKernelAllocMemBlock("probe_vdm_ring", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,
                                                    (bytes + 0xfff) & ~0xfffu, NULL);
        void *ring = NULL;
        if (block >= 0 && sceKernelGetMemBlockBase(block, &ring) >= 0 &&
            sceGxmMapMemory(ring, (bytes + 0xfff) & ~0xfffu, SCE_GXM_MEMORY_ATTRIB_READ) >= 0) {
            changed.vdmRingBufferMem = ring;
            changed.vdmRingBufferMemSize = bytes;
        }
    }
    probe_log("vdm ring %u bytes", (unsigned)changed.vdmRingBufferMemSize);
    return __real_sceGxmCreateContext(&changed, context);
}

void sprite_probe_init(void)
{
    vita2d_set_vblank_wait(config.vsync);
    render_probe_textures(config.textured ? config.textures : 0);
    FILE *out = fopen(PROBE_ROOT "probe.csv", "w");
    if (out) {
        fputs("scene,vsync,size,count,lost,interval_us,draw_us,submit_us,present_us\n", out);
        fclose(out);
    }
    probe_log("start burst=%d vsync=%d scene=%s count=%u start_frame=%u textures=%u textured=%d size=%u",
              config.burst, config.vsync, config.forest ? "forest" : "title", config.count, config.start_frame,
              config.textures, config.textured, config.size);
    boot = now_us();
    restart = config.forest;
}

const ProbeConfig *sprite_probe_config(void)
{
    return &config;
}

bool sprite_probe_take_restart(void)
{
    const bool take = restart;
    restart = false;
    return take;
}

void sprite_probe_submit_begin(void)
{
    submit_start = now_us();
    draw_us = 0;
}

static bool burst_frame_logged(void)
{
    const unsigned since = frame - config.start_frame;
    return config.burst && frame >= config.start_frame && (since < 5 || since == 30 || since == 300);
}

void sprite_probe_draw(void)
{
    const size_t before = vita2d_pool_free_space();
    capacity = probe_capacity(before);
    if (config.burst) {
        count = frame >= config.start_frame ? (config.count < capacity ? config.count : capacity) : 0;
    } else {
        if (!step_start && now_us() - boot >= BOOT_US)
            step_start = now_us();
        count = step_start && !ladder.done ? probe_ladder_count(&ladder, capacity) : 0;
    }
    if (burst_frame_logged())
        probe_log("frame %u: drawing %u of capacity %u", frame, count, capacity);
    const unsigned size = config.burst ? config.size : probe_ladder_size(&ladder);
    const uint64_t start = now_us();
    render_probe_sprites(count, size, config.textures, config.textured);
    draw_us = now_us() - start;
    pool_used = before - vita2d_pool_free_space();
}

void sprite_probe_submit_end(void)
{
    submit_end = now_us();
}

static void finish_step(void)
{
    for (unsigned i = 0; i < sample_count; ++i)
        intervals[i] = samples[i].interval;
    const bool lost = probe_lost(intervals, sample_count, config.vsync);
    const unsigned size = probe_ladder_size(&ladder);
    FILE *out = fopen(PROBE_ROOT "probe.csv", "a");
    if (out) {
        for (unsigned i = 0; i < sample_count; ++i)
            fprintf(out, "%s,%d,%u,%u,%d,%u,%u,%u,%u\n", config.forest ? "forest" : "title", config.vsync, size, count,
                    lost, samples[i].interval, samples[i].draw, samples[i].submit, samples[i].present);
        fclose(out);
    }
    probe_log("step size=%u count=%u frames=%u lost=%d capacity=%u pool_used=%u", size, count, sample_count, lost,
              capacity, (unsigned)pool_used);
    probe_ladder_advance(&ladder, capacity, lost);
    if (ladder.done)
        probe_log("done");
    sample_count = 0;
    step_start = 0;
    measuring = false;
    restart = config.forest && !ladder.done;
}

void sprite_probe_frame_end(void)
{
    const uint64_t end = now_us();
    if (burst_frame_logged())
        probe_log("frame %u: presented", frame);
    ++frame;
    const uint64_t previous = last_end;
    last_end = end;
    if (config.burst || ladder.done || !step_start || end - step_start < WARMUP_US)
        return;
    // The first frame past the warm-up only marks where the first interval starts.
    if (!measuring) {
        measuring = true;
        return;
    }
    samples[sample_count++] = (Sample){(unsigned)(end - previous), (unsigned)draw_us,
                                       (unsigned)(submit_end - submit_start), (unsigned)(end - submit_end)};
    if (sample_count == SAMPLES || end - step_start >= WARMUP_US + MEASURE_US)
        finish_step();
}
