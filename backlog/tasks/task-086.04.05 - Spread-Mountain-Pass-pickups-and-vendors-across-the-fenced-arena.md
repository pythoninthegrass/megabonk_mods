---
id: TASK-086.04.05
title: Spread Mountain Pass pickups and vendors across the fenced arena
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
labels:
  - kf1
dependencies: []
references:
  - TASK-028
  - TASK-031
  - TASK-086.03.09
  - TASK-086.04.02
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
type: enhancement
ordinal: 355000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Mountain Pass is much larger than Warehouse and Conker Colors, and the playtest found too little shrine, chest, and Shady Guy coverage. The intended vendor locations correspond to Killing Floor trader buildings. At (4, -19, -284), a hat-frog egg appeared repeatably on invisible floor outside the intended play area.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Multiple runs show increased pseudo-random shrine, chest, and Shady Guy coverage across the fenced playable area relative to the current level.
- [ ] #2 Vendor placements use reachable trader buildings at (137, 3, -168), (-157, 18, -9), and (-133, 13, 191).
- [ ] #3 No spawn placements occur on or beyond the dark border; the repeatable hat-frog egg at (4, -19, -284) no longer appears outside the arena.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
