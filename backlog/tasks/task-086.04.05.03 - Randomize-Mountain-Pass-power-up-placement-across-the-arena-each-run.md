---
id: TASK-086.04.05.03
title: Randomize Mountain Pass power-up placement across the arena each run
status: To Do
assignee: []
created_date: '2026-12-02T21:05:00Z'
updated_date: '2026-12-02T21:17:00Z'
labels:
  - kf1
dependencies: []
references:
  - src/MegabonkLevels.Mod/powerup_placement.cs
  - scripts/kf1_mountain_pass.py
documentation:
  - docs/level-format.md
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04.05
type: enhancement
ordinal: 358000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A playtest found the speed boost (Haste) power-up always appears around (-16, 35, -60) on Mountain Pass. The mod draws each power-up's spot at random without replacement from the level's `powerupSpots` (10 spots on this level), but the draw comes from the run's seeded random stream, and the development `relaunch` forces a seed, so repeated relaunches may reproduce the same layout; this is unconfirmed. If the seed is not the cause, the fixed pool of 10 spots is the limit. Power-ups should land in varied places across the reachable arena from run to run, as chests and shrines now do.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The cause of the repeating Haste position is identified and recorded: the forced seed, the fixed spot pool, or something else.
- [ ] #2 Across multiple runs with the game rolling its own seed, each power-up kind lands in more than one place, and the Haste power-up no longer appears at the same spot every run.
- [ ] #3 Every power-up placement is grounded, unburied, not too steep, reachable from the player spawn and inside the dark border, the same checks the generator applies to other placements.
- [ ] #4 Levels that do not change their power-up settings, including Warehouse and Conker Colors, behave as before.
- [ ] #5 Tests are written first for the testable logic, and the behavior and any new level field are documented in docs/level-format.md and docs/kf1-mountain-pass.md.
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
Cause found (AC #1), by experiment on 2026-12-02. Across three relaunches with the default level, two unseeded and one seeded, the two initial power-ups were at the same two spots every time, (-14.76, 34.23, -70.48) and (-135.40, 34.77, -84.81), so the game's forced seed is not the cause. `LiveEditPatch.Install` resets `RunRandom` from the level file's `seed`, which Mountain Pass leaves unset (0), and only re-rolls the placement streams (shrine plan, shrine placement, power-up placement) per run when `randomizePlacementsEachRun` is true. Conker Colors sets it; Mountain Pass does not. With `randomizePlacementsEachRun: true` on a scratch copy of the level, two relaunches gave different power-up spots each time, (-72.33, 13.74, 153.55) and (119.85, 2.31, 160.81), then (-5.06, 24.19, 112.62) and (-261.34, 2.00, 97.84), all from the existing 10 `powerupSpots`. So the smallest fix is for the generator to write that flag; whether a pool of 10 spots is varied enough is a separate question for AC #2. The same flag also re-rolls shrine placement per run.

Generator change made in 0616cf7: `make_level` writes `randomizePlacementsEachRun: true` (field added to `LEVEL_FIELDS`, test first, documented in docs/kf1-mountain-pass.md). The regenerated level carries it. Not yet checked in the running game with the regenerated file, and AC #2 (varied across runs, per kind) and AC #3 (checks on every placement) still need a multi-run check; the spot pool is still the 10 generated `powerupSpots`.
<!-- SECTION:NOTES:END -->
