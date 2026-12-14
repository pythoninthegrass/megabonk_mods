---
id: TASK-088.04
title: Read shop and unlock data from the game instead of from screenshots
status: To Do
assignee: []
created_date: '2026-12-14T23:12:00Z'
updated_date: '2026-12-14T23:41:32Z'
labels:
  - harness
dependencies:
  - TASK-087.02
parent_task_id: TASK-088
priority: medium
ordinal: 381000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Part of TASK-088. Checking the economy today means reading silver totals, prices and lock state off a screenshot, which is error prone and costs a screenshot per check. That data is game state the harness can read. A caller should be able to ask what the Shop and Unlocks offer, what each costs, whether it is owned or locked and why, and the current balance, without looking at pixels.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A harness command reports the Shop entries with name, current level and maximum, next price and whether it can be bought now
- [ ] #2 It reports the Unlocks entries per category with name, owned or locked, price where one applies, and the unlock requirement text where locked
- [ ] #3 It reports the current silver balance alongside, matching the silver command
- [ ] #4 It works from the main menu with no run loaded
- [ ] #5 Tests for argument handling and result shaping are written first
- [ ] #6 Verified in the running game against what the Shop and Unlocks windows show for at least one owned, one buyable and one locked entry
- [ ] #7 docs/development.md documents the command
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tests written first for testable logic
- [ ] #2 Docs updated
- [ ] #3 Conventional commit with no attribution
- [ ] #4 task check passes, or fails only in checks unrelated to the change (name them in the task notes)
<!-- DOD:END -->
