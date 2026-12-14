---
id: TASK-088.02
title: Press a stock UI button by name through the game's own click handling
status: To Do
assignee: []
created_date: '2026-12-14T23:11:59Z'
updated_date: '2026-12-14T23:41:32Z'
labels:
  - harness
dependencies:
  - TASK-088.01
parent_task_id: TASK-088
priority: medium
ordinal: 379000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Part of TASK-088. press-death-confirm and press-summary-restart already invoke a button's own click handler, which works without window focus, OS permissions or coordinates, but each covers one button. A general press-by-name command would cover menu navigation (Shop, Unlocks, tabs, entries, Buy, close) the same way. It should go through the button's normal click path so the game reacts as it does to a player's click, not call game methods directly.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A harness command presses a stock UI button named as the listing command names it, through that button's normal click handling
- [ ] #2 An unknown name is rejected with an error listing the available names, and a non-interactable button is rejected with a clear error, in both cases with no side effect
- [ ] #3 The command reports which button it pressed
- [ ] #4 Tests for argument handling and name matching are written first
- [ ] #5 Verified in the running game by opening the Shop and the Unlocks window, switching a tab, selecting an entry and closing each window, with no OS-level input
- [ ] #6 Verified in the running game that a purchase made through it spends the profile balance the same way a real click does
- [ ] #7 docs/development.md documents the command
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tests written first for testable logic
- [ ] #2 Docs updated
- [ ] #3 Conventional commit with no attribution
- [ ] #4 task check passes, or fails only in checks unrelated to the change (name them in the task notes)
<!-- DOD:END -->
