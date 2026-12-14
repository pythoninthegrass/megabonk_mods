---
id: TASK-088.01
title: >-
  List the game's own UI buttons with names, screen rectangles and clickable
  state
status: To Do
assignee: []
created_date: '2026-12-14T23:11:59Z'
labels:
  - harness
dependencies: []
parent_task_id: TASK-088
priority: medium
ordinal: 378000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Part of TASK-088. The ui-tree command lists only the mod's editor widgets and needs editor mode, so a caller wanting to press a stock button (Shop, Unlocks, Buy, Confirm, a tab, a grid entry) has to estimate its center from a screenshot. The game's menus are Unity UI objects in the same process, so their names, screen rectangles and whether they can be clicked are readable directly. This gives exact targets and is the vocabulary the press-button and screen-state commands build on.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A harness command lists the active stock UI buttons on screen, each with a stable name, its rectangle in screenshot pixels (origin top left, the space the mouse command uses) and whether it is interactable
- [ ] #2 It works outside editor mode, including on the main menu with no run loaded
- [ ] #3 Inactive, hidden or fully transparent buttons are not listed
- [ ] #4 Names stay the same across launches for the same button, and duplicate names are disambiguated in a documented way
- [ ] #5 An optional point argument reports the topmost listed button containing that pixel, or none
- [ ] #6 Tests for argument parsing and naming logic are written first
- [ ] #7 Verified in the running game on the main menu, the Shop and the Unlocks window, with listed rectangles matching the buttons in a screenshot
- [ ] #8 docs/development.md documents the command
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
