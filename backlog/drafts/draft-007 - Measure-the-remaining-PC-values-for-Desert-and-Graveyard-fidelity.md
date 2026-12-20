---
id: DRAFT-007
title: Measure the remaining PC values for Desert and Graveyard fidelity
status: Draft
assignee: []
created_date: '2026-12-20 01:13'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.05
parent_task_id: TASK-084.05
priority: medium
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Inputs the other pc-fidelity subtasks need and the previous measurement pass could not read. Unread: each BossLamp's serialized charge time, go-out window and radius (private fields, so not reachable by query-objects; needs an asset read or a native read of the serialized layout); lava and pillar cycle timings; the boss dungeon time limit; the boss room's spawn delay and gate-open delays; the Desert height curve and falloff. Untested on the PC: a walking player at the Desert edge and its corners, and the south and west edges; the Graveyard map's actor scale and camera framing (a harness load with map 8 starts inside the crypt). Evidence stays in ignored .tools/; use the Linux player box offline and check ps before launching or quitting.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each unread value above is read from the pinned build or reported not reachable with the cause, marked measured or estimated.
- [ ] #2 Desert walking-edge and corner behavior is observed with a player moving into the edge, on all four sides.
- [ ] #3 Graveyard map framing and actor scale are captured on the PC map itself, past the first crypt.
- [ ] #4 Results are written to docs/vita-offline.md and the dependent subtasks' descriptions.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
