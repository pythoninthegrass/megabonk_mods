---
id: TASK-084.05.10
title: Finish the live PC checks for the Graveyard boss room and Desert stage 2 edge
status: To Do
assignee: []
created_date: '2026-12-20 02:41'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-095
parent_task_id: TASK-084.05
priority: low
ordinal: 402000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The static and first live measurement pass (see docs/vita-offline.md, Graveyard stock route and Desert edge paragraphs) left four values unobserved live. Each is currently marked measured-from-code or estimated, and this task confirms or corrects them on the pinned build (Steam build 21750826, GameAssembly SHA-256 4350a7ae...3d9e) on the Linux player box, offline, original DLL, with ps checked before launching and after quitting. Evidence stays in ignored .tools/evidence/. Method notes: the virtual pad must be started once and the pause from its connect event dismissed (docs/gamepadui.md, Driving stock menus with run.py); a harness load with map 8 leaves the player at the origin, so turn invulnerable on at once and leave the crypt with interact --type InteractableCryptLeave --force; invulnerable is a toggle that a fresh load or restart clears, and in the first pass the player died to the boss in the boss room when it was off. Open items: (1) a BossLamp charge and go-out watched live: charge 3.0 s, drain, and the random go-out window 20 to 75 s, including whether 75 itself can occur; (2) what starts the boss dungeon timer, and the lava's damage in the boss room; (3) the Desert stage 2 edge walked (only its collider extent 528 was read; stages 1 and 3 were walked at about 481 and 577), plus the west edge on a seed without the steep rise seen at z of -200 to 200; (4) the Graveyard actor scale at matched depth on the Graveyard map, which needs the rebuilt DLL for spawn-enemy (back up the original DLL first and restore it afterward).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A lamp's charge time, drain and go-out interval are observed live and compared with 3.0 s, four times faster drain and 20 to 75 s, with the result and any difference written to docs/vita-offline.md.
- [ ] #2 The dungeon timer's start trigger and the lava's damage are read from the pinned build or reported not reachable with the cause, marked measured or estimated.
- [ ] #3 The Desert stage 2 edge is walked on at least two sides and compared with 528, and the west edge is walked on a line that is not blocked by terrain.
- [ ] #4 Graveyard actor heights are measured at matched depth on the Graveyard map and compared with the actor scale table, or reported not reachable with the cause.
- [ ] #5 The original DLL is unchanged or restored with its hash verified, and ps is confirmed empty afterward.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
