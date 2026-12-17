---
id: TASK-084.05.08
title: >-
  Let the player fall off ridges and cliffs and handle the map edge in the Vita
  offline preview
status: To Do
assignee: []
created_date: '2026-12-17 05:14'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.07
parent_task_id: TASK-084.05
priority: medium
ordinal: 395000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In the offline preview (MBVK00009) the player cannot step off a raised cell or the edge of the map: movement is planar and walls and cell edges block it. In the PC game the player walks off ridges and cliffs, falls to the lower ground, and can fall out of the playable area. The maintainer reports this as part of why the preview is not playable by hand.

This task depends on the jump and vertical movement task (TASK-084.05.07), which provides the player's vertical state and landing on terrain. Context for a fresh session: the Forest tile grid with terraced cells and wall rules is vita/combat/forest.c; collision and movement are in vita/combat/combat.c; docs/vita-offline.md describes the Vita world scale (about 2.9 PC units per world unit) and the draw-only terrain height. The PC map edge, kill floor, fall damage and respawn or death rule for a fall must be measured on the pinned build (Steam build 21750826, GameAssembly SHA-256 4350A7AE...3D9E, dump v1.0.69) through live reads, serialized fields, dump.cs or native disassembly; wiki and OpenBonk are cross-checks only. A related fall-damage finding exists for Calcium on the THPS level, but that is a mod patch, not stock Forest behavior, so do not reuse its numbers without measuring. Record each rule as measured or estimated in the task notes.

Scope boundary: this task covers stepping off height differences onto lower terrain, fall damage if the stock game has it, and what happens at or beyond the map boundary. Desert and Graveyard geometry stay as the current graybox and are not in scope.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The stock rules for stepping off a ridge, fall damage, the map boundary and falling out of bounds are recorded in the task notes with the pinned-build source and marked measured or estimated.
- [ ] #2 Walking off a raised cell or ridge edge lowers the player to the terrain below instead of being blocked, covered by host fixtures written red first, including a negative case where a wall still blocks.
- [ ] #3 Fall damage, if the stock game has it, matches the measured rule and respects shield, invulnerability and the defeat transition; if the stock game has none, a fixture proves no damage.
- [ ] #4 A player who leaves the playable area follows the measured rule (death, respawn or return) and the run record saves that outcome as a defeat, not a clear.
- [ ] #5 Enemies, drops and the boss shrine keep their current placement and reachability on the generated Forest layouts, checked by a fixture that every layout seed tested remains traversable from spawn to shrine.
- [ ] #6 The harness state and teleport command keep working with height, and a refused teleport still reports why.
- [ ] #7 docs/vita-offline.md is updated, task vita:offline:desktop and task check pass, and a played check on normal controller input in patched Vita3K with an isolated profile shows stepping off a ridge and landing.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
