---
id: TASK-084.15
title: Restore native SDL2 combat pacing near 60 FPS
status: To Do
assignee: []
created_date: '2026-12-12 22:15'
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
- [ ] #1 Document evidence identifying where the native frame budget is spent.
- [ ] #2 Both interactive and profile builds use consistent pacing; tests cover late frames, recovery and simulation tick counts.
- [ ] #3 Repeat the 96 and 240 gathered and scattered trials on macOS and document before/after FPS, p95, p99, hitches and CPU use. Target 59–61 FPS per workload without sustained busy waiting.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
