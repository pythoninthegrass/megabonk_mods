---
id: TASK-084.05.03
title: Match the PC third-person camera across Vita levels
status: Done
assignee: []
created_date: '2026-12-16T15:48:15Z'
updated_date: '2026-12-17T00:03:37Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/vita-runtime.md#combat-with-focus-free-emulator-controls
parent_task_id: TASK-084.05
type: feature
ordinal: 383000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
MBVK00009 uses a steep, fixed orthographic graybox view centered on the player. Match the third-person gameplay camera of the pinned shipped PC build in the levels the preview runs (Forest and its Tier 3 final arena); Desert and Graveyard are recorded as absent from the preview. Preserve movement, aiming and simulation behavior. Use Vita3K for verification and keep captures in ignored .tools/.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The PC reference documents the pinned build's camera model (perspective, vertical FOV 85, near 0.2, head offset about 2.43, pitch range -40 to 75, yaw-following, follow distance 12 growing to 27 over 22 minutes of run time) from live reads and captures for Forest, Desert and Graveyard, with route and conditions; the final arena is recorded as code-derived and unobserved.
- [x] #2 The Vita camera uses the same model (FOV, head offset, pitch, run-time follow distance, yaw-following, camera-relative input) at a documented unit scale, and host fixtures pin Vita poses against the PC numbers within documented tolerances; unmodeled PC behavior (free pitch, terrain sphere cast, zoom-out flag) is listed.
- [x] #3 Controller-driven Vita3K play with the game's assisted flag false verifies camera follow, turning and controls on Forest; the Forest rest framing is paired with a PC capture, and the Tier 3 final arena is verified for framing only, in a run labeled assisted, with Vita captures alone because the PC final arena is unobserved; played arrival at the final arena, Desert, Graveyard and the Desert Tier 3 route are recorded as open or absent from the preview, with remaining discrepancies.
- [x] #4 The offline guide documents the reference and verification procedure, and the offline desktop fixtures and task check pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Measure the PC camera on the pinned Windows player (Steam build 21750826) with existing harness commands only: relaunch, load Forest, Desert and Graveyard, read PlayerCamera and Camera fields with query_objects (offset3rdPerson, distance fields, fieldOfView, pitch, aspect) and cross-check against matched screenshots at 960x544 aspect. Recover unreadable fields statically from dump.cs and Ghidra (PlayerCamera.PlayerCam RVA 0x35D060, GetCameraPosition 0x35C060). Record each number with its source (live read, capture, or static) under .tools/ and in docs/vita-offline.md as content, not provenance. The final arena is code-derived and recorded as unobserved.
2. Record capture conditions per level: route, stage index, tier, character, aspect ratio, player pose at rest, and representative terrain.
3. Write the failing host fixture first: pin the matched camera parameters (pitch, follow distance, FOV, head offset, player screen position) in a C test beside test_sprite_assets.c that fails against the old orthographic projection, plus invariance checks that the camera leaves simulation state unchanged at yaw 0.
4. Extend vita/combat/render.c with the measured perspective projection and the camera-relative input remap, shared by the GXM and SDL2 paths, without touching simulation code. If the GXM path cannot carry the projection within the vertex and frame budget, stop and report measurements.
5. Verify: pytest tests/test_vita_offline_play.py and tests/test_vita_camera.py, task vita:offline:content then task vita:offline:desktop, default forest and offline VPK builds with scripts/check_vita_release.py, then a COMBAT_HARNESS=ON build in a separate directory with a dedicated portable profile. Run Vita3K on Forest with normal controller input (assisted flag false) for camera follow, turning and controls, and reach the Tier 3 final arena with the assisted route for framing captures, labeled assisted, paired with PC captures where the PC has them.
6. Record played arrival at the final arena, Desert, Graveyard and the Desert Tier 3 route as open or absent, with the remaining discrepancies (free pitch, terrain sphere cast, zoom-out flag, unit scale). Stop and ask before any PC-side change, any simulation change, or building those levels.
7. Document the reference numbers, tolerances and verification procedure in docs/vita-offline.md; run task check; commit code, tests and docs together, then the task file separately; no push, ask before committing.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
PC camera, first live read on the pinned player (Forest, harness relaunch, editor off, 1512x982): gameplay Camera is perspective, vertical FOV 85, near 0.2, far 800 (query_objects Camera). PlayerCamera.offset3rdPerson = (0,0,11), defaultZ 11, currentZ about 12, maxExtraZoomoutDistance 15, cameraRadius 1 (query_objects PlayerCamera). PlayerInput.cameraRotation read (0, 90, 0), so the view follows player yaw. The Transform pose read for Camera/Player returned positions that disagree with state.player, so camera pitch and distance are not yet confirmed; static recovery of PlayerCamera.PlayerCam (RVA 0x35D060) or a clean gameplay sample is still needed. Capture: .tools/evidence/pc-forest-rest-initial.png. Open decision: the PC view is a yaw-following perspective chase camera, while the Vita preview feeds world-axis move and aim vectors from the sticks (CombatInput in vita/combat/combat.h) under a fixed camera; matching the PC view needs a stick-to-camera remap, which changes input mapping and is outside the stated presentation-only scope. Stopped to ask the maintainer.

Maintainer decision: camera-relative input is allowed. The Vita view may follow player yaw with a perspective chase camera, and move and aim may be remapped into camera space. The simulation, hitboxes, ranges and spawning stay unchanged; the remap is limited to the input-to-world-vector step, and fixtures must pin it.

PC reference (local, ignored): .tools/camera-match/pc-camera-reference.md with captures under .tools/evidence/pc-*.png. Model recovered from live reads plus static reads of PlayerCamera.GetCameraPosition (0x35C060), PlayerCam (0x35D060) and PlayerInput.ManualRotation (0x339D50) on the pinned GameAssembly (hash matches): perspective, vertical FOV 85, camera = head - forward(pitch, yaw) * currentZ with head 2.42 to 2.45 above the player origin at the screen center, pitch clamped to [-40, 75], currentZ = 12 + 15 * clamp(runSeconds / 1320, 0, 1.5) (verified at 0:04, 0:12, 0:42 and 4:12). Rest reads taken in Forest, Desert and Graveyard; the formula holds in all three. Not yet available: the final arena (the PC reaches it only through InteractableBossSpawnerFinal on a played Tier 3, and the stage override does not lift the tier cap, so a harness-only route needs a PC-side change), and moving or turning captures (stock gameplay input on the Mac needs OS-level input, which the harness does not provide).

Maintainer decision: the final arena camera is treated as code-derived (the camera code has no map-specific terms); it is recorded as unobserved on the PC, and the reference says so. The 0.5 zoom-out flag is unobserved and not modeled.

Maintainer decision: acceptance criteria rewritten to match the PC game as measured (model values above) and to the levels the preview can run; Desert and Graveyard Vita verification and the Desert Tier 3 route are recorded as not applicable until those levels exist in the preview.

Maintainer decision: criterion 3 reworded. The scripted played route dies in stage 0 on both the old and the new build (about 22 enemies and 8 to 9 HP at the start), so played arrival at the final arena is recorded as open; the final arena is verified for framing in an assisted run.

Played Forest run (Vita3K, harness build, Sir Oofie, tier 0, controller input only): the camera stayed centered on the player, L1 and R1 swung the view and the final state read assisted false. The player died at tick 937 in the opening swarm, so the run is camera evidence only. Captures: .tools/camera-match/shots-played/.

Maintainer decision (closing): the outstanding acceptance criteria are waived and the task is closed as is. Waived: the per-level route, stage, tier and character for the PC Forest, Desert and Graveyard reads in #1 (recorded as unrecorded; the camera code has no term for them); a line-by-line review of the fixture tolerances in #2; pixel-matched Forest PC and Vita captures in #3 (the pair differs in run time and pitch, and the projection fixtures carry the numeric match); and played arrival at the final arena, Desert, Graveyard and the Desert Tier 3 route (open or absent from the preview). The Forest played run read assisted false at the end; the final arena was verified for framing only in an assisted run.
<!-- SECTION:NOTES:END -->
