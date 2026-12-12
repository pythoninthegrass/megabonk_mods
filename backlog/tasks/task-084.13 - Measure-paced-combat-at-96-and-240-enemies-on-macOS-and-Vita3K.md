---
id: TASK-084.13
title: Measure paced combat at 96 and 240 enemies on macOS and Vita3K
status: In Progress
assignee: []
created_date: '2026-12-12 20:40'
updated_date: '2026-12-12 22:16'
labels: []
dependencies: []
parent_task_id: TASK-084
ordinal: 369000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Compare desktop and emulator frame cadence at matching densities and measure host process memory.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Exercise three pairs per count on both backends
- [x] #2 Capture interval distributions, workload and process memory
- [x] #3 Document reproducible procedure and limitations
<!-- AC:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Use the shared trial scheduler and summary code with a dedicated timed build of each backend. Record post-frame timings over five seconds after warmup, verify live counts and density, sample process RSS externally and document results separately from device measurements.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Native release probe: 12 complete 960x544 Metal trials, live counts and paired density checks passed. Raw frame totals reproduced all native summaries. Pooled cadence 51.44–51.71 FPS, no intervals over 33.3 ms, peak RSS 90,914,816 bytes. Timings include pacing.

Local commit 6c601d1. All 24 trials passed density checks, 6710 intervals below 33.3 ms. Desktop test and both standard VPK checks passed. Full check 2994 passed with the same 8 failures and 4 errors in KF1 and x86 tests.

Commit prepared for main: a2b84cd.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Add release profiling targets and raw CSV validation for paired 96/240 workloads. SDL2 averaged 51.44–51.71 FPS including sleep, Vita3K 59.93–60.00 including swap. Peak host RSS 86.7 and 387.1 MiB respectively. Document the results and timing boundaries in docs/vita-runtime.md.
<!-- SECTION:FINAL_SUMMARY:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
