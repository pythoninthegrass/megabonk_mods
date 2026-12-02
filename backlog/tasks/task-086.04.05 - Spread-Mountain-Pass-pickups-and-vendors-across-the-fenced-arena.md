---
id: TASK-086.04.05
title: Spread Mountain Pass pickups and vendors across the fenced arena
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
updated_date: '2026-12-02T21:10:00Z'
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

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Open item from playtest: forest sky is visible at (-298, -53, 56), (-286, -40, 110) and (-218, 28, 284). The first two are near x = -290; the third is near z = 284. A kill floor or wall should make them moot, but they are worth covering first. Not addressed by TASK-086.04.05.01, which only constrains placements, not what is visible past the terrain edge.

Invisible floor at (254, 2, 31), seen in a playtest screenshot: the player stands on nothing visible above a dark void with the kill floor at -72. Measured against the export: the point is on an undrawn terrain quad more than 10 units from any drawn quad, and the collision floor under it is the heightmap's flat default surface at y = 0.0. So the invisible floor is the walkable collision of undrawn heightmap quads. It should become a chasm (no collision there) rather than floor; this matches the egg at (4, -19, -284), which is also on undrawn quads. TASK-086.04.05.01 only keeps placements off this ground and does not remove it.

Shrine poking through a building roof near (138, 3, -174): a playtest screenshot (.tools/evidence/megabonk-1796244830134295000.png, gitignored) shows the player at (137.6, 2.5, -174) in a restroom-style interior with a shrine ahead. A vendor (Shady Guy) belongs in this building, but a tall shrine kind there pokes through the roof. The only shrine spot within 30 units is (137.0, 0.616, -168), the vendor coordinate (137, 3, -168) added by TASK-086.04.05.01. The generator writes it to `shrineSpots`, which the mod reads as one flat list with no per-spot kind, so any kind can land on it. Fixing it needs either mod support to restrict a spot to the vendor kind, or a generator rule that keeps tall-kind spots out of roofed interiors; the choice is open.

Falling off the mountain and forest sky dome showing through, two more playtest screenshots (gitignored, under .tools/evidence/). (1) megabonk-1796245085302693000.png: the player fell to (-231, -66, -171), just above the kill floor at -72, with light blue forest sky filling the view through a dark void. The player should not be able to leave the mountain this far in, so the arena boundary at that edge does not hold; the generated perimeter walls come from the walkable cells and were not checked against this edge. (2) megabonk-1796245217084636000.png: at (23, 64, 226), about 64 units up on a rock face near the z = 226 edge, a light blue wedge of forest sky with a hard straight edge shows through a dark gray void beside the rock. Neither is addressed by TASK-086.04.05.01.

Hat-frog egg confirmed live in the running game at (7.61, -21.29, -281.99) (a `QuestEggGreen(Clone)` plus a `QuestEgg`), about 4 units from the reported (4, -19, -284). It looks like it floats, but the terrain collision at that XZ is at y = -21.29, exactly the egg's height, so it rests on collision that is not drawn: the same undrawn-quad invisible floor as (254, 2, 31). The chasm fix (no collision on undrawn ground beyond the border) addresses the floating; TASK-086.04.05.01 only keeps its own placements off this ground. Whether the egg's position repeats because of the forced run seed is being tested separately.

Seed test for the egg (2026-12-02): the egg's position follows the game's seed. Seeded relaunches put it at (7.61, -21.29, -281.99) every time; two unseeded relaunches put it at (-268.36, 0.0, -259.68) and (122.03, 0.0, 29.06). So the repeatable egg at (4, -19, -284) is partly a harness artifact of the forced seed, but the real problem stands: all three positions are on undrawn terrain quads, two of them beyond the 10-unit border margin, resting on collision that is not drawn. The egg is spawned by the game, not by the level file, so keeping the level's own placements off that ground does not stop it; the chasm fix (no collision on undrawn ground beyond the border) would. Power-up repetition has a different cause, recorded on TASK-086.04.05.03: the level's fixed placement seed, not the game's.
<!-- SECTION:NOTES:END -->
