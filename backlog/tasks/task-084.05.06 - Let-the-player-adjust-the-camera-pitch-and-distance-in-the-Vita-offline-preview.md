---
id: TASK-084.05.06
title: >-
  Let the player adjust the camera pitch and distance in the Vita offline
  preview
status: Done
assignee: []
created_date: '2026-12-17 05:14'
updated_date: '2026-12-17 06:31'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
parent_task_id: TASK-084.05
priority: high
ordinal: 393000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview (MBVK00009) draws the PC third-person camera, but only yaw is adjustable (L and R turn the view during a run). Pitch is fixed at 20 degrees and nothing else can be changed, so a manual playtest cannot frame ridges, enemies above or below the player, or the boss at distance. The maintainer cannot finish a manual playtest until the camera has basic platformer-style controls.

Context for a fresh session: the camera model, its PC measurements and the fixed-pitch difference are in docs/vita-offline.md under Camera (PC reference, Vita camera, Differences from the PC). Code is vita/combat/camera.c with fixtures in vita/combat/test_camera.c and tests/test_vita_camera.py; the view-level yaw lives in CombatView and is applied to move and aim input in main.c. On the PC, pitch is mouse-controlled, clamped to -40 to 75 degrees, and starts at 0. The right stick currently aims the weapon in the preview, so the control mapping for pitch needs a maintainer decision before implementation (aim and look may need to share the stick, or look may move to another input). In Vita3K the keyboard maps aim to I J K L, L1 and R1 to Q and E.

Decision to record first: which Vita inputs adjust pitch (and distance, if included), and whether aim keeps the right stick. Camera input must not change movement, hitboxes, ranges or spawning, matching how yaw works today. Presentation-only actor sizes in vita/combat/actor_scale.c stay independent of the camera.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The maintainer's decision on which inputs control pitch, and what happens to right-stick aim, is recorded in the task notes before implementation starts.
- [x] #2 During a run the player can raise and lower the camera pitch within the PC clamp of -40 to 75 degrees; the player stays at the screen center for every pitch tested.
- [x] #3 Camera adjustments never change movement speed or direction semantics, aiming, hitboxes, ranges or spawning, covered by a host fixture comparing a run with and without camera input.
- [x] #4 Pitch resets to the documented start value when a run starts, and a harness teleport or load does not leave a stale pitch.
- [x] #5 The HUD or character screen controls text names the new camera inputs.
- [x] #6 Host fixtures cover pitch limits, reset on run start and the projection at several pitches, written red first, and task vita:offline:desktop passes.
- [x] #7 docs/vita-offline.md Camera section is updated, including the removal of the fixed-pitch difference, and a played check on normal controller input in patched Vita3K with an isolated profile shows the view tilt and the player staying centered.
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Maintainer decision (partial, recorded before implementation): the right stick becomes the look stick (Y tilts pitch, X turns yaw in addition to L/R), so it no longer aims the weapon. Pitch only: camera distance stays the PC formula. Rationale: on the PC only the sniper has opt-in manual aim; other weapons auto aim and fire. Still open: what supplies the aim vector for weapons that read it (Tony's hitscan cone and the sword swing both fire along game->aim).

Maintainer decision (complete): aim follows the last nonzero left-stick move direction in world space, held when idle. This is a view-layer change in main.c; combat.c is untouched. Nearest-enemy auto aim is split into a follow-up task.

Implemented in commit 98c5da3 on feat/vita-camera-pitch. Start pitch stays 20 (the game's teleport angle); the view stores an offset so a zeroed view starts there. Stick tilt is 90 deg/s, stick yaw adds to L/R at 120 deg/s, clamped to -40..75. Aim follows the last move direction; nearest-enemy auto aim is TASK-084.05.09. Measured: host fixtures (camera tilt limits and centering, desktop tilt limits and head at center for pitches -40 to 75, run-start reset, aim follows move, run with and without tilt identical in player, aim, enemies, spawner), harness teleport resets pitch; the boss graybox box has no more positions behind the near plane at pitch -40 (182 of 2376) or 75 (0) than at the existing 20 (350). Vita3K (patched, isolated profile, dev build, real controller-socket stick input): title shows Right stick: Look, tilt reaches both limits with the player centered, returning to the start pitch matches the fresh frame (no yaw leak). Evidence under .tools/evidence/camera-pitch.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The right stick is the look stick in the Vita offline preview: Y tilts the view within the PC clamp of -40 to 75 degrees from a start pitch of 20, X turns it in addition to L/R. Pitch is a view-only offset, reset on run start and on a harness teleport. Camera input never reaches the simulation, covered by host fixtures including a run with and without tilt. Verified with host fixtures, task check and a played check in patched Vita3K. Aim follows the last move direction; nearest-enemy auto aim shipped in the follow-up task.
<!-- SECTION:FINAL_SUMMARY:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
