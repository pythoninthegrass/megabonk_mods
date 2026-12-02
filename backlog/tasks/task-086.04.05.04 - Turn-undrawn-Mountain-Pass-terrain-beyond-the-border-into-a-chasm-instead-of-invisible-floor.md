---
id: TASK-086.04.05.04
title: >-
  Turn undrawn Mountain Pass terrain beyond the border into a chasm instead of
  invisible floor
status: To Do
assignee: []
created_date: '2026-12-02T21:44:00Z'
updated_date: '2026-12-02T21:44:00Z'
labels:
  - kf1
dependencies: []
references:
  - TASK-086.04.02
  - TASK-086.04.04
  - scripts/kf1_mountain_pass.py
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04.05
type: bug
ordinal: 359000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Mountain Pass terrain draws only the quads its `QuadVisibilityBitmap` marks, but the heightmap collision covers every quad, so the player and the game's own spawns can stand on ground that is not drawn. In playtests the player stood on nothing visible above a dark void at (254, 2, 31), and the hat-frog egg appears floating at (7.61, -21.29, -281.99) with a seeded run, and at (-268.36, 0.0, -259.68) and (122.03, 0.0, 29.06) in two unseeded runs. At each of these points the quad is undrawn and the terrain collision is at, or within 0.4 units of, the object's height; two of the egg positions, the seeded one and the first unseeded one, are more than 10 units from any drawn quad, and the second unseeded one is within that margin. The game spawns the egg itself, so keeping the level's own placements off this ground (done in the generator) does not stop it. Ground beyond the border should read and behave as a chasm: nothing to stand on, so the player falls to the kill floor and spawns do not land there. Related: TASK-086.04.02 verifies the edges, TASK-086.04.04 returns players from the dark border.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Undrawn terrain more than the border margin from any drawn quad has no walkable collision in the running game: a player dropped at (254, 2, 31) falls through to the kill floor instead of landing at y = 0.
- [ ] #2 Ground that is drawn, and undrawn quads within the border margin of drawn ground (including the trader-building vendor spots), keep their collision; no placement the generator emits becomes unsupported.
- [ ] #3 In seeded and unseeded runs, the game's own spawns, including the hat-frog egg, never rest on undrawn ground beyond the border; at least the three recorded egg positions no longer occur.
- [ ] #4 The reachable-area checks the generator uses (floor, buried, reachability, steepness) are computed against the same collision the game now has, so no placement is validated against ground that has been removed.
- [ ] #5 Tests are written first for the testable logic, the behavior is documented in docs/kf1-mountain-pass.md, and the regenerated level still carries 46 chests and enough shrine spots for 14 shrines.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
