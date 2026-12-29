---
id: TASK-084.05.31
title: Measure how many textured sprites the Vita preview can draw at once
status: To Do
assignee: []
created_date: '2026-12-29T06:30:05Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/vita-runtime.md
parent_task_id: TASK-084.05
priority: medium
type: spike
ordinal: 420000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Adding props, trees, weapon effects and item art to the offline preview needs a draw budget, and none has been measured. The existing 1,000-enemy stress run drew plain boxes under v-sync, so it is not a ceiling and says nothing about textured billboards. The sprite loading work only established that a 230-entry set fits in memory.

It also left an unexplained failure: patched Vita3K crashes in its Vulkan draw path when the first title frames draw about 230 extra sprites, while the same draws later in a session render normally and the code before sprite streaming did not crash. A budget measured without understanding this could mislead.

Use the patched emulator with a scratch profile, never the user's normal profile. Emulator timing is not hardware timing; no console measurement is in scope. Crash dialogs from throwaway builds disrupt the user, so say so before running crash reproductions.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Frame time and draw time are recorded in Vita3K for textured sprites at increasing counts and at small and large on-screen sizes
- [ ] #2 The record states whether v-sync was off, and if it could not be disabled, that the results show only where 60 fps is lost
- [ ] #3 The first-frames draw crash is reproduced and its cause recorded, or recorded as unresolved with what was ruled out
- [ ] #4 docs/vita-offline.md states a working sprite budget, the conditions it was measured under and that hardware is unmeasured
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
