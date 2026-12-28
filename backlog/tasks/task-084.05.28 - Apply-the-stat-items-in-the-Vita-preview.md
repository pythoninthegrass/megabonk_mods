---
id: TASK-084.05.28
title: Apply the stat items in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-28T14:49:17Z'
labels:
  - ps-vita
dependencies:
  - TASK-084.05.27
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
ordinal: 422000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
With chests in the preview, items whose effect is a change to player or weapon stats can be granted and applied. This includes the defensive stats the preview still lacks (thorns, overheal, damage reduction, Aegis) where an item needs them. Offline preview only. Effects and stacking come from the pinned v1.0.69 build. Items that depend on systems the preview lacks are listed, not faked, and are not offered.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every catalog item is classified as stat, triggered or unsatisfiable with the missing system named
- [ ] #2 Each stat item changes play as the pinned build does, including stacking and max amount, with host fixtures written red first
- [ ] #3 Chests offer only items that have an implemented effect
- [ ] #4 Other builds keep their behavior and docs/vita-offline.md is updated
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
