# Runtime Orbit in Vita3K

Runtime Orbit (`MBVK00003`) draws an amber diamond and twelve orbiting satellites. It uses [vita-runtime](https://github.com/ryannoble/vita-runtime) for drawing, Vita platform services, logging and controller polling. The host and ARM builds use the same software rasterizer. The Vita executable copies its RGBA output into alternating 960×544 display buffers and waits for vblank. It reserves 12 MiB of heap and 4 MiB of CDRAM for the two buffers.

This tests a portable C scene and the emulator display path. It does not exercise the upstream vitaGL backend, shader compilation, audio, Unity, or game data. It provides no physical hardware timing evidence.

## Build and test

From the repository root, use Git, a host C compiler for the desktop fixtures, and the [Vita smoke test toolchain](vita-smoke.md) for the VPK. The dependency lives in the ignored `.tools` directory. For a fresh checkout:

```sh
git clone https://github.com/ryannoble/vita-runtime.git .tools/vita-runtime
git -C .tools/vita-runtime checkout --detach 4f88eedd4e90b414c1aeab40b3efa4f79fb3e4e3
mise exec -- task vita:runtime:desktop
mise exec -- task vita:runtime
```

The desktop task checks the marker's position, confirms it leaves the previous location, and tests the controller mapping. The Vita task validates `.tools/vita-runtime-build/megabonk-vita-runtime.vpk`. Set `VITA_RUNTIME_BUILD_DIR` to override the VPK output directory.

## Native macOS combat

Use the pinned `.tools/vita-runtime` checkout above, a host C compiler (`CC` defaults to `cc`), SDL2, SDL2_ttf, and pkg-config. The desktop target runs the same combat simulation and 60 Hz fixed-step loop as the handheld build. It does not require VitaSDK, firmware or Vita3K. The first build uses `curl` and `shasum` to fetch and verify the pinned ABeeZee font and its license.

```sh
brew install pkgconf sdl2 sdl2_ttf
mise exec -- task vita:combat:play
```

Press **Enter** to play or confirm, **WASD** to move, the **arrow keys** to aim or navigate, and **E** to interact. **Esc** returns to the title or quits there. The vita-runtime SDL2 backend also accepts a game controller: use both sticks, the D-pad, A to confirm, X to interact, Y for benchmark setup and Start to go back.

Press **B** at the title for benchmark setup. Left and right adjust the count in steps of 24 through 240; up and down select gathered and scattered layouts. Press Enter to start and E to reset. Hardware timing sweeps and memory checks remain Vita-only. SDL draws the projected boxes back to front rather than using the GXM depth buffer, so overlapping geometry can differ.

`mise exec -- task vita:combat:desktop` builds and tests without opening a window. Run `.tools/combat-desktop/test_desktop` for the same input and pixel checks in a Mac window, or `.tools/combat-desktop/forest-combat` to play directly. Keep `font.ttf` in the build directory.

## Compare native macOS and Vita3K frame pacing

Use the desktop dependencies above, VitaSDK and the stock Vita3K SDL frontend. The wrapper expects macOS `/usr/bin/time` and GNU `timeout`. It uses `.tools/Vita3K.app/Contents/MacOS/Vita3K` unless `VITA3K` names another executable. Build the phase probe and the interval-only control before measuring. Run each probe separately, keeping its window visible at the original size, with no other benchmarks, builds, screenshots, or readback running:

```sh
COMBAT_PROFILE_PHASES=ON mise exec -- task vita:combat:profile
COMBAT_PROFILE_PHASES=OFF VITA_PROFILE_MAC_DIR=.tools/profile-mac-control \
  VITA_PROFILE_VITA_DIR=.tools/profile-vita-control mise exec -- task vita:combat:profile

SDL_VIDEO_HIGHDPI_DISABLED=1 VITA_PROFILE_MAC_DIR=.tools/profile-mac-control \
  mise exec -- bash vita/combat/profile.sh mac
SDL_VIDEO_HIGHDPI_DISABLED=1 mise exec -- bash vita/combat/profile.sh mac
mise exec -- bash vita/combat/profile.sh vita3k
VITA_PROFILE_VITA_DIR=.tools/profile-vita-control mise exec -- bash vita/combat/profile.sh vita3k
```

The release builds use a separate native executable and `MBVK00006`. Confirm `metal output=960x544` in the native log; the per-command SDL setting keeps a Retina display from changing the drawable size. The emulator gets a fresh filesystem, Vulkan at 1× resolution and v-sync, with control and readback disabled. Each run takes about 67 seconds plus startup. The wrapper allows up to 85 seconds for Vita3K and requires a completion marker even if the frontend stays open after the guest exits.

Each run starts a fresh simulation for every trial, applies neutral input and alternates which layout goes first in each pair. Each of 96 and 240 enemies gets three gathered/scattered pairs. After 500 ms of warmup, each trial records at least five seconds of frame intervals. Every 250 ms the probe samples the live count and the number of enemies within eight units. A pair fails if either sampled live count differs from the target or if the gathered mean does not exceed the scattered mean.

The wrapper prints the evidence directory. `run.log` holds individual trial summaries, workload checks and process resource totals. Recompute the pooled report with `mise exec -- uv run --no-project python vita/combat/report.py <frames.csv> --run-log <run.log>`. The native CSV is at the root of the evidence directory and the guest CSV is under `ux0/data/combat-profile/`. FPS is interval count divided by total measured time, with warmup and report writes excluded. Percentiles are nearest rank; overruns are strictly greater than 1/60 s at integer microsecond resolution (16,667 µs counts as over), and the 33.3 ms and 50 ms thresholds are also strict. Host CPU is `(user + system) / elapsed`, where 100% is one logical CPU. CPU and peak RSS cover the full process run, including startup and shutdown; the Vita3K figures include the emulator and can include idle time after the guest exits.

### Clock boundaries

The probe uses microseconds from `vr_time_us`: host `CLOCK_MONOTONIC` on macOS and `sceKernelGetProcessTimeWide` in the Vita3K guest, each relative to platform startup. The `interval_us` column is completion-to-completion: after the native present and optional sleep, or after the guest swap. The first completion after warmup establishes the start of the first measured interval. The 60 Hz simulation still uses start-to-start elapsed time and can run zero, one, or several fixed steps per rendered frame.

| CSV field | Elapsed span or quantity |
| --- | --- |
| `simulation_us` | Fixed-step accumulator update and all simulation ticks in the frame |
| `submission_us` | Draw setup, geometry construction, and draw calls through SDL submission or `vita2d_end_drawing` |
| `present_us` | The call to `SDL_RenderPresent` or `vita2d_swap_buffers`, including any flush, queue, or blocking work inside it |
| `sleep_requested_us` | Sum of explicit native delays requested from `vr_sleep_us` (`nanosleep`) after presentation; guest or skipped delay is zero |
| `sleep_actual_us` | Wall time around native sleeping, including wake-up latency and any retry; guest or skipped delay is zero |
| `overhead_us` | Interval minus simulation, submission, presentation, and actual sleep; includes event polling, workload sampling, and loop and probe bookkeeping |

`sleep_requested_us` is a target and is not part of the sum. The reporter also shows actual minus requested sleep. The probe rejects backward clock boundaries; the reporter rejects missing or out-of-order samples, invalid durations, non-reconciling phase sums, and incomplete trials. The submission and present values are caller wall time: rendering calls can block or defer work, and swap wall time does not specify how long the GPU ran. No additional flush, GPU synchronization, or readback is inserted. Neither probe measures physical display latches or maximum throughput. The [handheld measurements](vita-combat.md) use a separate vblank verification path.

### Earlier interval-only results

The native SDL2 Metal run at 960×544 used 86.7 MiB peak RSS. The mean number of nearby enemies was 86 gathered versus 0 scattered at 96 live, and about 230.5 versus 66.8 at 240 live. The observed cadence stayed near 51.5 FPS despite the 60 Hz simulation. The small spread across workloads makes the desktop frame delay worth measuring separately before attributing the gap to the simulation or renderer.

| Backend | Live | Layout | Intervals | FPS | p95 ms | p99 ms | Max ms | Over 33.3 ms | Over 50 ms |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SDL2 | 96 | Gathered | 773 | 51.44 | 20.810 | 20.820 | 20.825 | 0 | 0 |
| SDL2 | 96 | Scattered | 776 | 51.68 | 20.757 | 20.821 | 20.947 | 0 | 0 |
| SDL2 | 240 | Gathered | 775 | 51.62 | 20.702 | 20.746 | 20.803 | 0 | 0 |
| SDL2 | 240 | Scattered | 778 | 51.71 | 20.772 | 20.807 | 22.822 | 0 | 0 |
| Vita3K | 96 | Gathered | 901 | 59.99 | 19.932 | 20.528 | 20.779 | 0 | 0 |
| Vita3K | 96 | Scattered | 902 | 60.00 | 19.772 | 20.596 | 20.798 | 0 | 0 |
| Vita3K | 240 | Gathered | 902 | 59.93 | 20.106 | 20.603 | 30.564 | 0 | 0 |
| Vita3K | 240 | Scattered | 903 | 59.99 | 20.074 | 20.523 | 20.817 | 0 | 0 |

Stock Vita3K v0.2.1 `4579-3bae7db7` peaked at 387.1 MiB RSS. The guest averaged 84.9 nearby enemies gathered versus 0 scattered at 96 live, and 230.6 versus 66.9 at 240 live. All 24 trials held the requested live count at every sample. The longest interval was 30.564 ms in the third 240-enemy gathered emulator trial.

### Matched 960×544 results

Apple M4 Max, macOS 15.8.3, SDL2 2.32.74 with Metal, and stock Vita3K v0.2.1 `4579-3bae7db7` with Vulkan at 1×. Both native logs confirmed a 960×544 drawable. The four release sweeps ran sequentially with capture off. Each sweep started after three quiet process checks; a system security scan was active in some post-run snapshots, so the on/off differences include possible host variation. Each sweep completed all three pairs per count and passed the live-count and density checks.

| Backend | Workload | Frames | FPS | Mean ms | Median ms | p95 ms | p99 ms | Max ms | Over 1/60 s | Over 33.3 ms | Over 50 ms | Mean change vs. control, ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SDL2 | 96 gathered | 771 | 51.27 | 19.503 | 19.986 | 20.754 | 20.810 | 23.603 | 771 | 0 | 0 | −0.111 |
| SDL2 | 96 scattered | 766 | 50.96 | 19.624 | 20.243 | 20.740 | 20.814 | 25.506 | 766 | 0 | 0 | −0.029 |
| SDL2 | 240 gathered | 764 | 50.77 | 19.695 | 20.348 | 20.737 | 20.807 | 24.876 | 764 | 0 | 0 | −0.021 |
| SDL2 | 240 scattered | 759 | 50.51 | 19.798 | 20.361 | 20.726 | 20.866 | 37.388 | 759 | 1 | 0 | +0.181 |
| Vita3K | 96 gathered | 902 | 59.94 | 16.683 | 16.641 | 20.005 | 20.662 | 33.122 | 441 | 0 | 0 | −0.030 |
| Vita3K | 96 scattered | 901 | 59.93 | 16.687 | 16.562 | 19.974 | 20.649 | 33.707 | 435 | 1 | 0 | −0.006 |
| Vita3K | 240 gathered | 902 | 60.01 | 16.664 | 16.536 | 20.265 | 20.762 | 31.338 | 416 | 0 | 0 | −0.038 |
| Vita3K | 240 scattered | 902 | 60.01 | 16.663 | 16.534 | 20.237 | 20.750 | 27.979 | 410 | 0 | 0 | −0.039 |

Phase distributions below give the range of each statistic across the four workload groups. They use all measured intervals in each group, including outliers.

| Backend | Phase | Mean ms | Median ms | p95 ms | p99 ms | Max ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| SDL2 | Simulation | 0.002–0.003 | 0.002 | 0.003–0.005 | 0.003–0.014 | 0.004–0.443 |
| SDL2 | Submission | 0.114–0.192 | 0.121–0.197 | 0.160–0.289 | 0.300–0.466 | 0.708–1.008 |
| SDL2 | Present | 0.418–0.489 | 0.438–0.482 | 0.647–0.682 | 0.998–1.098 | 2.956–7.290 |
| SDL2 | Requested sleep | 15.928–16.046 | 15.927–16.040 | 16.390–16.418 | 16.407–16.438 | 16.424–16.515 |
| SDL2 | Actual sleep | 18.882–19.059 | 19.392–19.607 | 20.168–20.382 | 20.538–20.561 | 22.913–30.100 |
| SDL2 | Sleep overshoot | 2.836–3.131 | 3.319–3.694 | 4.060–4.088 | 4.141–4.197 | 6.937–20.721 |
| SDL2 | Unaccounted overhead | 0.055–0.086 | 0.052–0.058 | 0.081–0.162 | 0.158–0.430 | 0.511–3.208 |
| Vita3K | Simulation | 0.020–0.038 | 0.017–0.038 | 0.035–0.065 | 0.073–0.116 | 0.325–0.623 |
| Vita3K | Submission | 0.696–0.953 | 0.686–0.917 | 1.130–1.770 | 1.910–2.465 | 4.355–15.136 |
| Vita3K | Swap | 15.664–15.959 | 15.591–15.941 | 19.241–19.273 | 20.000–20.168 | 27.282–32.818 |
| Vita3K | Unaccounted overhead | 0.006–0.008 | 0.005–0.006 | 0.014–0.022 | 0.017–0.040 | 0.177–0.941 |

Vita3K had zero requested and actual explicit sleep throughout. Its guest swap accounts for 94–96% of mean frame time. This is caller wall time in the emulator and cannot establish GPU execution time or physical Vita cadence.

| Backend | Probe | Wall s | CPU | Peak RSS, MiB |
| --- | --- | ---: | ---: | ---: |
| SDL2 | Interval only | 66.64 | 8.93% | 72.2 |
| SDL2 | Phase timing | 66.71 | 9.32% | 70.5 |
| Vita3K | Interval only | 67.24 | 29.46% | 574.0 |
| Vita3K | Phase timing | 67.43 | 28.12% | 574.5 |

Enabling phase timing changed the native mean by −0.111 to +0.181 ms across workloads and changed the Vita3K mean by −0.039 to −0.006 ms. Whole-process CPU changed by +0.39 percentage points on SDL2 and −1.34 on Vita3K. These are observed instrumentation-on/off differences from one sweep per mode. They do not establish a consistent cadence penalty or an isolated per-frame clock cost.

**Native diagnosis:** Subtracting only measured sleep overshoot from the native mean leaves 16.667 ms in every workload to the shown precision. Presentation consumes part of the budget before the limiter decides how long to sleep. As the count rose, submission mean increased by about 0.07 ms and the limiter requested a correspondingly shorter sleep. The remaining 2.836–3.131 ms over budget came from elapsed sleep exceeding the request. The 37.388 ms outlier had both a 7.021 ms present call and a 30.100 ms sleep against a 9.379 ms request.

### Native desktop deadline

Interactive `forest-combat` and `combat-profile` call the same SDL2-only pacer after presentation. The pacer advances a monotonic deadline by exactly 1/60 s each frame, rounding up only when converting a deadline to microseconds for the wait. It blocks for the remaining time and retries the remaining delay if a wait returns early. Work or a wakeup that crosses the deadline skips any remaining wait. Lateness below half a frame shortens the next wait and preserves the cadence; at half a frame late or more, the pacer rebases at the observed completion so it doesn't chase expired deadlines. The pacer never spins. The simulation still uses measured start-to-start elapsed time with its existing accumulator and 100 ms input clamp. Vita still paces through its display path.

For the deadline comparison, build each revision independently from its own worktree with phase timing enabled, then run the native sweeps sequentially. Keep their windows visible and unresized; leave capture, readback, and other workloads stopped. Check `metal output=960x544` in both logs and retain the wrapper's evidence directories. Record host process activity during the run to identify contention.

```sh
COMBAT_PROFILE_PHASES=ON mise exec -- task vita:combat:profile:desktop
SDL_VIDEO_HIGHDPI_DISABLED=1 mise exec -- bash vita/combat/profile.sh mac
```

In the deadline build, requested sleep is the sum of the requests for that frame and actual sleep is elapsed wall time from presentation return through the pacer's return boundary when it waited. Both are zero on a skipped wait. Compare the native phase-on builds directly; the earlier interval-only control estimates measurement overhead rather than a pacing-policy difference.

Each pacing comparison pools three gathered/scattered pairs per enemy count from each release sweep. Each trial starts a fresh simulation, warms up for 500 ms, and records at least five seconds. All runs use Metal at a confirmed 960×544 drawable. Overruns include any interval above 1/60 s at microsecond resolution; also compare the 33.3 ms and 50 ms counts to distinguish small variations from visible stalls.

#### Mac mini deadline comparison

The Mac mini runs used Apple M4, macOS 27.2.1, SDL2 2.32.72, default renderer selection, and the high-DPI override. Both the previous relative limiter and the deadline candidate were built in separate worktrees with phase timing enabled. The Mini's baseline sleep overshot by 4.914–5.044 ms on average; subtracting that difference again leaves a 16.667 ms mean in each workload. Compare the Mini runs to each other; the laptop results below use a different host, OS, and renderer selection setting.

| Workload | FPS before → after | p95 ms | p99 ms | Over 1/60 s | Over 33.3 ms | Over 50 ms | Mean wait requested / actual ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 96 gathered | 46.34 → 59.98 | 24.729 → 22.803 | 24.868 → 23.840 | 696 → 406 | 0 → 0 | 0 → 0 | 15.970 / 20.884 → 12.179 / 15.989 |
| 96 scattered | 46.31 → 59.94 | 24.732 → 22.910 | 24.929 → 24.251 | 696 → 419 | 0 → 0 | 0 → 0 | 15.972 / 20.898 → 12.159 / 16.026 |
| 240 gathered | 46.06 → 59.97 | 24.723 → 22.738 | 24.909 → 24.189 | 693 → 415 | 0 → 0 | 0 → 0 | 15.912 / 20.955 → 12.140 / 15.961 |
| 240 scattered | 46.24 → 59.99 | 24.721 → 22.748 | 24.915 → 24.110 | 695 → 423 | 0 → 0 | 0 → 0 | 15.913 / 20.871 → 12.112 / 15.952 |

All 12 candidate trials reached 59.85–60.08 FPS and passed the live-count and layout checks. The deadline absorbs typical late returns by shortening subsequent waits; average sleep still overshot by 3.810–3.867 ms and p99 stayed near 24 ms. Whole-process CPU rose from 6.62% to 8.20% of one logical CPU (+1.58 percentage points) as the app presented about 30% more frames per second. The wait remains blocking; the measured CPU delta covers the entire app and does not isolate the pacer's cost.

The sweeps ran sequentially with no capture or concurrent builds. Four-second snapshots showed brief Spotlight activity (148.8% in one candidate snapshot) and browser plug-in activity (79.1% in one candidate snapshot); neither sweep recorded a frame over 33.3 ms. The comparison establishes the cadence target on this host. The laptop diagnostics retain the behavior under heavier contention. Both hosts' raw logs are retained locally; `.tools/mini-pacing-20261212-183658` contains the Mini `frames.csv`, `run.log`, reporter output, and process snapshots for each build.

#### First deadline pair under host contention

Both sweeps ran on the M4 Max laptop described above and used `SDL_RENDER_DRIVER=metal` in addition to the high-DPI override. No other benchmark, capture, or build ran during the sweeps. Each started after three low-activity snapshots, but four-second process snapshots during the runs showed ThreatLocker using up to 440.7% CPU for the baseline and 445.5% for the candidate. The candidate's second 96-scattered trial recorded four hitches, including a 322.308 ms frame with 322.027 ms spent around a 14.735 ms sleep request. Its third repeat ran at 59.96 FPS with no intervals over 33.3 ms. The stalls were observed during a contended sweep; the snapshots cannot attribute individual stalls to a specific process.

| Workload | FPS before → after | p95 ms | p99 ms | Over 1/60 s | Over 33.3 ms | Over 50 ms | Mean wait requested / actual ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 96 gathered | 50.69 → 59.69 | 20.798 → 19.867 | 22.377 → 20.660 | 762 → 409 | 1 → 1 | 0 → 1 | 15.770 / 18.824 → 13.406 / 15.931 |
| 96 scattered | 50.97 → 56.38 | 20.803 → 20.516 | 24.027 → 33.557 | 766 → 420 | 1 → 9 | 0 → 4 | 15.848 / 18.802 → 13.315 / 16.904 |
| 240 gathered | 50.84 → 59.72 | 20.803 → 19.864 | 21.752 → 20.559 | 764 → 415 | 1 → 0 | 0 → 0 | 15.731 / 18.736 → 13.384 / 15.929 |
| 240 scattered | 50.89 → 59.91 | 20.795 → 19.732 | 21.535 → 20.466 | 765 → 416 | 0 → 0 | 0 → 0 | 15.737 / 18.719 → 13.333 / 15.749 |

Whole-process CPU was 10.76% before and 10.93% after, an observed difference of 0.17 percentage points. The deadline reduced the requested wait and the common frame intervals. It still relies on the scheduler to resume the sleeping thread; carrying the next deadline corrects cadence after a small overrun without preventing wake-up jitter or masking a long hitch. The raw `frames.csv` and `run.log` files are in `.tools/mac-profile.uzAhAEUu` and `.tools/mac-profile.a6wZfdr8`; `.tools/pacing-20261212-182817` holds the reports and host activity snapshots.

Two attempts to repeat the comparison on the laptop with default renderer selection did not launch. The quiet preflights timed out during a competing Unity build and recurring security scans; `.tools/pacing-20261212-183144` and `.tools/pacing-20261212-183510` contain those snapshots.

### Diagnostic run under host load

An initial phase run used a 1920×1088 native drawable because of display scaling. Host indexing and security scans were active, and a Unity build overlapped the emulator batch. Keep those runs out of the matched overhead estimate. Median native submission was 49–58 µs and median presentation was 119–174 µs, versus 3.81–4.09 ms of median sleep overshoot. The two near-one-second native stalls occurred inside `SDL_RenderPresent`. Vita3K's median swap was 16.21–16.36 ms, with no explicit loop sleep. Its longest interval was 208.611 ms, of which 207.774 ms was inside the guest swap. The slow present intervals show where those threads stalled; they do not identify which host or driver component produced the stall.

| Backend | Workload | Frames | FPS | Mean ms | Median ms | p95 ms | p99 ms | Max ms | Over 1/60 s | Over 33.3 ms | Over 50 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SDL2 | 96 gathered | 703 | 46.79 | 21.374 | 20.758 | 20.814 | 21.178 | 964.341 | 703 | 1 | 1 |
| SDL2 | 96 scattered | 696 | 46.33 | 21.586 | 20.745 | 20.807 | 21.389 | 1106.513 | 696 | 2 | 1 |
| SDL2 | 240 gathered | 740 | 49.19 | 20.329 | 20.480 | 20.906 | 36.064 | 100.769 | 740 | 9 | 4 |
| SDL2 | 240 scattered | 686 | 45.66 | 21.899 | 20.710 | 22.726 | 70.466 | 466.382 | 686 | 18 | 12 |
| Vita3K | 96 gathered | 902 | 60.01 | 16.665 | 16.608 | 20.179 | 20.697 | 28.200 | 418 | 0 | 0 |
| Vita3K | 96 scattered | 878 | 58.47 | 17.102 | 16.598 | 20.333 | 23.242 | 208.611 | 403 | 4 | 3 |
| Vita3K | 240 gathered | 847 | 56.38 | 17.737 | 16.605 | 21.829 | 61.192 | 141.041 | 413 | 21 | 11 |
| Vita3K | 240 scattered | 893 | 59.40 | 16.836 | 16.650 | 20.193 | 26.663 | 81.770 | 438 | 5 | 3 |

Whole-process CPU and peak RSS were 2.96% and 75.2 MiB on SDL2, and 9.26% and 574.2 MiB in Vita3K. Interval-only controls were 2.73% and 72.9 MiB on SDL2, and 7.72% and 571.9 MiB in Vita3K. Phase-enabled minus interval-only mean frame time varied from +0.264 to +1.924 ms per workload on SDL2 and −0.818 to +0.955 ms per workload in Vita3K; the transient stalls confound these deltas.

## Four-count combat stress profile

Set `COMBAT_PROFILE_STRESS=ON` to measure 96, 240, 500, and 1,000 enemies in one phase-enabled probe. This build alone raises the simulation and scene storage to 1,000 enemy and drop slots; the ordinary game, handheld benchmark, and two-count profile are still capped at 240. The four-count Vita3K package has its own title ID, `MBVK00007`. The controls keep their existing starting positions. For 500 and 1,000, both layouts use a 32-column grid centered within the arena, with spacing 0.75 for Gathered and 2.25 for Scattered. Defeated enemies respawn in the same slot. The 96 and 240 controls in the stress build also scan the larger storage arrays.

```sh
COMBAT_PROFILE_STRESS=ON COMBAT_PROFILE_PHASES=ON VITA_PROFILE_MAC_DIR=.tools/profile-stress-mac \
  VITA_PROFILE_VITA_DIR=.tools/profile-stress-vita mise exec -- task vita:combat:profile
SDL_VIDEO_HIGHDPI_DISABLED=1 VITA_PROFILE_MAC_DIR=.tools/profile-stress-mac \
  mise exec -- bash vita/combat/profile.sh mac --stress
SDL_VIDEO_HIGHDPI_DISABLED=1 VITA_PROFILE_VITA_DIR=.tools/profile-stress-vita \
  mise exec -- bash vita/combat/profile.sh vita3k --stress
```

Run one backend at a time with capture and readback off. Each sweep runs 24 trials (three pairs per count) with the same 500 ms warmup, five-second measurement window and 250 ms crowding samples as the two-count probe. Allow about 132 seconds plus startup per sweep. The wrapper allows up to 180 seconds for the emulator. Verify the native renderer reports `metal output=960x544`. Keep each wrapper evidence directory. Recompute the phase report with `mise exec -- uv run --no-project python vita/combat/report.py <frames.csv> --stress --run-log <run.log>`. `--stress` requires all four counts and rejects incomplete trial data. The probe reports a trial failure on unsupported simulation capacity, scene allocation/submission failure, or a failed live-count/density check.

The scene vertex bound covers the ground, 84 tree boxes, two portal boxes, the player, the shot, and all enemy and drop slots together. At 1,000 slots that bound is 63,216 GXM vertices; the reserved vertex array uses 1,193,472 bytes of the 2 MiB libvita2d pool. The emulator's host RSS and swap times do not establish device memory headroom, hardware frame pacing, or GPU execution time.

### Mac mini stress results

Apple M4, macOS 27.2.1, SDL2 2.32.72 and Metal at a confirmed 960×544 drawable. The native release sweep passed all 24 trials and all live-count/density checks. The phase columns are per-frame means, pooled across the three repeats for each layout; presentation is caller wall time. Near is the sampled mean number of enemies within eight world units of the player.

| Native workload | FPS | p95 / p99 ms | Over 33.3 / 50 ms | Near | Simulation / submission / present / wait ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 96 gathered | 59.97 | 22.915 / 24.268 | 0 / 0 | 85.7 | 0.004 / 0.133 / 0.411 / 15.993 |
| 96 scattered | 59.98 | 23.336 / 24.430 | 0 / 0 | 0.0 | 0.004 / 0.132 / 0.403 / 16.010 |
| 240 gathered | 59.97 | 22.779 / 23.992 | 0 / 0 | 230.5 | 0.004 / 0.198 / 0.417 / 15.939 |
| 240 scattered | 59.99 | 22.793 / 23.984 | 0 / 0 | 66.8 | 0.004 / 0.202 / 0.422 / 15.926 |
| 500 gathered | 59.97 | 22.631 / 24.006 | 0 / 0 | 477.6 | 0.005 / 0.314 / 0.445 / 15.793 |
| 500 scattered | 60.00 | 22.937 / 23.952 | 0 / 0 | 149.6 | 0.005 / 0.314 / 0.444 / 15.788 |
| 1,000 gathered | 60.00 | 22.583 / 23.879 | 0 / 0 | 881.4 | 0.007 / 0.547 / 0.491 / 15.505 |
| 1,000 scattered | 59.96 | 22.760 / 23.770 | 0 / 0 | 151.8 | 0.006 / 0.542 / 0.490 / 15.521 |

Native peak process RSS was 87.3 MiB, and whole-process CPU was 9.11% of one logical core. Submission rose from roughly 0.13 ms at 96 enemies to 0.55 ms at 1,000; the deadline compensated with a shorter wait. Native pacing held through 1,000, and the run remained paced rather than measuring peak throughput.

Stock Vita3K v0.2.1 `4579-3bae7db7` ran on the same Mini with the SDL frontend, Vulkan 1× and v-sync. The guest also completed all 24 trials and all live-count/density checks.

| Vita3K workload | FPS | p95 / p99 ms | Over 33.3 / 50 ms | Near | Simulation / submission / swap / wait ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 96 gathered | 60.00 | 23.357 / 24.165 | 0 / 0 | 85.8 | 0.027 / 0.609 / 16.017 / 0.000 |
| 96 scattered | 60.00 | 22.905 / 24.564 | 0 / 0 | 0.0 | 0.028 / 0.611 / 16.017 / 0.000 |
| 240 gathered | 60.01 | 23.609 / 24.686 | 0 / 0 | 230.7 | 0.039 / 0.788 / 15.826 / 0.000 |
| 240 scattered | 60.01 | 23.130 / 24.313 | 0 / 0 | 66.8 | 0.046 / 0.805 / 15.802 / 0.000 |
| 500 gathered | 60.02 | 23.060 / 24.280 | 0 / 0 | 477.6 | 0.061 / 1.118 / 15.472 / 0.000 |
| 500 scattered | 59.97 | 23.524 / 24.357 | 0 / 0 | 149.5 | 0.076 / 1.114 / 15.474 / 0.000 |
| 1,000 gathered | 60.02 | 23.572 / 24.569 | 0 / 0 | 880.6 | 0.117 / 1.768 / 14.764 / 0.000 |
| 1,000 scattered | 59.96 | 23.562 / 24.415 | 0 / 0 | 151.8 | 0.137 / 1.733 / 14.793 / 0.000 |

Vita3K peak host RSS was 396.1 MiB, including the emulator. Guest submission grew from about 0.61 ms at 96 to 1.77 ms at 1,000 while the swap's caller wall time fell from about 16.0 to 14.8 ms. The app does no explicit sleep here. Both sweeps remained paced through 1,000; submission was the largest measured increase outside waiting on both backends. Neither sweep reached a throughput limit or measured a physical Vita at the larger counts.

The sweeps ran sequentially without capture. The four-second process snapshots showed no competing benchmark, build, or scan; one emulator snapshot showed WebKit at 59.5% CPU. The Mini retains both raw frame CSVs, logs, phase reports, and load snapshots under `.tools/stress-20261212-184841`.

## Run

Use the [Vita3K desktop release](https://github.com/Vita3K/Vita3K/releases/tag/continuous) with the SDL frontend and GNU `timeout`. Put the macOS app in `.tools/Vita3K.app` or set `VITA3K` to the executable. Run from the repository root:

```sh
bash vita/runtime/verify.sh
```

Leave the controls idle. The script creates a fresh `.tools/orbit.*` directory for the virtual filesystem, config and launch log. Vita3K can still write its ordinary application logs and shader cache. The script passes the VPK directly for installation and launch, stops the emulator after 20 seconds and compares the guest's `ux0/data/runtime-orbit/log.txt` against `vita/runtime/expected.txt`. A missing or incomplete log fails the check.

On Apple silicon with Vita3K v0.2.1 `4579-3bae7db7` and Vulkan, a fresh profile without firmware produced the expected left, center, right, center, left sequence at frames 0, 60, 120, 180 and 240. The samples come from the submitted buffer after the display calls succeed, not a screenshot of the compositor. Missing firmware fonts and preloaded modules were logged but did not prevent this scene from running.

For an interactive run, launch the VPK directly. Hold Cross to freeze motion and press Start to exit.

```sh
.tools/Vita3K.app/Contents/MacOS/Vita3K --frontend sdl .tools/vita-runtime-build/megabonk-vita-runtime.vpk
```

## Accelerated rendering

`mise exec -- task vita:runtime:gxm` builds `MBVK00004` in `.tools/vita-runtime-gxm/`. It shares the scene and vita-runtime platform, logging and input code with the reference. It uses libvita2d's precompiled shaders and submits 13 triangle strips through GXM per frame. The software rasterizer is excluded from this executable. This tests a native graphics backend, not upstream vitaGL.

For interactive use, launch the accelerated VPK with stock Vita3K:

```sh
.tools/Vita3K.app/Contents/MacOS/Vita3K --frontend sdl .tools/vita-runtime-gxm/megabonk-vita-runtime.vpk
```

### Verify Vulkan output on macOS

Vita3K disables Vulkan memory mapping on macOS. Even with surface sync enabled, the guest can read black pixels from display memory. The readback build below uses Vita3K's own `dump_frame` on the render thread after presentation. With `ORBIT_READBACK` set, it logs the three center-row pixels from up to 480 rendered frames. GPU readback stalls rendering, so do not use these runs for performance measurements.

Build this diagnostic copy once from the repository root with Xcode, CMake, Ninja, ccache, OpenSSL and Qt 6.11 with Multimedia. Set `Qt6_ROOT` to the Qt macOS installation if needed. The patch also selects the bundled MoltenVK library, removes the obsolete `-ld64` linker argument and supplies a compiler launcher that puts Homebrew's Qt 5 headers after Qt 6.

```sh
git clone https://github.com/Vita3K/Vita3K.git .tools/vita3k-orbit
git -C .tools/vita3k-orbit checkout --detach 0e52e417721580f64653f7e01dfdcf60510e2d83
git -C .tools/vita3k-orbit submodule update --init --recursive --depth 1 --jobs 8
git -C .tools/vita3k-orbit apply --unidiff-zero "$PWD/vita/runtime/vita3k-readback.patch"
mise exec -- cmake -S .tools/vita3k-orbit --preset macos-ninja -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_CONFIGURATION_TYPES=Release -DCMAKE_CXX_COMPILER_LAUNCHER="/bin/sh;$PWD/.tools/vita3k-orbit/qt-first.sh"
mise exec -- cmake --build .tools/vita3k-orbit/build/macos-ninja --config Release --target vita3k -j 7
ln -s "$PWD/.tools/vita3k-orbit/build/macos-ninja/bin/Release/Vita3K.app" .tools/Vita3K-readback.app
bash vita/runtime/test_readback.sh
bash vita/runtime/verify.sh gxm
```

`VITA3K` overrides the executable for either mode. The accelerated check requires guest progression through tick 240 and independently matches the left, center, right, center, left sequence in the Vulkan output. Presentation can repeat or skip frames, so the sample numbers are not guest tick numbers. Each match checks the marker and both background pixels against the software reference, allowing one unit of green interpolation rounding.

On the Apple M4, Vulkan samples 0, 55, 115, 173 and 234 matched all three pixels exactly. The guest reached tick 240 while reporting black display memory. The renderer readback confirms the accelerated path in the emulator only.

## Combat with focus-free emulator controls

`mise exec -- task vita:combat:runtime` packages the portable combat simulation as `MBVK00005` in `.tools/vita-combat-runtime/megabonk-vita-combat.vpk`. It shares the existing GXM renderer and game loop with the [hardware build](vita-combat.md), using vita-runtime for input and logging. The runtime variant downloads the pinned ABeeZee font and its OFL license from Google Fonts, verifies their hashes and packages both so the menus work without firmware fonts. The original `vita:combat` target uses the system font and its original controller path.

Run `mise exec -- task vita:runtime:desktop` for the controller mapping and reference renderer checks.

For automation, apply `vita3k-control.patch` **after** the readback patch above and rebuild. Use a dedicated copy of the app with `portable/` beside it. Set `VITA_MCP_REPO` to a checkout of `vita_mcp` containing `src/vita_mcp/control.py`; the game harness tools below need revision `91bcd3d` or later. The stock MCP server and stock emulator alone do not implement this protocol.

```sh
git -C .tools/vita3k-orbit apply "$PWD/vita/runtime/vita3k-control.patch"
mise exec -- cmake --build .tools/vita3k-orbit/build/macos-ninja --config Release --target vita3k -j 7
mkdir -p .tools/control/portable/fs/ux0/data
ditto .tools/vita3k-orbit/build/macos-ninja/bin/Release/Vita3K.app .tools/control/Vita3K.app
export VITA3K_BIN="$PWD/.tools/control/Vita3K.app/Contents/MacOS/Vita3K"
export VITA3K_DATA="$PWD/.tools/control/portable"
export VITA_MCP_STATE="$PWD/.tools/control/state"
export VITA_MCP_CONTROL_DIR="$PWD/.tools/control/socket"
mkdir -p -m 700 "$VITA_MCP_CONTROL_DIR"
mise exec -- uv run --project "$VITA_MCP_REPO" --frozen python vita/combat/verify_runtime.py
```

The macOS socket path including `/PID.sock` must be shorter than 104 bytes. Only the patched process opens it, and only when its directory belongs to the current user and denies group and other access. The server sends controller state directly to player one and captures the game surface from the render thread. `request_quit` asks SDL to close. Leave `ORBIT_READBACK` unset for this check.

The verifier deploys the VPK, checks one pixel against the setup screenshot, selects 96 enemies, returns to the title, enters normal play, moves the player and checks shutdown. It saves `setup.png`, `benchmark-96.png` and `play.png` in the build directory. The 240-enemy setup also rendered in a separate MCP run. These are functional checks, not frame-rate measurements.

## Debug command channel

The Forest and offline builds can carry a debug-only command queue that mirrors the PC development harness. It is compiled in only when the build is started with `COMBAT_HARNESS=ON` (default `OFF`, and refused for variants other than `forest` and `offline`), so default and shipping packages contain no queue code, and `vita/build.sh` fails a build whose VPK contains any (see [Keeping the harness out of releases](development.md#keeping-the-harness-out-of-releases)). Setup, the profile layout and the assisted versus played rule are in the [Vita harness](development.md#vita-harness) section of the development guide:

```sh
COMBAT_HARNESS=ON bash vita/build.sh vita offline .tools/vita-offline-harness
```

The control socket above carries only frames, buttons and quit, so the queue lives in the guest's data folder, which Vita3K maps to the host: `ux0:data/<app>/harness/` (`ux0/data/<app>/harness/` under the emulator profile). It has the same layout as the PC harness: the host writes `commands/<name>.json` (write a `.tmp` file and rename it), the game polls about four times a second, moves the file to `processing/`, writes `results/<name>.json`, then moves the command to `done/` or `rejected/`. Only files ending in `.json` are read, at most four per poll, and the game looks at the first 64 directory entries.

A result is `{"command":"<verb>","ok":true,"result":{...}}` or `{"command":"<verb>","ok":false,"error":"..."}`. A malformed, unknown, missing-verb or oversized (over 512 bytes) command gets an error result and is moved to `rejected/`; none of them stops the loop. The native SDL2 builds read the queue folder from `COMBAT_HARNESS_DIR` and ignore the queue when it is unset.

`state` returns the screen and phase, tick, `player.position` as `[x, z]` (the Vita preview is planar, unlike the PC harness's `[x, y, z]`), `tier`, `stage`, `shield` (`null` in builds without offline content), `character`, `health`, `enemies`, `enemyKinds` (live counts by enemy name), `bossSpawned`, `bossDefeated`, `portalOpen`, `finalSwarm`, `finalArena`, `shrine` as `[x, z]`, `encounter` as `[x, z]` (the next coffin or grave-chain step, `null` elsewhere), and in offline builds `gold`, `chests` (the stage's chest count), `nextChest` as `[x, z]` (the first closed chest), `offered` (the item an open chest holds, or `null`) and `items` (held counts by name), `invulnerable`, `spawns`, `frozen` and `assisted`. The `screen=… phase=… tick=…` log line is unchanged.

The gameplay commands use the PC command names and argument names, and each acts through the game's own functions: a teleport the map refuses, or an interaction the game would not accept from where the player stands, is refused and reported rather than forced. Positions are `[x, z]` pairs, and `cell` is the Forest grid index `[cx, cz]` (0 to 14 on each axis), which teleports to the cell center. Desert has no cells: its positions are measured from the map center, a `cell` argument is refused and the `teleport` result carries `"cell":null`.

| Command | Arguments | Result |
| --- | --- | --- |
| `teleport` | exactly one of `position` (2 numbers) or `cell` (2 integers) | `position`, `cell`. Errors when no run is active, the player is not in play (defeated, exited or in the level-up panel), or the spot is outside the map. A 3-number `position` is an error because the preview has no height. |
| `invulnerable`, `vulnerable` | none | `invulnerable`. Enemy hits stop costing shield or health until `vulnerable` or the next run start. |
| `spawns` | `enabled` (boolean) | `spawns`. Off stops ambient and final-swarm spawns; enemies already alive stay, and the shrine boss still spawns when interacted with. The next run start turns spawns back on. |
| `freeze`, `resume` | none | `frozen`. Stops the simulation clock (no ticks, so enemies, spawns and the run timer hold still) while rendering, `state`, `teleport` and the other commands keep working, which holds a staged frame still. Marks the run assisted; the next run start clears it. |
| `kill-enemies` | `target`: `nearest`, `all` or `bosses` | `target`, `found`, `killed`, `bossesFound`, `stageBossDied`, `truncated` and `enemies`, each entry carrying `id`, `name`, `boss`, `stageBoss`, `hpBefore` and `hpAfter`. Kills run the normal defeat rules (experience drops, kill count, boss portal). `enemies` lists at most 8 entries and `truncated` says when more were killed. |
| `interact` | optional `type` (substring of `shrine`, `final-arena`, `portal`, `victory-exit`, `chest` or `encounter`; `chest` opens the chest in reach if the run has the gold; `encounter` starts the next Graveyard coffin or Desert grave-chain fight and needs the player within 5 units of the position `state` reports as `encounter`), `maxDistance` (positive number) | `interacted`, `name`, `type`, `distance`, `canInteract`, `candidates`, and `reason` when refused. Only the one interactable the current state offers is a candidate. Out of range or unavailable returns `interacted:false` with `ok:true`, as on PC; nothing matching the filters is an error. `force` is an error: the preview never skips the game's interaction rules. The press does what the interact button does, including the CL4NK desert quest unlock and the progress save when it ends the run. |
| `dismiss-levelup` | optional `choice` (non-negative integer, default 0) | `dialogWasOpen`, `chosen` (the offer name, `null` when no panel was open). A `choice` beyond the offered upgrades is an error and leaves the panel open. With a chest open, choice 0 takes its item and 1 leaves it. |
| `load-level` | optional `character` (`Sir Oofie`, `Fox` or `CL4NK`, case and punctuation ignored), `map` (offline builds), `tier` (0 to 2), `stageIndex` (0 up to the tier), `seed` | `character`, `tier`, `stage`, `seed`. Starts a run through the same path as the character screen. Omitted fields keep the character and tier shown on the character screen, stage 0 and a clock-derived seed. A later stage is reached by taking the earlier stages' shrine, boss and portal through the game's own rules, so `seed` is the starting seed and the reported one is the seed of the stage reached. A tier, stage, character or map the preview lacks returns an `unsupported …` error; `map` takes the PC's `eMap` numbers (Forest 1, Desert 2, Graveyard 8) and `path` is always unsupported; the forest build has one character and no tiers, so only a plain `load-level` works there. |

The run setup commands reach a test state without farming or waiting. They exist in the offline build only; the Forest build answers `unsupported: needs the offline build`. Each needs a live, unpaused run that has not ended, and a refused command changes nothing. Names ignore case and punctuation.

| Command | Arguments | Result |
| --- | --- | --- |
| `gold` | optional `amount` (integer 0 to 16777216) | `before`, `after`. Without `amount` it only reads. A set does not move quest or earned-gold counters. |
| `item` | `name` (the item's display name), optional `amount` (0 to 99) | `item`, `before`, `after`. Without `amount` it only reads. Raising grants the item as a pickup would. |
| `xp` | `amount` (1 to 1000000, before the XP multiplier) | `amount`, `level`, `menuOpen`. Opens the normal level-up menu when it is due; `level` rises once the menu is answered. Errors when the player is not in play. |
| `set-offer` | `name`, optional `slot` (0 to 2, default 0), optional `rarity` (`common` to `legendary`, default `common`) | `window`, `slot`, `name`, `rarity`. In a level-up it replaces the offer in `slot`; weapon stats still roll. `rarity` is refused for an upgrade the run does not hold, whose result says `new`. Also refused: an upgrade at its max level, one that is locked or has no free slot, and one already in another slot. In a chest `name` is the item, and `slot` and `rarity` are refused. A shrine window and no window are errors. |
| `dismiss-offers` | at most one of `choice` (as in `dismiss-levelup`) or `skip` (boolean) | `windowWasOpen`, `window` (`level-up`, `chest` or `shrine`), `action` (`choose`, `skip` or `close`), `closed`, `reason`. With neither argument the window closes without a reward: a level-up still gains its level and spends no charge, a chest item is left and a shrine gives nothing. `skip` works on a level-up only and needs a skip charge; without one `closed` is false. When surplus XP opens another menu at once, `closed` is true and `reason` is `the next level-up opened`. |
| `spawn-enemy` | `name` (an `EnemyData` id such as `Goblin`), optional `distance` (above 0 to 30, default 3.5), `lateral` (-30 to 30, default 0), `count` (1 to 20) | `name`, `requested`, `spawned`, `enemies` (`id` and `position`, at most 8). Places the group ahead of the camera in world units, side by side 1.4 apart, at the kind's normal HP, also while `spawns` is off. Spots the map refuses are skipped. Stage bosses and kinds the preview lacks are errors. |
| `damage` | `amount` (1 to 99), optional `nonlethal` (default true, keeps 1 HP) | `requestedDamage`, `actualDamage`, `healthBefore`, `healthAfter`, `blocked`, `reason`. Takes health directly, past the shield, armor and evasion, then runs the normal hurt and defeat steps. `reason` is `invulnerable`, `damage-cooldown` or `nonlethal-floor` when blocked. |
| `timescale` | `value` (integer 1 to 10) | `value`. Multiplies the time each frame gives the simulation until the next run start. The simulation still takes whole 60 Hz ticks, so a seed gives the same run. |
| `enemies` | optional `name` (an `EnemyData` id), `limit` (1 to 8, default 8) | `total`, `truncated`, `enemies` (`id`, `name`, `position`, `distance`, `hp`, `damage`, `speed`), nearest first. Read-only. `damage` and `speed` are the values the tick uses, in PC units and PC units per second; `position` and `distance` are world units. |

`state.enemyKinds` and `kill-enemies` keep their older names (`enemy`, `enemy-strong`), while `spawn-enemy` and `enemies` use the content ids. A new enemy kind gets its id with its base stats in `ENEMY_BASE` in `vita/combat/combat.c`.

Every successful result carries `assisted`. It is true once any command has changed the run (a teleport, kills, `invulnerable`, `spawns` off, an interaction, a panel choice or a load) and stays true until the next run start, which clears it together with `invulnerable` and `spawns`. A run that shows `assisted: true` is a framing or regression aid and is not evidence of a played route. A `load-level` does not check unlock progress, so it can start tier 3 or CL4NK on a profile that has not earned them. It also saves progress, silver and quest flags exactly as a played run does, and the bosses taken to reach a later stage count as kills, so use a scratch profile for it.

In the offline preview `state` also carries `paused`. While the [pause panel](vita-offline.md#pausing) is open, `teleport`, `kill-enemies`, `interact` and the run setup commands are refused, `load-level` closes the panel, and the `resume` command still only undoes `freeze`.

Queued commands are applied at the start of a frame, ahead of controller input, so a command that ends a run (the victory exit, for example) is saved the same frame as a button press would be. Commands the PC harness has that are not listed here, such as `silver` and `kill`, answer `unknown command`.

The queue, the JSON field reader and the commands are tested by `vita/combat/test_harness.c`, which `uv run pytest tests/test_vita_offline_play.py` builds with `-DCOMBAT_HARNESS` and AddressSanitizer plus UndefinedBehaviorSanitizer (the other offline fixtures build without them) and runs against a scratch queue folder. `test_harness_forest.c` checks the Forest-only answers, and a desktop build with `COMBAT_HARNESS=ON` also runs the timescale through the frame loop. The tests include running every prefix of each command through the parser on an exact-size heap buffer.

### Driving the queue from the vita MCP server

The `vita_mcp` server (revision `91bcd3d` or later, `docs/harness.md` in that repository) exposes the commands as tools named as on PC: `state`, `teleport`, `invulnerable`, `spawns`, `kill_enemies`, `interact`, `dismiss_levelup` and `load`, and from revision `fce8a3e` the run setup commands as `gold`, `item`, `xp`, `set_offer`, `dismiss_offers`, `spawn_enemy`, `damage`, `timescale` and `enemies`. Each takes `variant` (`offline` for `MBVK00009`, `forest` for `MBVK00008`; omitted, it follows the running title) and `timeout`. The differences from the PC tools follow the contract above: positions are `[x, z]`, `interact` has an optional `type` and no `force`, and `load` takes `character`, `map` (from revision `fce8a3e`), `tier`, `stage` and `seed` instead of a level file. `force`, `level` and `unseeded` are accepted only to be refused before anything is sent.

The tools run only against a dedicated profile: `VITA3K_DATA` is a real directory named `portable`, `VITA3K_BIN` is the patched Vita3K beside it, and the profile holds a `.vita-mcp-harness` marker file that you create. Anything else is refused before a file is written. Use a scratch profile: the game's own `load-level` and `interact` save progress inside it. A profile copied from another one keeps the source's absolute `pref-path` in `config.yml`, so point it at the copy's `fs` folder before launching.

A result is `{"command","ok":true,"result":{...},"assisted":bool}` with the game's result unchanged. `assisted` is `true` for every tool except the reads (`state`, `enemies`, and `gold` or `item` without an amount), whatever the game reports, and for a read it is the game's own flag. Only `state` is usable inside a played route; every other tool marks the run as harness-assisted.

The same revision adds `play_route`, which plays a scripted Forest route (`character`, `tier` 0 to 2 for displayed Tier 1 to 3, `first_stage` and `last_stage`) and returns per-stage outcomes, timings and screenshot paths (`docs/route.md` in that repository). Its `played` mode uses only controller input plus `state`, starts through the menus, reports a locked tier or character instead of working around it, and fails with cause `assisted` if the game's own `assisted` flag is not false at the end. Its `assisted` mode starts with `load` (which bypasses unlock checks, stated in the result), makes the player invulnerable, and lists every harness command it sent. Desert and Graveyard are refused as missing from the preview. A failed route reports the stage reached and its cause (`death`, `stuck`, `timeout`, `locked` and others) and returns the game to the title screen by Start presses; a played fight has no enemy positions in `state`, so deaths are a normal outcome and the caller retries.
