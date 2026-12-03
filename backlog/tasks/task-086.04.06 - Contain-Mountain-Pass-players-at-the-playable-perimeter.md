---
id: TASK-086.04.06
title: Contain Mountain Pass players at the playable perimeter
status: Done
assignee: []
created_date: '2026-12-03T02:16:00Z'
updated_date: '2026-12-03T05:39:00Z'
labels:
  - kf1
  - level
dependencies: []
references:
  - TASK-086.04.02
  - .tools/evidence/kf1-perimeter/walk-contact-sheet.png
  - .tools/evidence/kf1-perimeter/drop-contact-sheet.png
  - .tools/evidence/kf1-bridge-outside-approach.png
documentation:
  - docs/kf1-mountain-pass.md
modified_files:
  - scripts/level_geometry.py
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
priority: medium
type: bug
ordinal: 360000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Mountain Pass perimeter boxes follow the full heightmap. The walkable map ends inward of the boxes, allowing players to move into the dark border on all four sampled sides. The west, east and positive-Z outside drops can also rest on the hidden stock Forest WorldEdgeTop collider. Repro coordinates are world units; mid-run player states report the body pivot.

| Route | Start feet | Outside sample | Screenshot under `.tools/evidence/kf1-perimeter/` |
| --- | --- | --- | --- |
| West | `(-222, -11, 0)` | `(-249.47, -43.62, 6.81)` | `walk-verified-west-held.png`, `drop-west.png` |
| East | `(151, 1, 0)` | `(210.02, -48.81, 14.20)` | `walk-verified-east-held.png`, `drop-east.png` |
| Negative Z | `(0, 1, -220)` | `(0, -30.18, -246.16)` | `walk-verified-negative-z-held.png`, `drop-negative-z.png` |
| Positive Z | `(0, 51, 200)` | `(-17.58, -46.33, 251.67)` | `walk-verified-positive-z.png`, `drop-positive-z.png` |
| Missing wall | `(-111, 38, 250)` | `(-123.91, -22.91, 300.33)` | `walk-verified-missing-wall.png` |
| Former invisible floor | approach `(4, 1, -220)`; drop `(4, -19, -284)` | `(4.77, -26.31, -251.24)` on approach; drop remains airborne and loops | `walk-verified-invisible-floor-held.png`, `drop-invisible-floor.png` |

The former invisible-floor point has no generated floor and is not a standing surface in the updated pack. The nearest perimeter face to the missing-wall repro is at Z=311. Preserve supported interior routes and coordinate the logical boundary with scenery and the original layout. Dark-border recovery, egg and pickup placement are separate.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Walking and hoverboarding outward at all recorded approach coordinates are stopped at the intended playable boundary.
- [x] #2 Players cannot land on the hidden stock backdrop outside Mountain Pass via those approaches.
- [x] #3 A regenerated and installed pack is verified in game, including the missing-wall and former invisible-floor coordinates.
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
## Plan

- [x] Diagnose: `walls()` fenced `geometry.perimeter(terrain)` over the whole heightmap while pack collision is pruned twice (`walkable_terrain_indices`, `drop_unreachable_terrain`). The ring stood at the heightmap's rim while walkable ground ended far inside it, so a runner crossed the last ground and dropped onto the stock `WorldEdgeTop`.
- [x] Add one shared option to `level_geometry.perimeter` instead of special-casing KF1: `bottom` drops every wall to a fixed floor, and with it set `_fence` stops splitting runs on staircase steps. An outward `grow` option was built, disproved in game (it leaves an unfenced moat of pruned-but-solid collision inside the wall) and removed.
- [x] Build the KF1 ring from the triangles the MeshCollider gets: `walls(collision_triangles(mesh["collision"]))` with `cell=PERIMETER_CELL`, `kill_floor=KILL_FLOOR_Y`, `bottom=KILL_FLOOR_Y`. Conker and other callers keep the defaults, including `conker_colors`' positional arguments.
- [x] Tests first: pin the shared-perimeter call, the ring hugging the pruned collision instead of the heightmap rim, every box reaching from below the kill floor past the tallest ground, a box across every outward step off the collision's edge, no box on a walking cell centre or across a walking cell pair, and the installed pack crossing each recorded fall while leaving the bridge-side stand open.
- [x] Choose the fence mask by measurement over the installed collision, then confirm it in game. The 45-degree walking mask put the ring inside the recorded west approach: teleported to `(-222, -11, 0)`, a steep collar cell, the player was outside the wall, slid to `(-253.89, -66.06, 3.53)` without grounding, and 4,014 outward steps off the collision's own edge stayed open. The mask is now every cell with a floor, `perimeter`'s default 90 degrees: 1,116 boxes, no open step, no box on walking ground, spawn flood unchanged at 47,220 cells.
- [x] Rebuild and install the pack, then verify each recorded approach and the bridge side, walking and hoverboarding, through the harness: fourteen runs, every one inside the standable mask and settled at the fence, none reaching its recorded outside rest. Evidence under `.tools/evidence/kf1-perimeter/`.
- [x] Driving the player at all needed OS-level input the harness does not supply: `CGEvent` keyboard posts to the Wine pid with the game window frontmost, released again after each run. Recorded under [Checking spots in the running game](docs/kf1-mountain-pass.md#checking-spots-in-the-running-game).
- [x] Document the fence's source, the mask measurement, the live verification, and the ground the fence still leaves walkable, in `docs/kf1-mountain-pass.md`.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Bridge-side playtest: the player reached the side of the bridge intended to be inaccessible at body position (101.106, 17.326, 226.056), cell (10, 13). Live PlayerMovement reported grounded=true on MountainPass(Clone). Screenshot: `.tools/evidence/kf1-bridge-outside-approach.png`. The route used to reach the spot was not captured.

Reported reproduction route for the bridge-side gap: start near (96, 58, 201), then jump over the bridge overpass and mountain to reach the grounded position at (101.106, 17.326, 226.056). The start is approximate and the jump was reported during playtesting; the screenshot captures the landing area.

The fence follows the collision, not the marked terrain, and the two still differ. The west approach `(-222, -11, 0)` is a marked terrain quad; the collar below it, cells `(-115, 1)` through `(-120, 2)`, is kept collision with no marked quad (`terrain_layer_primitive` skips an unmarked cell in every layer), and 8,177 of the cells `walkable_terrain_indices` keeps are unmarked before `drop_unreachable_terrain` removes the cut-off ones. The player can stand on that ground inside the fence, which now stands beyond the collar; the screenshots show him held on the mountain's outer flank, on the level's own geometry rather than terrain, with the border haze beginning a few units past the wall. Matching the border's look to what is still walkable inside it, and recovering a player who reaches it, is the separate dark-border work. Fencing the marked mask instead reproduces the escape this task fixes.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
## What changed

`walls()` fenced `geometry.perimeter(terrain)` over the whole heightmap while the pack's `MeshCollider` is built from collision pruned twice, so the ring stood at the heightmap rim and the player crossed the last kept ground and landed on the hidden stock `WorldEdgeTop`. It now fences the same triangles the collider gets.

- `scripts/level_geometry.py`: `perimeter` and `_fence` take `bottom`, dropping every box's foot to a fixed floor; with it set, `_fence` stops splitting runs on staircase steps. Defaults keep every other caller, including `conker_colors`, unchanged. An outward `grow` option was built and removed: it leaves an unfenced moat of pruned-but-solid collision inside the wall.
- `scripts/kf1_mountain_pass.py`: `walls(collision)` calls `geometry.perimeter` with `cell=PERIMETER_CELL` (2.0), `kill_floor=KILL_FLOOR_Y` and `bottom=KILL_FLOOR_Y`. The mask is every cell with a floor, `perimeter`'s default 90 degrees: 54,139 cells, 1,116 boxes, feet -200, tops 1053.97.
- `tests/test_kf1_mountain_pass.py`: a box across every outward step off the collision's edge into border open air; no box on a walking cell centre or across a walking pair at the 0.5 capsule radius; the walking flood from the spawn unchanged at 47,220 cells with the boxes in place; the installed pack crossing every recorded fall and leaving the bridge-side stand open. Checked against the shipped `mesh.json`, and the leak detector was run against the walking-mask ring to confirm it fails there.
- `docs/kf1-mountain-pass.md`: the fence section rewritten around the collision, the mask measurement, the live verification, and the ground the fence still leaves walkable; the in-game input method now records how to drive the player on macOS.

## Verification

`task check` clean: build, installer tests, 3,350 passed / 1 skipped / 1 xfailed, markdownlint, ruff, site lint.

Pack rebuilt (`prepare --csg`, `task kf1:pack`, `task kf1:install`) and relaunched on it. Fourteen in-game runs, the six recorded approaches plus the bridge side, walking and hoverboarding: every run stays inside the standable mask, settles against the fence (at most 2.56 units of travel after the key is released), and reports no `WorldEdgeTop`; the nearest any run comes to its recorded outside rest is 11.9 units, on the west route. Evidence under `.tools/evidence/kf1-perimeter/fixed-<mode>-<route>.json`.

## Left open

The fence follows the collision, not the marked terrain, so the player can still stand on ground the terrain layer never draws inside the ring; the west run ends on the mountain's outer flank with the border haze a few units past the wall. Matching the border's look to what is walkable inside it, and recovering a player who reaches it, is the separate dark-border work. The bridge-side stand is untouched by design: it is a hole inside the mask, not the map's edge, and a test pins that no box covers it.
<!-- SECTION:FINAL_SUMMARY:END -->
