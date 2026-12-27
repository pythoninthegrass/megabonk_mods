---
id: TASK-084.05.19
title: Add quest and unlock screens to the Vita preview
status: To Do
assignee: []
created_date: '2026-12-27T21:22:01Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.18
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 413000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Completed quests have to be claimed and unlocked content bought before it appears in a run. The preview only has a claim and buy shortcut for CL4NK on the character screen, and offers ignore unlock state.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Quests can be browsed and claimed on controller input, and each reward pays once
- [ ] #2 Characters, weapons and tomes show locked, buyable and owned states with prices confirmed against the pinned build per category
- [ ] #3 Offer pools contain only unlocked content
- [ ] #4 A short patched Vita3K check claims a quest, buys an unlock and finds it after relaunch
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
