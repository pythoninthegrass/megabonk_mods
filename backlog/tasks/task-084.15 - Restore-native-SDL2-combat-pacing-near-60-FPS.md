---
id: TASK-084.15
title: Restore native SDL2 combat pacing near 60 FPS
status: Done
assignee: []
created_date: '2026-12-12T22:15:00Z'
updated_date: '2026-12-21T05:32:02Z'
labels:
  - vita
  - performance
dependencies:
  - TASK-084.14
documentation:
  - docs/vita-runtime.md
  - docs/vita-combat.md
parent_task_id: TASK-084
ordinal: 371000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The M4 baseline is 51.44–51.71 FPS across both layouts. Use the phase measurements to identify the cause and correct desktop pacing while retaining the fixed-step simulation.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Document evidence identifying where the native frame budget is spent.
- [x] #2 Both interactive and profile builds use consistent pacing; tests cover late frames, recovery and simulation tick counts.
- [x] #3 Repeat the 96 and 240 gathered and scattered trials on macOS and document before/after FPS, p95, p99, hitches and CPU use. Target 59–61 FPS per workload without sustained busy waiting.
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
1. Branch from the verified phase instrumentation, reuse ignored dependencies, and build separate release binaries.
2. Add failing desktop tests for deadline carry, early and late wakes, rebasing after a major miss, long-run 60 Hz rounding, and the existing simulation accumulator across irregular render intervals.
3. Share a monotonic 60 Hz deadline policy in both SDL2 loops. Start with the existing blocking sleep, carry small misses, and rebase large misses to avoid catch-up bursts. Keep the simulation and Vita path intact.
4. Run matched sequential 960×544 Metal sweeps with phases enabled and record contention, raw evidence, timing and process CPU. Run desktop and Vita regressions and task check; document the results and commit on the unmerged branch.

Run a same-host baseline and candidate comparison on the separate Apple M4 Mac mini at the maintainer's direction. Push only the review branch; use isolated worktrees and build outputs on the Mini and keep both branches unmerged.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Created fix/vita-combat-desktop-pacing from 3100705 because current origin/main does not contain the instrumentation. The new desktop tests failed to build before the pacer existed, then passed with the shared deadline implementation. The SDL loops still feed measured start-to-start elapsed time to the original accumulator.

Desktop CTest and the native Metal desktop input/pixel test passed, and both binaries link the same desktop_pace implementation. All seven focused Vita Python tests, all three VPK validations, and the dedicated Vita3K controller/movement/pixel/quit regression passed. All three guest ELFs are byte-identical to the instrumentation worktree builds. task check reported 3,204 passes and the same single KF1 authored-spot failure at (31.724, 18.4848, 88.704); separate task lint passed. Native phase-on baseline and candidate sweeps are queued sequentially behind quiet host preflights, with process snapshots during the runs.

The shared pacing implementation and red-to-green tests are committed as 4231a95. Leave the task check Definition of Done item open because the failure reproduced on unchanged main.

The first sequential 960×544 phase-on pair had baseline 50.69–50.97 FPS. The candidate reached 59.69–59.91 FPS in three workloads and 56.38 FPS for 96 scattered; all four >50 ms hitches in that workload were in repeat 2, with a max interval of 322.308 ms centered in the explicit wait. ThreatLocker peaked at 440.7% baseline and 445.5% candidate during the sampled runs. Retained all raw data in .tools/pacing-20261212-182817 and the two referenced wrapper directories. Retrying the pair with a stricter preflight and the existing default SDL renderer selection, still requiring Metal and exactly 960×544. No host policy changes.

The quieter rerun preflight found an unrelated Unity process above 1,200% CPU as well as recurring security-scan bursts. The preflight withholds launch while the host is busy. No running processes or host policies were changed.

The first stricter laptop preflight timed out without launching either sweep. Confirmed the Mac mini has Apple M4, an active console session, and SDL2/TTF build prerequisites. Retain laptop data as contention evidence and run a same-host release A/B comparison on the Mini.

Pushed the unmerged review branch at ad4cee6 and fetched it into a dedicated Mini worktree; a detached 3100705 worktree is the baseline. Both Mini release probes built with phases enabled from the same pinned runtime dependency. The sequential native sweeps use the default renderer, explicit 960×544 drawable confirmation and in-run process snapshots.

Same-host Mini comparison passed with confirmed 960×544 Metal and phases enabled in both release builds. All 12 candidate trials were 59.85–60.08 FPS; pooled workload FPS was 59.94–59.99 versus baseline 46.06–46.34. Neither Mini sweep had an interval over 33.3 ms. p95 and p99 improved in each workload but p99 remained 23.840–24.251 ms. Whole-process CPU rose from 6.62% to 8.20% of one logical core. Process snapshots show brief Spotlight/browser activity, with no security scan observed. Raw reports, CSVs and snapshots were retained on both machines under .tools/mini-pacing-20261212-183658. The cadence evidence supports moving to the capacity measurements. Leave this task In Progress with the unrelated task check Definition of Done open.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Validated monotonic deadline pacing in a matched Mac mini comparison. Candidate workload averages were 59.94–59.99 FPS.

Verified on merged main at `9b8a7b29`. Full `task check` passed with zero test exclusions after selecting the pinned .NET 10 runtime and regenerating the local offline catalog with `task vita:offline:content`. The run passed 3,090 .NET tests, 3,582 Python tests, Go tests and lint. The separate Vita suite passed all 72 tests.
<!-- SECTION:FINAL_SUMMARY:END -->
