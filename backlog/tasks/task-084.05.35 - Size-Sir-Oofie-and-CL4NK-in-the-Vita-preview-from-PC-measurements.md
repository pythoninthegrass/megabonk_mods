---
id: TASK-084.05.35
title: Size Sir Oofie and CL4NK in the Vita preview from PC measurements
status: In Progress
assignee: []
created_date: '2026-12-29T06:30:17Z'
updated_date: '2027-01-02T02:01:16Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/development.md
parent_task_id: TASK-084.05
priority: low
type: enhancement
ordinal: 12000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Sir Oofie and CL4NK draw on the same quad as Tony McZoom because their PC heights were never measured. docs/vita-offline.md holds the other measured actor heights and the method. PC captures must use an isolated profile and not write to a real save.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Sir Oofie and CL4NK heights are measured on the running PC game at matched depth and recorded with how they were measured
- [ ] #2 The preview sizes both from those measurements, with actor scale fixtures written red first
- [ ] #3 Both stay grounded and uncropped in patched Vita3K, with and without art
- [ ] #4 docs/vita-offline.md is updated
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
