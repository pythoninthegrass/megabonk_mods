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
- [ ] #3 When no standing ground exists inland within reach of the fall point, the player returns to the authored spawn.
- [ ] #4 Conker Colors recovery is unchanged and its existing tests still pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
