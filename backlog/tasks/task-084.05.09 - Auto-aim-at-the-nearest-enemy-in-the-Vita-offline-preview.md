---
id: TASK-084.05.09
title: Auto aim at the nearest enemy in the Vita offline preview
status: To Do
assignee: []
created_date: '2026-12-17 05:35'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.06
parent_task_id: TASK-084.05
priority: medium
ordinal: 396000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Once the right stick is the camera look stick, weapon aim in the Vita offline preview follows the last left-stick move direction. On the PC weapons auto aim and fire, and only the sniper has opt-in manual aim. Add nearest-enemy targeting to the sim for the weapons that read game->aim (Tony's hitscan cone and the sword swing), keeping the dagger's existing targeting. Needs a decision on tie-breaking, range and whether sniper-style manual aim is modeled. Camera pitch and yaw must stay view-only.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Weapons that read game->aim fire at the nearest enemy without player aim input, matching the PC's auto aim, covered by host fixtures written red first.
- [ ] #2 Camera input still never changes aim, hitboxes, ranges or spawning.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
