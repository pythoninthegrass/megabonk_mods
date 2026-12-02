---
id: TASK-086.03.29
title: Restore Mountain Pass obstacle collision and blocked routes
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
labels:
  - kf1
dependencies: []
references:
  - TASK-086.03.09
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
type: bug
ordinal: 351000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The manual playtest found pass-through obstacles and several routes that look traversable but are disconnected or blocked. Solid standalone and connected obstacles, including vehicles and fences, should block the player; intended openings should remain traversable.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Standalone and joined solid props, including lorries, other cars, and fences, block walking and hoverboarding; intended openings stay clear.
- [ ] #2 Bridge 1's tunnel is traversable between (76, 8, 169) and (135, 2, 162).
- [ ] #3 The space beneath Bridge 2 is reachable without an invisible wall.
- [ ] #4 The adjacent building entrances at (-171, 3, -82) and (-157, 18, -9) connect and are traversable in both directions.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
