---
id: TASK-090.04
title: Fold scripted route playing into the vita MCP server
status: To Do
assignee: []
created_date: '2026-12-16T18:35:35Z'
updated_date: '2026-12-16T18:42:02Z'
labels:
  - ps-vita
  - dev-harness
dependencies:
  - TASK-090.02
  - TASK-090.03
parent_task_id: TASK-090
ordinal: 389000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Route scripts (reach the shrine, summon the boss, fight, take the portal, enter the final arena) currently live as untracked scratch files under .tools and are rewritten per task. Making them reusable, tested tool calls in the vita MCP server removes that repetition and records exactly what each run did. The vita MCP is a separate repository.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A vita MCP route tool plays a named route (character, tier, stage range) and returns per-stage outcomes, timings and evidence screenshot paths.
- [ ] #2 A played mode uses only normal stick and button input plus read-only state, and an assisted mode may use harness commands; the result states which mode ran and which commands were assisted.
- [ ] #3 Route steps are exposed as testable library functions with unit tests written first for step selection, stuck and death handling, and upgrade choice.
- [ ] #4 Unsupported level, tier and character combinations return explicit errors; the preview's missing Desert and Graveyard maps are reported, not skipped.
- [ ] #5 A failed route reports the stage reached, the cause (death, stuck, timeout) and leaves the game in a recoverable state.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
