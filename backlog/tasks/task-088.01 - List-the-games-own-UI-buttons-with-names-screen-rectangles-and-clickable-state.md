---
id: TASK-088.01
title: >-
  List the game's own UI buttons with names, screen rectangles and clickable
  state
status: In Progress
assignee: []
created_date: '2026-12-14T23:11:59Z'
updated_date: '2026-12-14T23:30:50Z'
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

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Pure logic (no Unity), unit tested first: src/MegabonkLevels.Mod/stock_ui_buttons.cs. It holds the name scheme, the CanvasGroup chain resolver (effective alpha, interactable, blocksRaycasts), the on-screen rect test and the draw-order comparer.
2. Naming scheme: name = hierarchy path from the scene root object down to the button, joined by "/". A segment that shares its name with a sibling gets "[i]", the zero-based index among same-named siblings in hierarchy order. Any remaining duplicate in one listing (two same-named scene roots) gets "#2", "#3". The scheme depends only on the button's place in the hierarchy, so it does not change when other windows open, and a bare GameObject name like B_Continue is never used alone. A "label" field carries the TMP text as a hint, not as the key.
3. Command "ui-buttons" with optional x/y (both or neither, same TryReadCoordinate as ui-tree). Result {buttons:[{name,label,kind,x,y,width,height,interactable}], at?}. Listed topmost first (canvas sorting layer, order, then depth-first sibling order), so "at" is the first containing entry. Works outside editor mode.
4. Mod side: Resources.FindObjectsOfTypeAll sweep for Button and Toggle, drop prefab assets and anything not activeInHierarchy, drop disabled components, effective CanvasGroup alpha 0, zero-size or off-screen rects. Rect from RectTransform world corners via RectTransformUtility.WorldToScreenPoint with the root canvas camera (null for overlay), flipped with UiWidgets.FromScreenRect. interactable = Selectable.interactable AND every CanvasGroup interactable AND blocksRaycasts up the chain.
5. Exposure, same as ui-tree: run.py ui-buttons [X Y], MCP tool ui_buttons, console verb debug.ui_buttons, docs/development.md command table and a "Stock UI buttons" section. Pressing and screen state are left to 088.02 and 088.03.
6. Tests first: harness_command_tests (TryParse_UiButtons_*), stock_ui_buttons_tests, test_run.py, test_mcp_server.py, console registry tests. Run red, then implement.
7. Live check: task mod:build, relaunch --no-level, main menu list vs screenshot; ask the maintainer to open Shop and Unlocks (no OS input from me); point lookup; compare names across a clean relaunch.
<!-- SECTION:PLAN:END -->
