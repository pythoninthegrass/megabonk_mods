---
id: TASK-084.05.43
title: Match the PC hit rings and affordability highlights in the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-02T01:46:24Z'
updated_date: '2027-01-02T02:01:15Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
type: bug
ordinal: 10000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview draws a yellow ring for the Sword swing area, which the PC game does not show. In Forest it is drawn at a fixed height (render.c raised_ring with floor 0), so on raised ground it sits away from the player. The Firestaff blast ring (orange) is drawn the same way.

The maintainer reports that the PC shows a ring for only a few abilities. It highlights the selectable object instead: red or yellow for a priced item depending on whether the player can afford it, and white for a selectable with no price. A maintainer screenshot of the Forest magnet shrine shows a thin white outline around the whole model, with the name and interact key over it. The preview has no such highlight. Confirm from the pinned build which abilities draw a ring, the highlight rule and which color means which.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The abilities that draw a ring on the PC, and the highlight rule and colors, are recorded with their source from the pinned build
- [ ] #2 The preview draws rings only where the PC does, at the height of the ground under them
- [ ] #3 Priced interactables show the PC affordability highlight and unpriced selectables show the white one, with host fixtures written first
- [ ] #4 A short patched Vita3K check shows the Sword swinging without a ring and each highlight state
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
