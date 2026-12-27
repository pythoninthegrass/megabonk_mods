---
id: TASK-084.05.21
title: Add reroll, skip and banish to the Vita level-up screen
status: To Do
assignee: []
created_date: '2026-12-27T21:22:05Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.20
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 415000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The level-up screen only allows picking one of the offers. The stock game grants reroll, skip and banish counts through the silver shop.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Reroll, skip and banish work on controller input with shop-granted counts per run
- [ ] #2 A banished entry does not return in that run
- [ ] #3 Host fixtures cover exhausted counts and an emptied pool
- [ ] #4 A short patched Vita3K check uses all three
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
