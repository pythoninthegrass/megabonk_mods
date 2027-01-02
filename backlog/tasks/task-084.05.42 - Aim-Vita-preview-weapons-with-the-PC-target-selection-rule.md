---
id: TASK-084.05.42
title: Aim Vita preview weapons with the PC target-selection rule
status: Done
assignee: []
created_date: '2027-01-02T01:21:27Z'
updated_date: '2027-01-02T07:51:44Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.09
references:
  - >-
    https://github.com/martin2844/OpenBonk/tree/5f0d282efdc7d44021d9d50dfb74871a8b8345fd/unity/OpenBonk/Assets/Scripts/Assembly-CSharp/Assets/Scripts/Inventory__Items__Pickups/Weapons
  - TASK-084.05.09
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: enhancement
ordinal: 4000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview points weapons at the nearest live enemy within reach, by distance, ties to the lowest slot. The maintainer chose that as a simplification when auto-aim was added, but the task text described the goal as matching the PC's auto aim, and the PC does not pick by distance alone. Enemies in front of the player, bosses and nearby enemies behind the player are ranked differently, and an enemy behind a wall can be skipped. Until the preview uses the PC rule, which enemy a weapon fires at, and therefore kill order, boss focus and survivability, differs from the PC whenever several enemies are in reach.

Unverified lead: OpenBonk's reconstructed C# (EnemyTargeting, under Assets/Scripts/Inventory__Items__Pickups/Weapons) scores each candidate from its distance, how closely it faces the player's facing direction, an extra preference for enemies that are close but behind the player, a boss bonus, and a line-of-sight check against projectile obstructions. Read it as a starting point only. The reconstruction is not a byte-for-byte decompilation, so the scoring terms, constants and obstruction rule must be confirmed against the pinned build's native code or a played Windows run before they are used. Also establish which weapons call this selection on the PC and which aim another way, so the change applies only where the PC applies it. Out of scope: manual aim for the sniper, which stays unmodeled.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The PC target-selection rule (scoring terms, constants, tie handling and the obstruction check) is confirmed from the pinned build's native code or a measured PC run, and its source is recorded in docs/vita-offline.md
- [x] #2 Which weapons use the rule on the PC, and which aim another way, is recorded in docs/vita-offline.md, and any difference the preview keeps is listed with the reason
- [x] #3 Host fixtures written red first cover a facing enemy beating a nearer one to the side, a close enemy behind the player, the boss bonus, an obstructed candidate being skipped, ties, and no enemy in reach keeping the existing aim
- [x] #4 Every weapon in the offline preview that picks an aim target uses the confirmed rule; the Forest-only, Tony and benchmark builds keep their current aiming
- [x] #5 Camera input still never changes aim, hitboxes, ranges or spawning, and the desktop fixture that compares runs with and without tilt input stays green
- [x] #6 A short patched Vita3K run shows a weapon choosing a different target than nearest-by-distance would in a crowded scene, recorded as a screenshot with the positions that explain the choice
- [x] #7 task check passes and docs/vita-offline.md describes the targeting model, replacing the nearest-enemy description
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
1. Read EnemyTargeting and its callers in the pinned native code; read the masks and heights from a live run.
2. Write host fixtures for the rule and see them fail.
3. Add targeting.c and route every offline weapon that picks a target through it; leave the other builds on nearest-enemy.
4. Stage a crowded scene in patched Vita3K and record positions and screenshots.
5. Update docs/vita-offline.md and run the builds and task check.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
- The rule, its native addresses, the weapons that use it and the differences kept are in docs/vita-offline.md under Target selection.
- The Vita3K scene exposed an older bug: the facing was zero from the start of a run until the first move. It is fixed with a fixture that failed first.
- Vita3K, scratch profile, harness-assisted: in two of two trials the first fireball struck the GoblinTank ahead at 7.10 world units and left three nearer ones, from 5.61, at full health. Positions and screenshots are local in .tools/evidence/vita-aim-084.05.42/vita3k.
- The Sword still turns to the nearest enemy. The PC does not use the rule for it, and its facing is TASK-084.05.45.
- Checks: the desktop offline, forest, combat and profile builds and the Vita offline and forest builds pass; the desktop offline build includes the tilt comparison. task check passes with 3505 tests. It needs the gitignored KF1 inputs, which were linked into the worktree.
- Not run on a physical console.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Replace nearest-enemy aiming in the offline Vita preview with the PC target-selection rule: scored first shots, random later shots and bounces, and terrain hiding enemies. Set the facing at the start of a run. Document the rule, its native sources, which weapons use it and the differences kept.
<!-- SECTION:FINAL_SUMMARY:END -->
