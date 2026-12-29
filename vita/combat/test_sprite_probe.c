#include "sprite_probe.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void config_defaults_to_a_v_synced_title_sweep(void)
{
    ProbeConfig config;
    probe_config_parse("", &config);
    assert(!config.burst && config.vsync && config.textured && !config.forest);
    assert(config.count == 230 && config.textures == 8 && config.start_frame == 0 && config.size == 32);
    assert(config.ring_kib == 0);
}

static void config_reads_each_key_and_ignores_unknown_lines(void)
{
    ProbeConfig config;
    probe_config_parse("mode=burst\nvsync=0\nscene=forest\ncount=64\nstart_frame=120\n"
                       "textures=230\ntextured=0\nsize=192\nring_kib=1024\nbogus=1\nnoise\n", &config);
    assert(config.burst && !config.vsync && config.forest && !config.textured);
    assert(config.count == 64 && config.start_frame == 120 && config.textures == 230 && config.size == 192);
    assert(config.ring_kib == 1024);
}

static void config_keeps_textures_and_size_in_range(void)
{
    ProbeConfig config;
    probe_config_parse("textures=0\nsize=5000\n", &config);
    assert(config.textures == 1 && config.size == PROBE_SCREEN_HEIGHT);
    probe_config_parse("textures=9999\nsize=0\n", &config);
    assert(config.textures == PROBE_TEXTURE_LIMIT && config.size == 1);
}

static void capacity_is_the_pool_left_after_the_reserve(void)
{
    assert(probe_capacity(PROBE_POOL_RESERVE) == 0);
    assert(probe_capacity(0) == 0);
    assert(probe_capacity(PROBE_POOL_RESERVE + 10 * PROBE_SPRITE_POOL_BYTES + 1) == 10);
}

static void ladder_climbs_both_sizes_from_zero(void)
{
    ProbeLadder ladder = {0};
    const unsigned capacity = 100000;
    assert(probe_ladder_size(&ladder) == 32 && probe_ladder_count(&ladder, capacity) == 0);
    probe_ladder_advance(&ladder, capacity, false);
    assert(probe_ladder_count(&ladder, capacity) == 64);
    unsigned last = 64;
    while (probe_ladder_size(&ladder) == 32) {
        last = probe_ladder_count(&ladder, capacity);
        probe_ladder_advance(&ladder, capacity, false);
    }
    assert(last == capacity && probe_ladder_size(&ladder) == 192 && !ladder.done);
    while (!ladder.done)
        probe_ladder_advance(&ladder, capacity, false);
}

static void ladder_stops_a_size_after_two_lost_counts_in_a_row(void)
{
    ProbeLadder ladder = {0};
    const unsigned capacity = 100000;
    probe_ladder_advance(&ladder, capacity, true);
    probe_ladder_advance(&ladder, capacity, false);
    probe_ladder_advance(&ladder, capacity, true);
    assert(probe_ladder_size(&ladder) == 32 && probe_ladder_count(&ladder, capacity) == 256);
    probe_ladder_advance(&ladder, capacity, true);
    assert(probe_ladder_size(&ladder) == 192 && probe_ladder_count(&ladder, capacity) == 0);
    probe_ladder_advance(&ladder, capacity, true);
    probe_ladder_advance(&ladder, capacity, true);
    assert(ladder.done);
}

static void ladder_ends_a_size_at_the_capacity(void)
{
    ProbeLadder ladder = {0};
    unsigned counts[8], n = 0;
    while (probe_ladder_size(&ladder) == 32) {
        counts[n++] = probe_ladder_count(&ladder, 300);
        probe_ladder_advance(&ladder, 300, false);
    }
    const unsigned expected[] = {0, 64, 128, 256, 300};
    assert(n == 5 && !memcmp(counts, expected, sizeof expected));
}

static void a_v_synced_step_is_lost_when_over_5_percent_miss_a_vblank(void)
{
    unsigned intervals[100];
    for (unsigned i = 0; i < 100; ++i)
        intervals[i] = i < 5 ? 33400 : 16700;
    assert(!probe_lost(intervals, 100, true));
    intervals[5] = 33400;
    assert(probe_lost(intervals, 100, true));
}

static void an_unsynced_step_is_lost_when_over_5_percent_exceed_the_frame_budget(void)
{
    unsigned intervals[100];
    for (unsigned i = 0; i < 100; ++i)
        intervals[i] = i < 5 ? 17000 : 16667;
    assert(!probe_lost(intervals, 100, false));
    intervals[5] = 16668;
    assert(probe_lost(intervals, 100, false));
    assert(probe_lost(intervals, 0, false));
}

static void every_sprite_lands_fully_on_screen(void)
{
    const unsigned sizes[] = {1, 32, 192, PROBE_SCREEN_HEIGHT};
    for (unsigned s = 0; s < 4; ++s) {
        float first_x, first_y, x, y;
        probe_place(0, sizes[s], &first_x, &first_y);
        for (unsigned i = 0; i < 10000; ++i) {
            probe_place(i, sizes[s], &x, &y);
            assert(x >= 0 && y >= 0 && x + sizes[s] <= PROBE_SCREEN_WIDTH && y + sizes[s] <= PROBE_SCREEN_HEIGHT);
        }
        probe_place(1, sizes[s], &x, &y);
        assert(x != first_x || y != first_y);
    }
}

static void synthetic_textures_are_distinct_cutouts(void)
{
    static unsigned char a[PROBE_TEXTURE_BYTES], b[PROBE_TEXTURE_BYTES];
    probe_texture(a, 0);
    probe_texture(b, 1);
    assert(memcmp(a, b, sizeof a));
    assert(a[3] == 0);
    assert(a[(PROBE_TEXTURE_SIDE / 2 * PROBE_TEXTURE_SIDE + PROBE_TEXTURE_SIDE / 2) * 4 + 3] == 255);
}

int main(void)
{
    config_defaults_to_a_v_synced_title_sweep();
    config_reads_each_key_and_ignores_unknown_lines();
    config_keeps_textures_and_size_in_range();
    capacity_is_the_pool_left_after_the_reserve();
    ladder_climbs_both_sizes_from_zero();
    ladder_stops_a_size_after_two_lost_counts_in_a_row();
    ladder_ends_a_size_at_the_capacity();
    a_v_synced_step_is_lost_when_over_5_percent_miss_a_vblank();
    an_unsynced_step_is_lost_when_over_5_percent_exceed_the_frame_budget();
    every_sprite_lands_fully_on_screen();
    synthetic_textures_are_distinct_cutouts();
    puts("sprite probe checks passed");
}
