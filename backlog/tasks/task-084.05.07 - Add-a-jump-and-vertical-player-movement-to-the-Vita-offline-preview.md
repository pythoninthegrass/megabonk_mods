---
id: TASK-084.05.07
title: Add a jump and vertical player movement to the Vita offline preview
status: To Do
assignee: []
created_date: '2026-12-17 05:14'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
parent_task_id: TASK-084.05
priority: high
ordinal: 394000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview (MBVK00009) simulates the player on a plane: the player position is [x, z], terrain height only affects drawing, and there is no jump. The PC game is a platformer-style survivor with a jump, so ridges and raised cells in the Forest grid cannot be crossed or approached the way the PC plays, and the maintainer cannot finish a manual playtest.

Context for a fresh session: movement and collision are in vita/combat/combat.c and the Forest tile grid with terraced cells and walls in vita/combat/forest.c (forest_surface gives the draw height). The harness state reports player.position as [x, z] with no height. Presentation-only actor sizes (actor_scale.c) and the camera (camera.c) must keep working with a player that has a height. Stock jump behavior must be measured on the pinned build (Steam build 21750826, GameAssembly SHA-256 4350A7AE...3D9E, dump v1.0.69) through live reads, serialized fields, dump.cs or native disassembly at resolved RVAs; wiki and OpenBonk are cross-checks only. Measure at least: jump button and impulse, gravity, any multi-jump or jump-count upgrade, air control, and how the first jump relates to the player's stats. Record each value as measured or estimated in the task notes. The Vita unit scale (about 2.9 PC units per world unit) is documented in docs/vita-offline.md.

Scope boundary: this task adds the vertical state, jump and landing on the current terrain. Leaving the map edge or cliffs is a separate task that depends on this one. Jump-affecting items and tomes are out of scope unless the measurement shows the base jump needs them.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Stock jump values (impulse, gravity, air control, jump count) are recorded in the task notes with the pinned-build source and marked measured or estimated.
- [ ] #2 The player has a vertical position and velocity; pressing the jump input from the ground leaves the ground and lands on the terrain surface of the cell below, covered by host fixtures written red first.
- [ ] #3 Jumping is refused in the air and on the level-up panel and the defeat or exit screens, and a jump input held across a run start does not fire.
- [ ] #4 Horizontal collision, enemy contact, aiming and spawning keep their current behavior; a fixture shows a run with no jump input is unchanged tick for tick.
- [ ] #5 The harness state reports the player height, and the camera and actor sprites keep the player at the screen center and on the surface while jumping.
- [ ] #6 The jump control is named in the character screen or HUD text and in docs/vita-offline.md, and the button choice is recorded with the maintainer's agreement.
- [ ] #7 task vita:offline:desktop and task check pass, and a played check on normal controller input in patched Vita3K with an isolated profile shows a jump and landing.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
