---
id: TASK-084.05.39
title: Add the Bone, Bow, Axe and Shotgun weapons to the Vita preview
status: Done
assignee: []
created_date: '2027-01-01T20:22:45Z'
updated_date: '2027-01-01T21:43:36Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.23
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 430000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview has four weapons (Sword, Firestaff, Revolver and Wireless Dagger) on a shared framework. This is the first of about seven tasks for the other 26, taking four of the projectile family. The content catalog gives their base numbers and upgrade stats: Bone (damage 11, bounces), Bow (damage 9, does not bounce), Axe (damage 6, two projectiles) and Shotgun (damage 9). Flight, hit and targeting behavior has to come from the pinned build, checked against native code where OpenBonk is the lead. Unlock gates differ: Axe has the quest a_axe (2000 Sword kills); Shotgun has a_shotgun (a chance find from a tumbleweed on Desert tier 2), which the preview cannot complete, so ask the maintainer whether to offer it; Bone is Calcium's starting weapon; how the PC gates Bone and Bow is not yet established. Adding playable characters is out of scope.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Bone, Bow, Axe and Shotgun run through the weapon framework with their own flight, hit and targeting behavior from the pinned build
- [x] #2 Each weapon's behavior fixtures cite the native or OpenBonk source
- [x] #3 Each weapon's upgrade offers change the stats the content catalog lists for it, with base values taken from the generated tables
- [x] #4 Each weapon's unlock gate and element status follow the pinned build, with any difference in the preview decided by the maintainer and documented
- [x] #5 A short patched Vita3K check on a scratch profile shows each of the four weapons firing
- [x] #6 Forest-only, combat, profile and benchmark builds keep their behavior and docs/vita-offline.md describes the new weapons
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Research the pinned build (GameAssembly 4350a7ae..., dump.cs, native disassembly, serialized weapon assets; OpenBonk as lead only) for Bone, Bow, Axe and Shotgun: targeting, flight, lifetime, hits and repeat hits, bounces, burst and cooldown, stat scaling, element/status/proc, unlock gate. Present a table per weapon with sources.
2. Ask the maintainer before deciding whether the preview offers Shotgun, Bone or Bow where it cannot follow the PC gate, and on any contradiction or unestablished value.
3. Write failing host fixtures for each weapon (flight, hits, repeat hits, bounces, burst and cooldown, upgrades, unlock gate) and for shot-capacity behavior with four weapons.
4. Implement in the weapon framework with base values from the generated tables; Forest-only, combat, profile and benchmark builds unchanged; save format unchanged.
5. Update docs/vita-offline.md; run focused tests, vita:offline:desktop, vita:forest:desktop, vita:combat:desktop, vita:offline, a patched Vita3K check, task check.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Established from the pinned build (GameAssembly 4350a7ae): Bone and Bow carry no achievement requirement, prerequisite unlockable or price, so they are owned from the start. Axe needs a_axe and a purchase. Shotgun's a_shotgun is a 5% roll per tumbleweed interaction at map index 1, which the preview cannot do; the maintainer decided the preview offers Shotgun from the start, like the Dagger. All four are Neutral with no status effect.

Differences kept in the preview: facing is the last movement direction and is not saved; Bone and Bow use the existing 0.4 world unit hit radius against point enemies; terrain and line of sight are ignored; the shared 128 shot array drops a new shot when full.

Verification: host fixtures, vita:offline:desktop, forest:desktop, combat:desktop, combat:profile:desktop, vita:offline and task check pass. Patched Vita3K, harness build on a scratch profile with a written save (assisted runs), showed all four firing. Stress: 240 enemies, up to 40 extra projectiles peaked at 94 shots; 200 extra filled the array on about a third of ticks with the new set. No physical console run; no save format change.

Found, not changed: forest ground rings draw at a fixed height, so the Sword and Firestaff rings float when the player stands on a sunken tile. The new Shotgun rings follow the terrain.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Add Bone, Bow, Axe and Shotgun to the Vita offline preview with their own flight, hit and targeting rules, catalog upgrades and unlock gates; Shotgun is offered from the start.
<!-- SECTION:FINAL_SUMMARY:END -->
