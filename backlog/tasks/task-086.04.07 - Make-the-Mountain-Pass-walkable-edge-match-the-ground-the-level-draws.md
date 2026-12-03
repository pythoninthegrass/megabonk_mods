---
id: TASK-086.04.07
title: Make the Mountain Pass walkable edge match the ground the level draws
status: To Do
assignee: []
created_date: '2026-12-03T05:57:00Z'
labels:
  - kf1
  - level
dependencies: []
references:
  - TASK-086.04.06
  - TASK-086.04.04
  - .tools/evidence/kf1-perimeter/
  - .tools/kf1/mesh.json
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
priority: medium
type: bug
ordinal: 361000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The pack's collision and its drawn ground disagree at the edge. The terrain layer draws a quad only where KF1 marked the cell, and `walkable_terrain_indices` keeps every quad within `BORDER_MARGIN` of a marked one before `drop_unreachable_terrain` removes the cut-off ones, so 8,177 of the 37,572 collision cells it keeps sit under nothing at all against 29,395 drawn cells. The containment fence deliberately follows the collision, so it stands outside that collar and the player is stopped while standing on ground the level never draws: the west approach `(-222, -11, 0)` is a marked quad, the collar below it, cells `(-115, 1)` through `(-120, 2)`, is kept collision with no marked quad, and the run ends at `(-238.40, -39.22, 6.40)` with the border haze beginning a few units past the wall. Nothing looks like a wall there and nothing looks like floor, so the edge reads as a mistake either way. Fencing the drawn mask instead of the collision is not the fix: it stands the wall behind the collar, the player starts outside it, and the escapes TASK-086.04.06 just closed come back. The two halves have to be made to agree instead, by whatever the collision keeps.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 On the installed pack, no cell with collision inside the perimeter fence lacks a drawn terrain quad.
- [ ] #2 Flooding the walking cells from the player spawn reaches the same 47,220 cells it reaches today, so no route the player could walk before is cut off.
- [ ] #3 The perimeter fence stands at the edge of the drawn ground, so a player stopped by it is standing on terrain the level draws.
- [ ] #4 A regenerated and installed pack stops every recorded approach at the fence, walking and on the hoverboard, with no run reaching its recorded outside rest and no run reporting the hidden stock `WorldEdgeTop`.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
