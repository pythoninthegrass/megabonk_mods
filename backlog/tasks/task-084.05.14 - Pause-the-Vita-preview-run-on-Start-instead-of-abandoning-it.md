---
id: TASK-084.05.14
title: Pause the Vita preview run on Start instead of abandoning it
status: To Do
assignee: []
created_date: '2026-12-27T21:21:45Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: enhancement
ordinal: 408000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Pressing Start during a run returns to the title and abandons the run with no pause, no run record and no banked silver (handle_buttons in vita/combat/main.c). The game has no pause at all, and later audio settings need a pause panel to live in.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Start during a run opens a pause panel with resume and quit
- [ ] #2 The simulation does not advance while paused, and a button press made in the panel does not leak into the resumed run
- [ ] #3 Quitting from the panel records the run and banks silver as the stock game does, or the difference is documented
- [ ] #4 A short patched Vita3K check on controller input confirms pause, resume and quit
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
