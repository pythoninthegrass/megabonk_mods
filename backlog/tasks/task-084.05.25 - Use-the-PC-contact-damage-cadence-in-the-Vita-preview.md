---
id: TASK-084.05.25
title: Use the PC contact-damage cadence in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-28T06:22:47Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.15
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: enhancement
ordinal: 419000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview lets contact damage hit the player once per second in total. The pinned v1.0.69 build instead gives each enemy its own 0.3 s attack cooldown (MyPlayer constructor, RVA 0x4B78F0, applied in OnCollisionStay, RVA 0x4B5280), and PlayerHealth.Damage (RVA 0x428220) refuses a hit only during a short shared window after an "Enemy" source hit (0.15 s set, refused while more than 0.1 s remains). A crowd is therefore much more dangerous on PC. With health and damage now in PC units, adopting the cadence raises difficulty sharply, so the maintainer needs to see the effect before it is accepted.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Host fixtures show each touching enemy hits on its own 0.3 s cooldown with the native shared window between hits
- [ ] #2 The effect on survival time per playable character is measured and accepted by the maintainer
- [ ] #3 Forest-only, combat, profile and benchmark builds keep their behavior
- [ ] #4 docs/vita-offline.md describes the cadence
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
