---
id: TASK-084.05.39
title: Add the Bone, Bow, Axe and Shotgun weapons to the Vita preview
status: To Do
assignee: []
created_date: '2027-01-01T20:22:45Z'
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
- [ ] #1 Bone, Bow, Axe and Shotgun run through the weapon framework with their own flight, hit and targeting behavior from the pinned build
- [ ] #2 Each weapon's behavior fixtures cite the native or OpenBonk source
- [ ] #3 Each weapon's upgrade offers change the stats the content catalog lists for it, with base values taken from the generated tables
- [ ] #4 Each weapon's unlock gate and element status follow the pinned build, with any difference in the preview decided by the maintainer and documented
- [ ] #5 A short patched Vita3K check on a scratch profile shows each of the four weapons firing
- [ ] #6 Forest-only, combat, profile and benchmark builds keep their behavior and docs/vita-offline.md describes the new weapons
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
