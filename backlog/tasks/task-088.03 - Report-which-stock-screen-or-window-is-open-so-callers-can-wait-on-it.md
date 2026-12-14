---
id: TASK-088.03
title: Report which stock screen or window is open so callers can wait on it
status: To Do
assignee: []
created_date: '2026-12-14T23:12:00Z'
updated_date: '2026-12-14T23:41:32Z'
labels:
  - harness
dependencies:
  - TASK-088.01
parent_task_id: TASK-088
priority: medium
ordinal: 380000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Part of TASK-088. After pressing a menu button, a caller cannot tell when the next screen is ready, so it sleeps a fixed time and reads a screenshot, which wastes time or catches a loading screen or transition. The state command reports the run and editor but not which game screen or window is showing. Exposing that lets a caller poll until the expected screen is up.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The state result names the current top-level screen (for example main menu, character select, map select, in run, death screen, run summary) and any open window over it (for example Shop, Unlocks, Quests, Settings, a reward window)
- [ ] #2 A screen or window the harness does not recognize is reported as unknown rather than omitted or misnamed
- [ ] #3 A transition in progress is distinguishable from a settled screen
- [ ] #4 Tests for the screen-classification logic are written first
- [ ] #5 Verified in the running game across main menu, Shop, Unlocks, a run, the death screen and the run summary
- [ ] #6 docs/development.md documents the new state fields
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tests written first for testable logic
- [ ] #2 Docs updated
- [ ] #3 Conventional commit with no attribution
- [ ] #4 task check passes, or fails only in checks unrelated to the change (name them in the task notes)
<!-- DOD:END -->
