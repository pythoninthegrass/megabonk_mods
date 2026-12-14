---
id: TASK-087.02
title: 'Dev harness: silver command reads or sets the player''s silver'
status: To Do
assignee: []
created_date: '2026-12-14T22:39:29Z'
labels:
  - harness
dependencies: []
parent_task_id: TASK-087
priority: medium
ordinal: 375000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Checks of the silver economy in the shipped game (the character shop, quest rewards, unlock prices) need a profile holding a chosen amount of silver, which today takes many runs. The pinned build has `AddSilver`/`RemoveSilver` and an `A_SilverChanged` event on a class holding an int `silver` field (see .tools/il2cpp_dump/dump.cs); the worker confirms which silver balance the shop spends from. The existing `item` command is the pattern for a read-or-set value.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A `silver` harness command reads the current silver balance
- [ ] #2 With an amount, the `silver` command sets the balance
- [ ] #3 A negative amount is rejected with a clear error
- [ ] #4 The shop and any silver display show the new amount, and a purchase spends from it, confirmed in the running game
- [ ] #5 The set balance persists through a clean relaunch like earned silver does, or the task records that it does not
- [ ] #6 Tests for the command's argument handling are written first
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
