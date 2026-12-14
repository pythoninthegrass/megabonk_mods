---
id: TASK-088
title: Drive and read the game's stock menus through the harness
status: To Do
assignee: []
created_date: '2026-12-14T23:11:59Z'
updated_date: '2026-12-14T23:42:13Z'
labels:
  - harness
dependencies:
  - TASK-088.01
  - TASK-088.02
  - TASK-088.03
  - TASK-088.04
priority: medium
ordinal: 377000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Checks on the shipped game's own screens (main menu, Shop, Unlocks, death summary, reward windows) can only be driven today by reading a screenshot, guessing a button's pixel center, and posting real OS mouse events from an external helper, then sleeping a fixed time and reading another screenshot. It is slow, the guessed coordinates miss, the fixed waits either waste time or catch a transition, and it only works while the game window is fullscreen at the screen origin and on top. The harness already does this properly for the mod's own editor (ui-tree, click-widget) and for two stock buttons (press-death-confirm, press-summary-restart), because the game's UI is Unity UI living in the same process as the mod. Extending that in-process approach to the stock menus removes the need for any OS-level input driver on macOS for navigation checks. Real OS input remains a separate concern, kept for checks whose subject is the input path itself.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A stock-menu navigation check (open Shop, open Unlocks, select an entry, buy it, close it) runs end to end through harness commands with no OS-level input and no screenshot-derived coordinates
- [ ] #2 All subtasks are done
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tests written first for testable logic
- [ ] #2 Docs updated
- [ ] #3 Conventional commit with no attribution
- [ ] #4 task check passes, or fails only in checks unrelated to the change (name them in the task notes)
<!-- DOD:END -->
