---
id: TASK-084.05.45
title: Swing the Sword the way the character faces in the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:46Z'
updated_date: '2027-01-02T02:03:51Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 5000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview turns each Sword swing to the nearest enemy. The PC swings the way the character faces, so a player who walks away from enemies misses them. This changes how Sir Oofie, the slice's character, plays.

**Already known**
- The PC rule is recorded in docs/vita-offline.md from `ProjectileMelee.TryInit`. The hit circle (radius 5.25 PC units, center 2.5 ahead, both times size) is already right.
- `swing_sword` in `vita/combat/combat.c` calls `aim_at_nearest`, then moves the circle along `game->aim`.
- `game->facing` already holds the last move direction. The Axe and Shotgun use it.

**Decided, do not reopen**
- Use `game->facing`. Standing still keeps the last direction.
- An empty swing still happens on cooldown and still counts toward the swing statistics.
- Look-stick and camera input do not turn the character.
- Targeting for other weapons is TASK-084.05.42, and removing the yellow ring is TASK-084.05.43.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Host fixtures are written red first and stay green under ASan and UBSan
- [ ] #2 Fixtures show an enemy behind the player is missed, one in front is hit, and standing still keeps the last facing
- [ ] #3 The Forest-only, combat, profile and benchmark builds are unchanged
- [ ] #4 A patched Vita3K run on a scratch profile shows it working, with harness-assisted steps labeled
- [ ] #5 docs/vita-offline.md describes the new behavior and lists any remaining difference from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
