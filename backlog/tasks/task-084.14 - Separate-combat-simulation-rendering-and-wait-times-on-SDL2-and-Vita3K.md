---
id: TASK-084.14
title: Separate combat simulation, rendering and wait times on SDL2 and Vita3K
status: Done
assignee: []
created_date: '2026-12-12T22:15:00Z'
updated_date: '2026-12-21T05:32:02Z'
labels:
  - vita
  - performance
dependencies: []
documentation:
  - docs/vita-runtime.md
  - docs/vita-combat.md
parent_task_id: TASK-084
ordinal: 370000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The paired 96/240 profiles include intentional waiting. Break down elapsed time on both backends so pacing can be distinguished from workload costs before changing the frame limiter.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Raw samples report simulation, rendering submission, presentation and explicit waiting separately where measurable; document blocking calls and clock boundaries.
- [x] #2 Automated tests cover reconciliation with total frame time, missing samples and invalid intervals.
- [x] #3 Repeat the three paired trials per count on both backends and document phase distributions and instrumentation overhead.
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
1. Establish the task check baseline and reuse pinned local dependencies with worktree-local build directories.
2. Add failing tests for phase reconciliation, invalid/missing intervals, and incomplete paired trials. Preserve the existing frame-start, completion, simulation and readiness boundaries; add opt-in phase clocks and keep the interval-only control.
3. Run matched release sweeps sequentially on native Metal and stock Vita3K Vulkan with phase timing on and off. Report cadence, phase distributions, waits, overrun/hitch counts and process resources; avoid GPU timing claims from CPU call durations.
4. Verify desktop and VPK builds, emulator functional checks, and task check; document reproducible evidence and commit on the review branch.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Worktree created from published main at a4f171a with local dependency links and separate build/evidence directories. The phase report test failed against the original reporter as expected and passes with validation. Both phase-enabled and interval-only release probes built. Running the four sweeps sequentially with screenshot/readback disabled.

The first task check reached the Python suite during the red TDD step. Besides the deliberate red test, it found missing KF1 fixtures and lift-test setup errors; rerun after implementation and compare the unrelated failures.

The first native ON/OFF pair ran on a 1920×1088 drawable and had large transient stalls. Background system activity was visible during the batch. Retain that evidence as diagnostic, and repeat native at the prior 960×544 drawable using a per-command SDL high-DPI override; leave the game and host configuration unchanged.

Desktop CTest, ordinary and runtime Vita VPK validation, seven focused Python tests, and the separate patched Vita3K controller/movement/screenshot/pixel/quit regression passed. The stock emulator timing batch completed all trials but overlapped host load; use it only to localize stalls. The clean comparison will run after the host settles.

The authored-spots reachability failure at (31.724, 18.4848, 88.704) also reproduces on unchanged main a4f171a with the same existing KF1 fixtures. Missing worktree-only KF1 inputs and the host JDK selection were diagnosed separately; the Vita regression checks and task lint pass.

Implementation and reproduction commands committed as 4f8ad5c on the unmerged review branch. With the existing KF1 inputs linked locally and OpenJDK 25 set only for the command, task check reached 3,204 Python passes and the single authored-spots failure reproduced on main; task lint passed independently.

Retained the contended evidence in .tools/mac-profile.o2Zd0dAe and .tools/mac-profile.seYDIGiL (1920×1088), and .tools/vita3k-profile.KpH1kIlH and .tools/vita3k-profile.SYqhq8ql. A separate clean retry waits for the active Unity compression process and checks for other high-CPU processes before each sweep.

Recorded the loaded diagnostic frame distributions, phase localization, and process CPU/RSS in docs/vita-runtime.md. Typical native sleep overshoot was about 4 ms; median submission and presentation were each under 0.18 ms. The largest loaded outliers are separate call stalls. Queued a clean retry behind Unity compression and tried again after it ended, but both preflights blocked at 401–478% CPU in the system security scanner. Leave criterion 3 open for the idle-host 960×544 matched rerun and meaningful overhead estimate; no pacing or enemy-capacity changes.

The 960×544 rerun finished all four sequential sweeps after quiet preflights, with no capture. Both native runs confirmed Metal 960×544; all trials passed live-count and layout checks. No competing benchmark was started, but the host scanner was present in some post-run checks, so on/off deltas are observed differences. Evidence: .tools/matched-20261212-180829, .tools/mac-profile.HiXGjMZT (control), .tools/mac-profile.dt0embX3 (phases), .tools/vita3k-profile.krIzJQDO (phases), and .tools/vita3k-profile.3iUDNekI (control).

Native sleep overshot its request by a mean of 2.836–3.131 ms, accounting for the full mean frame-budget deficit to the shown precision. The phase-enabled mean differed from control by −0.111 to +0.181 ms on native and −0.039 to −0.006 ms in Vita3K; no consistent timing penalty was demonstrated. Docs include the phase and frame distributions, CPU/RSS, and reproduction commands. Acceptance criteria are verified; task check remains red on the pre-existing KF1 authored-spots failure, so the task remains In Progress with that Definition of Done item open.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Verified separate simulation, submission, presentation and wait samples in matched macOS and Vita3K sweeps. Documented sample reconciliation and instrumentation overhead.

Verified on merged main at `9b8a7b29`. Full `task check` passed with zero test exclusions after selecting the pinned .NET 10 runtime and regenerating the local offline catalog with `task vita:offline:content`. The run passed 3,090 .NET tests, 3,582 Python tests, Go tests and lint. The separate Vita suite passed all 72 tests.
<!-- SECTION:FINAL_SUMMARY:END -->
