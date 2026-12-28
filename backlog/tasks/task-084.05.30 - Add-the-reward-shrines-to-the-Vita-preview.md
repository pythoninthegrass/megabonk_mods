---
id: TASK-084.05.30
title: Add the reward shrines to the Vita preview
status: To Do
assignee: []
created_date: '2026-12-28T18:35:25Z'
labels:
  - ps-vita
dependencies:
  - TASK-084.05.29
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
ordinal: 424000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview has the boss shrine and the Desert grave chain but no reward shrines, so runs lack their upgrades and Beacon and Wrench, which act on charge shrines, cannot be offered. Offline preview only. Shrine types, rewards, spawn counts and placement come from the pinned v1.0.69 build. Charge shrines come first. Split by shrine type if one pull request would be too large to review. Pots, Shady Guy and the microwave are not part of this task.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every shrine type the pinned build places on the preview's maps is listed with its reward, spawn count and whether the preview can apply it
- [ ] #2 Charge shrines spawn, charge and grant their reward as on the pinned build, with host fixtures written red first
- [ ] #3 Beacon and Wrench are applied and offered by chests
- [ ] #4 Each other shrine type is implemented or listed with the missing system
- [ ] #5 Other builds keep their behavior and docs/vita-offline.md is updated
- [ ] #6 A Vita3K check shows the shrines drawn and usable
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
