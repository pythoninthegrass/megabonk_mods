---
id: TASK-084.05.38
title: Push the player back on a damaging hit in the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-01T18:41:24Z'
updated_date: '2027-01-02T02:01:15Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.25
parent_task_id: TASK-084.05
priority: low
type: enhancement
ordinal: 6000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The pinned v1.0.69 PC build knocks the player away on each damaging hit whose DamageContainer has knockback above zero (MyPlayer.OnDamage, RVA 0x4B5950, calls PlayerMovement.RocketJump with the hit direction; contact knockback is 3 for every enemy, EnemyData.GetKnockback RVA 0x383BE0). The Vita preview has no such push, so a crowd stays on the player longer than on PC. The RocketJump body has not been examined yet.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The impulse for contact and projectile knockback values is established from the pinned build with a source for each value
- [ ] #2 Host fixtures show a damaging hit pushes the player as the build does and an evaded or refused hit does not
- [ ] #3 docs/vita-offline.md describes the push
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
