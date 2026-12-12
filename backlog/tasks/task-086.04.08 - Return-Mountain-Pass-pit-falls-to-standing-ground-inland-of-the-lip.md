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
- [x] #1 The Mountain Pass level sets pit recovery and a player who falls below the kill floor is returned to standing ground with a health penalty, in the direction inland from where he fell rather than at the fall point.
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
Criteria #1 (code part), #3 and #4 are done. #2 needs the running game and is left unchecked: this checkout has neither the game nor `.tools/`, so the five consecutive falls at the west chasm cannot be driven here.

`PitRecovery.RecoveryTarget` now takes a delegate that answers whether standing ground exists at a candidate point, and tries candidates inland of the last safe feet point at `OvershootDistances` (12, 8, 4 units), longest first, taking the first that has ground. The choice is a pure function over `Vector3Data` with no Unity types, so the overshoot order and the fallback are unit-tested without the game. `PitRecovery` keeps the authored spawn separately from the tracked safe feet point: `Reset` sets both, and `Observe` moves only the safe point, so a fallback still returns where the level authored the player rather than wherever he last grounded. When nothing inland has ground the authored spawn is returned instead of the fall point.

The offset is applied to both axes, so the candidate sits diagonally inland. The fall point alone does not say which way the lip faces, so an axis choice would need the surface normal, which the pure function deliberately does not take. In the watcher the delegate is a downward raycast from well above the candidate onto the ground layer, the same probe style as the existing `SafeSupport` check, judged by the same two values that check uses: at least 2 units above the kill floor and a normal at least 0.7 up. Chest recovery borrows the tile collider's layer recorded at `Arm`, since only the player has a `PlayerMovement` whose `whatIsGroundOnly` identifies ground; an unset mask leaves chest recovery to the spawn fallback, which is what it did before.

The level writes `pitRecoveryDamage` at 15, the same value `scripts/conker_colors.py` uses, and `LEVEL_FIELDS` carries the field. Conker Colors is untouched: its own tests still pass, including the one that pins its level output by digest.

Two blockers, both environmental and neither a defect in this change. The static analyzer reports the five imports in `tests/test_kf1_mountain_pass.py` as unresolvable and the game types in `kill_floor_watcher.cs` as missing. For the Python five, `pyproject.toml` declares `pythonpath = ["scripts", "src"]` plus `pillow` and `pytest`, which the analyzer does not read; the same notes sit on import lines this change never touched, and the real run resolves all five. For the C# notes, `kill_floor_watcher.cs` is compile-linked by no `.csproj` in the repository and the mod project needs game assemblies that this checkout deliberately lacks; `dotnet build` on the mod project fails identically on the pristine tree. `Func<>`, which the analyzer also flags in the watcher, resolves in `kill_floor.cs` in the same namespace, and that file is compiled by the test project, which passes.

Gates run on this change: `dotnet test tests/MegabonkLevels.Tests` passes 2955 of 2955 with none skipped; `uv run pytest tests/test_kf1_mountain_pass.py tests/test_conker_colors.py` reports 188 passed and 15 skipped with one failure, `test_the_installed_authored_spots_stand_on_ground_the_level_draws`, which reads the gitignored `.tools/kf1/kf1-mountain-pass.mblevel.json` and fails identically on the pristine tree; `ruff` and `markdownlint` both exit 0. `task check` itself cannot pass here because the mod build needs the absent game assemblies.
<!-- SECTION:NOTES:END -->
