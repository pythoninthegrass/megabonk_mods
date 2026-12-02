---
id: TASK-086.03.30
title: Remove stray landmasses below Mountain Pass
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
labels:
  - kf1
dependencies: []
references:
  - TASK-086.04.02
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
type: bug
ordinal: 352000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The manual playtest found stray landmasses below the intended level. The edge task also records stock Forest geometry beneath Mountain Pass; identify the source of each stray surface before changing it.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Inspect below the level and distinguish stray geometry from intentional Mountain Pass terrain, background, and boundary surfaces.
- [ ] #2 Stray landmasses are gone from below-level views without changing intended playable terrain or stock map geometry.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
