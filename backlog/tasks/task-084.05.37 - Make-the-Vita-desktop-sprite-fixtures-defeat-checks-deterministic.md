---
id: TASK-084.05.37
title: Make the Vita desktop sprite fixture's defeat checks deterministic
status: To Do
assignee: []
created_date: '2026-12-31T19:16:26Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
parent_task_id: TASK-084.05
priority: medium
type: bug
ordinal: 428000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
test_desktop --sprite (vita/combat/test_forest_play.c, run by task vita:offline:desktop) fails intermittently where it expects the player to die. On main at 2e6a1d4 it failed 11 of 120 runs: mostly the defeat check in lose_run, plus two later checks that also expect COMBAT_DEFEAT. It failed 6 of 60 runs with the weapon framework applied. Runs seed from the clock. An unconfirmed guess at the cause is that the enemy placed on the player does not always land the killing hit, through evasion or a weapon killing it first.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The cause of the intermittent defeat check is identified
- [ ] #2 test_desktop --sprite passes 200 consecutive runs
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
