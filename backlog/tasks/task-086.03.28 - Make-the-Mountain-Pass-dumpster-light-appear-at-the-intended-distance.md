---
id: TASK-086.03.28
title: Make the Mountain Pass dumpster light appear at the intended distance
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
labels:
  - kf1
dependencies: []
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
type: bug
ordinal: 350000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The dumpster light at (-128, 14, 148) appears only when the player is immediately beside it. The gray square underneath may be involved, based on a similar Warehouse wooden-tile issue; the cause is unverified.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Check the light during approach and retreat, and establish whether the gray square or its collision affects it.
- [ ] #2 The light behaves consistently at its intended viewing distance during approach and retreat, without removing intended ground or obstacle collision.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
