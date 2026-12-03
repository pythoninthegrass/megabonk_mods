---
id: TASK-086.04.04
title: Return players safely from the Mountain Pass dark border
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
updated_date: '2026-12-03T17:53:00Z'
labels:
  - kf1
dependencies: []
references:
  - TASK-086.04.02
  - TASK-086.04.06
  - TASK-086.04.07
  - .tools/evidence/kf1-perimeter/
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
type: feature
ordinal: 354000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The dark outer border should be a hazard that returns the player to the prior safe spot with a minor health penalty. The map-edge task tracks wall and invisible-floor repros separately.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Touching the dark border returns the player to their prior safe position inside the intended arena.
- [ ] #2 A single crossing applies a minor health penalty; the returned position supports normal play without immediately retriggering recovery.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Scope moved after TASK-086.04.06. The `ArenaBoundary` fence now follows the collision the `MeshCollider` loads, so the six recorded approaches, walking and hoverboarding, are stopped by the wall before the player reaches the dark border: no run touches `WorldEdgeTop` and the closest any comes to its recorded outside rest is 11.9 units, on the west route. Reaching the border by those approaches is no longer possible, so recovery has to be provoked another way, and the AC #1 trigger should be read as whatever contact with the border remains rather than as a walk off the map's edge.

Two things this task still cannot rely on. The runtime kill floor is authored at `y = -200` and clamped eight units above the stock catch floor at `y = -80`, so it arms at `y = -72`, while the recorded outside rests sat between `y = -41` and `y = -70`, above that threshold; a body that clears the fence has also been seen to fall and snap back up with no `KillFloor` death in the log. And the fence stands outside the collar the terrain never draws, so a stopped player is standing on invisible ground inside the wall, which TASK-086.04.07 exists to settle. Recovery should not assume the surface it returns a player from is drawn, and returning a player toward the prior safe spot has to avoid dropping him back onto it.

Split rather than widened: a player who falls into a pit is a different case from one who reaches the dark border, and the pit case now has its own task, TASK-086.04.08, which turns on `pitRecoveryDamage` for Mountain Pass and overshoots the return point inland from the lip. This task keeps the border: whatever contact with it remains now that the ring holds the six recorded approaches, and the recovery from it.
<!-- SECTION:NOTES:END -->
