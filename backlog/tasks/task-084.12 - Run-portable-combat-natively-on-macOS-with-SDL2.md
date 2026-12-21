---
id: TASK-084.12
title: Run portable combat natively on macOS with SDL2
status: Done
assignee: []
created_date: '2026-12-12T20:34:00Z'
updated_date: '2026-12-21T05:32:02Z'
labels: []
dependencies: []
parent_task_id: TASK-084
ordinal: 368000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Run the Vita combat simulation in an SDL2 desktop window.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Build and play native macOS combat with keyboard controls
- [x] #2 Test state transitions and rendered frames and document launch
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
Add a native SDL2 target in the Vita worktree using shared combat and controls. Test input and rendering first, build and exercise native play, check Vita regressions, document launch.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Local 876e497. Headless and windowed SDL2 tests passed on arm64. Both VPKs validated and Vita3K automation passed. Full check still has the prior 8 failures and 4 errors in KF1 and x86 reference tests, 2993 passed.

Commit prepared for main: 5f16c8c.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Share the fixed-step combat loop and scene between GXM and native SDL2. Add keyboard and vita-runtime gamepad input, HUD and interactive benchmark setup. Document vita:combat:play and verify SDL events, state, movement, player and HUD pixels, and quit. Physical gamepad untested.

Verified on merged main at `9b8a7b29`. Full `task check` passed with zero test exclusions after selecting the pinned .NET 10 runtime and regenerating the local offline catalog with `task vita:offline:content`. The run passed 3,090 .NET tests, 3,582 Python tests, Go tests and lint. The separate Vita suite passed all 72 tests.
<!-- SECTION:FINAL_SUMMARY:END -->
