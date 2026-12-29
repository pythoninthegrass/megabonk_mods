---
id: TASK-084.05.32
title: Draw Vita preview ghosts in flight orientation without stretching their art
status: To Do
assignee: []
created_date: '2026-12-29T06:30:08Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: low
type: enhancement
ordinal: 421000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Ghosts fly horizontally on the PC. The preview draws a camera-facing quad at the measured height and length (0.68 tall, 1.25 long for the plain ghost), so upright ghost art is stretched sideways and reads as a flat ellipse. This affects the whole ghost family on Graveyard and the Desert grave chain. The measured sizes in docs/vita-offline.md stay as they are. Game-derived art stays under ignored .tools/ paths.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Ghost family sprites draw in the PC's flight orientation with the art's aspect ratio preserved
- [ ] #2 The measured height and length checks in the actor scale fixture still pass
- [ ] #3 Graybox fallback still works when ghost art is absent
- [ ] #4 A patched Vita3K frame with art staged is compared against a PC reference and docs/vita-offline.md is updated
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
