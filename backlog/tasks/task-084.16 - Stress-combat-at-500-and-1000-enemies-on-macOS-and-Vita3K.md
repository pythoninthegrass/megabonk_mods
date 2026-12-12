---
id: TASK-084.16
title: 'Stress combat at 500 and 1,000 enemies on macOS and Vita3K'
status: To Do
assignee: []
created_date: '2026-12-12 22:15'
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
- [ ] #1 Automated boundary tests cover both counts, capacity overflow, simulation storage and render buffer limits.
- [ ] #2 Three matched pairs per count and backend verify live counts and density contrast, or report an explicit resource limit without silently reducing the workload.
- [ ] #3 Publish reproducible results for all four counts with phase timings, frame percentiles, hitch counts and peak process memory; distinguish emulator results from device limits.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
