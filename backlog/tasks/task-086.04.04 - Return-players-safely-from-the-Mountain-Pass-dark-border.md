---
id: TASK-086.04.04
title: Return players safely from the Mountain Pass dark border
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
parent_task_id: TASK-086.04
type: feature
ordinal: 354000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The dark outer border should be a hazard that returns the player to the prior safe spot with a minor health penalty. The map-edge task tracks wall and invisible-floor repros separately.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Touching the dark border returns the player to their prior safe position inside the intended arena.
- [ ] #2 A single crossing applies a minor health penalty; the returned position supports normal play without immediately retriggering recovery.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
