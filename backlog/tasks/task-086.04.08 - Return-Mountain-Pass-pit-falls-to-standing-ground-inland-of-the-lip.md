---
id: TASK-086.04.08
title: Return Mountain Pass pit falls to standing ground inland of the lip
status: To Do
assignee: []
created_date: '2026-12-03T17:53:00Z'
labels:
  - kf1
  - mod
dependencies: []
references:
  - src/MegabonkLevels.Mod/kill_floor.cs
  - src/MegabonkLevels.Mod/kill_floor_watcher.cs
  - scripts/conker_colors.py
  - .tools/kf1/kf1-mountain-pass.mblevel.json
  - TASK-086.04.07
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
type: feature
ordinal: 362000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A player who drops into a Mountain Pass pit is teleported back to the exact spot he last grounded, so he lands on the lip and falls in again. `PitRecovery.RecoveryTarget` in `src/MegabonkLevels.Mod/kill_floor.cs` returns the last grounded feet point verbatim, with only a `SafeMargin` of 2 units, and `KillFallenPlayer` in `kill_floor_watcher.cs` teleports him there. Mountain Pass does not use that path at all today: recovery runs only when the level sets `pitRecoveryDamage`, and only `scripts/conker_colors.py` does, at 15. The KF1 level file carries no `pitRecoveryDamage`, so a player below the kill floor is killed outright rather than returned, and a body that lands on a pit ledge above the kill floor is simply stuck. Turn pit recovery on for Mountain Pass and make the return point overshoot inland, away from the lip he fell over, so he is not dropped back onto the hole; when no standing ground is found inland, fall back to the authored spawn. The health penalty matches Conker Colors.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The Mountain Pass level sets pit recovery and a player who falls below the kill floor is returned to standing ground with a health penalty, in the direction inland from where he fell rather than at the fall point.
- [ ] #2 A player dropped into the west chasm at (-286, -34, 87) is returned clear of the lip and does not immediately retrigger recovery; five consecutive falls each end with him standing.
- [x] #3 When no standing ground exists inland within reach of the fall point, the player returns to the authored spawn.
- [x] #4 Conker Colors recovery is unchanged and its existing tests still pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Criteria #3 and #4 are met by tests. #1 is implemented and unit-tested but stays open until the raycast that stands in for "has standing ground" has run in the game, and #2 needs the running game: five consecutive falls at the west chasm.

`PitRecovery.InlandRecoveryTarget` is a pure function over `Vector3Data`. It heads from the fall point through the last safe feet point and tries candidates past that point at `OvershootDistances` (12, 8 and 4 units), longest first, taking the first for which a delegate reports standing ground, and returns the authored spawn when none does or when the fall has no usable horizontal heading (under half a unit). The heading is what makes it inland: a fall east of the safe point probes west of it, and the tests pin all four directions. An earlier draft offset both axes by a fixed `+distance`, which only goes inland where the lip faces west and south; the fall point and the safe point together already give the direction, so no surface normal is needed.

The behavior is opt-in through a new `pitRecoveryInland` level field (from-scratch levels only, requires `pitRecoveryDamage`), so Conker Colors and chest recovery keep returning to the last grounded point through the unchanged `RecoveryTarget`. Only Mountain Pass writes the field. `PitRecovery` keeps the authored spawn separately from the safe point: `Reset` sets both and `Observe` moves only the safe point.

In the watcher the delegate is a downward raycast from 1000 units above the candidate onto the player's `whatIsGroundOnly` layers, judged by the two values the existing `SafeSupport` check uses: at least 2 units above the kill floor and a normal at least 0.7 up. Not yet verified in the game: that a ray from that height lands on the ledge rather than on a roof or an overhang above it, and that the 12, 8 and 4 unit steps clear the lip at the west chasm.

Mountain Pass writes `pitRecoveryDamage` at 15, the value `scripts/conker_colors.py` uses, so the penalty matches.

Gates: `dotnet test tests/MegabonkLevels.Tests` passes with the new kill floor and level field tests; the Python tests for this level and Conker Colors pass except `test_the_installed_authored_spots_stand_on_ground_the_level_draws`, which reads the gitignored level file and fails in a checkout that lacks it. The watcher is not part of the test project, so it was compiled in a checkout that has the game assemblies; that build succeeds.
<!-- SECTION:NOTES:END -->
