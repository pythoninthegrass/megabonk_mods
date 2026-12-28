---
id: TASK-084.05.29
title: Apply the triggered items in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-28T14:49:20Z'
labels:
  - ps-vita
dependencies:
  - TASK-084.05.28
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
ordinal: 423000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Items that act on hits, kills, damage taken or timers make up most build variety and need their own effect hooks. Offline preview only. Behavior and proc order come from the pinned v1.0.69 build. Expected to take several sessions; split by trigger type if one pull request would be too large to review.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every item classified as triggered works on its pinned trigger, chance and stacking, with host fixtures written red first
- [ ] #2 Items still unsatisfiable are listed with the missing system and are not offered
- [ ] #3 A host stress fixture with 240 enemies and many stacked items records tick time
- [ ] #4 Other builds keep their behavior and docs/vita-offline.md is updated
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
