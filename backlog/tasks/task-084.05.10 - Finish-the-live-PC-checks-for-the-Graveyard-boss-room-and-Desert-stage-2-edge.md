---
id: TASK-084.05.10
title: Finish the live PC checks for the Graveyard boss room and Desert stage 2 edge
status: In Progress
assignee: []
created_date: '2026-12-20T02:41:00Z'
updated_date: '2026-12-21T13:39:25Z'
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
- [x] #2 The dungeon timer's start trigger and the lava's damage are read from the pinned build or reported not reachable with the cause, marked measured or estimated.
- [ ] #3 The Desert stage 2 edge is walked on at least two sides and compared with 528, and the west edge is walked on a line that is not blocked by terrain.
- [x] #4 Graveyard actor heights are measured at matched depth on the Graveyard map and compared with the actor scale table, or reported not reachable with the cause.
- [x] #5 The original DLL is unchanged or restored with its hash verified, and ps is confirmed empty afterward.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Recheck the pinned PC dungeon timer and lava paths, remeasure the existing fixed-camera Graveyard frames, document the lamp and Desert evidence with its limits, then stop the test instance and verify restoration of the original plugin. Run the repository checks and commit measurement results separately from the remote MCP workflow.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pinned Steam build 21750826 verified on the player box against the local GameAssembly SHA-256 (`4350a7ae25ba7aec35677c213fdceabbb638676bb00ab59131d7d9c37b6e3d9e`). Measurement results are in `docs/vita-offline.md`. Reproduction workflow is in `docs/development.md#anchored-contact-sheet`.

- Lamp observations were partial. Charge was about 3.0–3.3 s at roughly 0.5 s sampling. Two countdowns began at 23 and 52 s. Partial drain from 0.59 to zero in one 0.55 s sample fits the native fourfold drain rate. Full-to-zero drain, pause while occupied, and upper-bound inclusivity were not verified live. Paused further lamp probing as requested.
- Timer trigger measured in `CryptDetectStart.OnTriggerEnter` (`0x4F8CC0`). It compares the collider's game object with the player's and sets `GameManager.isDungeonTimerStarted`. Live dungeon objects included `StartTimerDetection`; a 56 s boss dungeon reported `isDungeonTimerStarted=false` immediately after entry. Lava formula measured from `Lava.Update` and `Lava.FixedUpdate`: resets after a break to rounded `1 + clamp(0.05 × maxHp, 0, maxMaxHp)`, grows by 1.15 before each 1 s damage attempt, and passes its current value to `PlayerHealth.DamagePlayerExternal` with source `Lava`. Live pre-immersion field and interval were both 1. A clean applied-HP hit was not isolated. The earlier nonfinite reflection reply is inconclusive and was not used as the damage value.
- Stage 2 collider extent 528 and world extent 633.6 were read live with the stage override enabled. The east line stalled at roughly x 469 and the tested lines did not reach the edge. The earlier stage 1 west walk at z 350 remains the only successful west walk in these measurements. Paused further walking as requested.
- Compared the matched-depth Graveyard frames in `sheet-fixed.png`. Approximate screen-height ratios versus Tony from the two sides were Zombie 1.25, Head 0.9–1.0, Skeleton 1.15–1.2, Ghoul 0.95–1.0 and SkeletonArmored 1.25–1.35. The guide records the pose limits and preview comparison. No actor tuning changed.
- The game quit and the process list showed no Megabonk process. Restored the plugin DLL, symbols and NLayer from backup and byte-compared all three. The backup and installed plugin DLL both read SHA-256 `3379a459d088ac1238e3884cd9936e9e907867cf524d8b874bd3369e9c761b4e`. Removed the temporary worktree and temporary ref after preserving its local-only evidence. Capture and restore logs are under `.tools/evidence/pc-checks-084.05.10/` and fixed-view images under `.tools/evidence/graveyard-actor-scale-084.05.10/`.

This measurement pass changed documentation and introduced no testable logic.

Pinned `task check` passed with 3,090 .NET tests and 3,582 Python tests passing, one Python skip and one expected failure. Markdownlint also passed on both edited guides after the contact-sheet workflow was added. The lamp and Desert walk criteria remain open.
<!-- SECTION:NOTES:END -->
