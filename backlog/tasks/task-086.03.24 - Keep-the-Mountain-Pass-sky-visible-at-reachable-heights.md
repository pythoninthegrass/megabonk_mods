---
id: TASK-086.03.24
title: Keep the Mountain Pass sky visible at reachable heights
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
labels:
  - kf1
dependencies: []
references:
  - TASK-086.03.14
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
type: bug
ordinal: 346000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Manual playtest: the stock Forest sky appeared at (30, 105, -110), reachable with two Feathers; the reported Feather stack cap is 20. Camera-relative Mountain Pass sky rendering shipped in TASK-086.03.14, but the playtest found a high-altitude case.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Reach the reported viewpoint in normal play with two Feathers and capture the sky before and after the fix.
- [ ] #2 The Mountain Pass sky remains visible at the reported viewpoint and higher reachable viewpoints; stock Forest still uses its own sky.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
