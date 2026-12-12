---
id: TASK-084.14
title: 'Separate combat simulation, rendering and wait times on SDL2 and Vita3K'
status: To Do
assignee: []
created_date: '2026-12-12 22:15'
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
- [ ] #1 Raw samples report simulation, rendering submission, presentation and explicit waiting separately where measurable; document blocking calls and clock boundaries.
- [ ] #2 Automated tests cover reconciliation with total frame time, missing samples and invalid intervals.
- [ ] #3 Repeat the three paired trials per count on both backends and document phase distributions and instrumentation overhead.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
