---
id: TASK-086.03.25
title: Correct the distant cyan tint on Mountain Pass shrines
status: To Do
assignee: []
created_date: '2026-12-02T06:49:00Z'
labels:
  - kf1
dependencies: []
references:
  - TASK-086.03.18
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
type: bug
ordinal: 347000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Manual playtest: shrines look light blue or cyan at long horizontal or vertical distances and return to their normal color up close. This symptom is cross-referenced on the native lake-veil task, TASK-086.03.18, but is about shrine rendering.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Capture the same shrine from near, far horizontally, and far above, and identify the source of the cyan tint.
- [ ] #2 The distant shrine no longer shifts to unintended cyan, while close-up shrine appearance and the authored Mountain Pass valley fog remain intact.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
