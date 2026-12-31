---
id: TASK-084.05.36.02
title: Draw Desert props and trees in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-31T16:25:50Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.31
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05.36
priority: low
type: enhancement
ordinal: 427000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline Desert has no bushes, cacti or trees. PC captures identify these families and their density for individual runs; confirm seed and stage behavior before claiming placement parity. Use art sourced from the user's own install and keep derived files out of Git and the VPK.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Desert draws locally generated stock prop and tree art where supported, without changing gameplay or collision.
- [ ] #2 Missing scenery files preserve a playable graybox preview.
- [ ] #3 Patched Vita3K in a scratch profile confirms representative placement and counts actual draws against the measured sprite budget.
- [ ] #4 The offline preview documentation describes placement fidelity and remaining PC differences.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
