---
id: TASK-086.04.05.04
title: >-
  Turn undrawn Mountain Pass terrain beyond the border into a chasm instead of
  invisible floor
status: Done
assignee: []
created_date: '2026-12-02T21:44:00Z'
updated_date: '2026-12-02T23:34:00Z'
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
- [x] #1 Undrawn terrain more than the border margin from any drawn quad has no walkable collision in the running game: a player dropped at (254, 2, 31) falls through to the kill floor instead of landing at y = 0.
- [x] #2 Ground that is drawn, and undrawn quads within the border margin of drawn ground (including the trader-building vendor spots), keep their collision; no placement the generator emits becomes unsupported.
- [x] #3 In seeded and unseeded runs, the game's own spawns, including the hat-frog egg, never rest on undrawn ground beyond the border; the two recorded egg positions beyond the margin no longer occur.
- [x] #4 The reachable-area checks the generator uses (floor, buried, reachability, steepness) are computed against the same collision the game now has, so no placement is validated against ground that has been removed.
- [x] #5 Tests are written first for the testable logic, the behavior is documented in docs/kf1-mountain-pass.md, and the regenerated level still carries 46 chests and enough shrine spots for 14 shrines.
- [x] #6 Undrawn terrain the player cannot reach from the spawn has no walkable collision, so the game's own spawns, including the hat-frog egg, land on reachable ground.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Tests first (tests/test_kf1_mountain_pass.py): a helper that keeps a terrain quad's collision only when it lies within BORDER_MARGIN of a drawn quad (same quad-to-quad gap rule as beyond_dark_border); it returns all indices when the export has no bitmap; a spot that passes beyond_dark_border is always over kept collision; a spot beyond the border has no floor in the collision; a prepare-level check that mesh collision for far undrawn quads is dropped while drawn and near-border quads (trader vendor spots) stay, and 46 chests / 14 shrine spots survive.
2. Implement in scripts/kf1_mountain_pass.py: share the margin geometry between beyond_dark_border and the new collision filter, and apply the filter to the terrain portion of the collision built in unpack_map (rendered mesh and perimeter walls unchanged). make_level already reads mesh["collision"], so floor, reachability and steepness checks see the pruned ground; buried keeps using the heightmap, which is only consulted for spots on kept ground.
3. Docs: update the Dark border bullet and add the collision behavior to docs/kf1-mountain-pass.md.
4. Regenerate the level, confirm chest/shrine counts, run task check; verify in game with the megabonk MCP (drop at (254, 2, 31) falls to kill floor) if the game is available.

Final approach: beyond the original steps, a second pass (drop_unreachable_terrain) removes undrawn quads unreachable from the first PlayerStart, added as AC #6 after a run put the egg on a cut-off margin ledge.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Implemented walkable_terrain_indices in scripts/kf1_mountain_pass.py and applied it in unpack_map. Regenerated level: 46 chests, 15 shrine spots, placements unchanged; terrain-plus-brush collision indices 415,770 -> 236,238. task check passes. Not yet verified: the in-game checks (AC 1, 3, 5 regeneration is done but AC1/AC3 need a rebuilt kf1 bundle from task kf1:pack on the Unity box, then a drop at (254, 2, 31) and repeated egg spawns).

Rebuilt the kf1 pack (task kf1:pack, kf1:install) and launched the regenerated level. A player teleported to (254, 2, 31) fell through (y 3.9 -> -2.5 -> -68.0 within seconds) instead of landing at 0; the spawn point at (-65.8, 37.8, 46.5) still holds the player at y 37.7. AC3 is not verified: the egg at (122.03, 0.0, 29.06) is within the border margin of drawn ground, so under AC2 it keeps collision and can still occur; the other two recorded positions are beyond the margin and now have no ground.

Added AC #6 (undrawn terrain unreachable from the spawn loses collision) after a run put the egg on an unreachable margin ledge at (-105.51, -21.29, -265.57). drop_unreachable_terrain / reachable_terrain_indices implemented, committed as b8f2f48; collision indices 415,770 -> 219,708; 46 chests and 15 shrine spots unchanged. Verified in game on the rebuilt bundle with three unseeded runs: eggs at (129.54, 0.00, -90.32), (-15.43, 0.00, -214.08) and (110.51, 0.22, -174.58), all on reachable ground.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Undrawn Mountain Pass terrain no longer has walkable collision where it would read as invisible floor. walkable_terrain_indices drops collision for terrain quads more than BORDER_MARGIN (10 units) from any drawn quad, and drop_unreachable_terrain then drops undrawn quads the player cannot reach from the first PlayerStart; drawn quads and steep undrawn faces stay. The rendered mesh and perimeter walls are unchanged, and make_level reads the pruned collision so its floor, reachability and steepness checks match the game. Verification: task check passes (3,343 Python tests, 2,949 C# tests); the regenerated level keeps 46 chests and 15 shrine spots with no placement moved; terrain-plus-brush collision indices fall from 415,770 to 219,708. In game on the rebuilt bundle, a player dropped at (254, 2, 31) falls to the kill floor, the spawn holds, and three unseeded runs put the egg on reachable ground at (129.54, 0.00, -90.32), (-15.43, 0.00, -214.08) and (110.51, 0.22, -174.58). The recorded egg at (-105.51, -21.29, -265.57) now has no floor. Risk: a reachable margin strip at a cliff edge can still receive an egg. Commits: 954de04, b8f2f48.
<!-- SECTION:FINAL_SUMMARY:END -->
