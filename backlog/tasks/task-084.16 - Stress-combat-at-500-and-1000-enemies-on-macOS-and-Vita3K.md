---
id: TASK-084.16
title: Stress combat at 500 and 1,000 enemies on macOS and Vita3K
status: Done
assignee: []
created_date: '2026-12-12T22:15:00Z'
updated_date: '2026-12-21T05:32:02Z'
labels:
  - vita
  - performance
dependencies:
  - TASK-084.15
documentation:
  - docs/vita-runtime.md
  - docs/vita-combat.md
parent_task_id: TASK-084
ordinal: 372000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Use the corrected native pacing and phase breakdown to find the next performance limit. Retain 96 and 240 as controls and keep the handheld baseline reproducible.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Automated boundary tests cover both counts, capacity overflow, simulation storage and render buffer limits.
- [x] #2 Three matched pairs per count and backend verify live counts and density contrast, or report an explicit resource limit without silently reducing the workload.
- [x] #3 Publish reproducible results for all four counts with phase timings, frame percentiles, hitch counts and peak process memory; distinguish emulator results from device limits.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Work on the Mini from the validated desktop deadline branch, with a dedicated branch and isolated build outputs.
2. Write red boundary tests for 500 and 1,000 enemies, rejected overflow without partial changes, worst-case scene submission, and all four profile schedules and reports.
3. Add an opt-in stress profile build, preserving the ordinary and 96/240 handheld paths. Keep the two existing layouts at 96/240 and center larger grids in the arena. Check real render buffer and workload failures explicitly.
4. Run phase-enabled native Metal and stock Vita3K sweeps sequentially on the Mini; validate all three matched pairs per count and retain raw frame/phase, process memory, density, and contention evidence.
5. Run regression checks and task check on the Mini, document how to reproduce the runs and interpret emulator versus hardware results, and commit on the unmerged branch.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
On the Mini, the existing suite passed the ordinary cases and failed all three stress counterparts as expected (240-slot storage, 12-trial schedule, and missing four-count reporter mode). The worst-case desktop render fixture also failed to build against the old void render result.

The Mini's eight focused simulation/schedule/report tests and stress SDL render CTest passed. The 1,000-slot geometry bound fits the unchanged GXM transient pool, and stress builds report rejected capacity or render failures explicitly. Release phase builds are separate from the normal profile; the stock emulator stress package validates as MBVK00007. Both 24-trial sweeps are queued sequentially on the Mini.

The native SDL2/Metal sweep completed all 24 trials at confirmed 960×544. All eight workload/layout groups pooled at 59.96–60.00 FPS with no intervals above 33.3 ms, and the 1,000-enemy pairs held full live count and density contrast. Native peak RSS was 87.3 MiB; mean submission rose from about 0.13 ms at 96 to 0.55 ms at 1,000. The stock emulator sweep is next in the same sequential run.

Both Mini sweeps passed all 24 trials and every live-count/density comparison, including 1,000 without reducing workload. In stock Vita3K Vulkan 1×, 59.96–60.02 FPS and 396.1 MiB peak emulator RSS; neither backend had an interval over 33.3 ms. Mean Vita3K submission grew from ~0.61 ms at 96 to ~1.77 ms at 1,000, and swap wall time shortened. Both stayed paced, so these results do not establish a throughput or physical Vita limit. docs/vita-runtime.md publishes all workload/layout rows and reproduction commands; raw data remain on the Mini in .tools/stress-20261212-184841.

Committed the opt-in stress implementation and docs on the Mini as 513985b. Ordinary desktop CTest, stress CTest in software and with native Metal selected, an AddressSanitizer/UndefinedBehaviorSanitizer stress render run, ten focused Python tests, VPK validation for MBVK00002/5/6/7 and task lint all passed. Full task check built the mod and passed Go and the 2,960 .NET tests; Python reported 2,998 passes, 8 failures and 4 errors. An unchanged 81f6908 Mini worktree reproduced the exact failure/error test set (missing KF1 inputs and unavailable x86_64 execution), with 2,995 Python passes. Leave task check open and the task In Progress.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Completed both four-count sweeps through 1,000 enemies with no workload reduction. Results cover native macOS and Vita3K; the physical Vita limit remains unmeasured.

Verified on merged main at `9b8a7b29`. Full `task check` passed with zero test exclusions after selecting the pinned .NET 10 runtime and regenerating the local offline catalog with `task vita:offline:content`. The run passed 3,090 .NET tests, 3,582 Python tests, Go tests and lint. The separate Vita suite passed all 72 tests.
<!-- SECTION:FINAL_SUMMARY:END -->
