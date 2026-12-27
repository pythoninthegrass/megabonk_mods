---
id: TASK-084.05.18
title: Track and complete general quests from run events in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-27T21:21:58Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.13
  - TASK-084.05.17
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 412000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The pinned reference has 117 general quests that gate characters, weapons, tomes, items, shop entries and maps. The preview models three as flags and counts nothing. Many catalog quest rows have no reward link, and triggers live in game logic. Quests that need content the preview does not have yet cannot be satisfied and must be listed rather than faked. Expected to take about three sessions.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Stat counters update from run events and persist
- [ ] #2 Every quest the current content can satisfy completes on its stock condition, with positive and negative host fixtures
- [ ] #3 Each quest not yet satisfiable is listed with the missing system
- [ ] #4 The CL4NK, Desert and Graveyard unlocks run through the quest engine and existing saves keep them
- [ ] #5 Rewards with no catalog link are confirmed from the pinned build or marked unknown
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
