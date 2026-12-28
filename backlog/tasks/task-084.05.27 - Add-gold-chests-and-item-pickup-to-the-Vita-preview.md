---
id: TASK-084.05.27
title: Add gold, chests and item pickup to the Vita preview
status: To Do
assignee: []
created_date: '2026-12-28T14:49:13Z'
labels:
  - ps-vita
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
ordinal: 421000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview has no gold and no way to obtain an item, so none of the catalog's items can be applied and the Golden tome is not offered. This provides the income, the chest and the run inventory that the item tasks build on. Offline preview only. Income, chest price growth, rarity odds and the luck and XP gain effects come from the pinned build; ask the owner when one cannot be established.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Kills pay gold as the pinned build does and the HUD shows it
- [ ] #2 Chests appear, cost gold with the pinned price growth and grant an item with the pinned rarity odds, including luck
- [ ] #3 Held items and their stacks persist across stage portals and show on screen
- [ ] #4 The Golden tome is offered and changes gold income, and XP gain changes XP received
- [ ] #5 Host fixtures are written red first, other builds keep their behavior and docs/vita-offline.md is updated
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
