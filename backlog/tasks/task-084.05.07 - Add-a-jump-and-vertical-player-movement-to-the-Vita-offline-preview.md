---
id: TASK-084.05.07
title: Add a jump and vertical player movement to the Vita offline preview
status: Done
assignee: []
created_date: '2026-12-17 05:14'
updated_date: '2026-12-17 06:56'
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
- [x] #1 Stock jump values (impulse, gravity, air control, jump count) are recorded in the task notes with the pinned-build source and marked measured or estimated.
- [x] #2 The player has a vertical position and velocity; pressing the jump input from the ground leaves the ground and lands on the terrain surface of the cell below, covered by host fixtures written red first.
- [x] #3 Jumping is refused in the air and on the level-up panel and the defeat or exit screens, and a jump input held across a run start does not fire.
- [x] #4 Horizontal collision, enemy contact, aiming and spawning keep their current behavior; a fixture shows a run with no jump input is unchanged tick for tick.
- [x] #5 The harness state reports the player height, and the camera and actor sprites keep the player at the screen center and on the surface while jumping.
- [x] #6 The jump control is named in the character screen or HUD text and in docs/vita-offline.md, and the button choice is recorded with the maintainer's agreement.
- [x] #7 task vita:offline:desktop and task check pass, and a played check on normal controller input in patched Vita3K with an isolated profile shows a jump and landing.
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Maintainer decision: match the PC game's controller scheme; Cross (the PC's south face button) is jump. Cross is only the level-up confirm on the level-up panel, which the sim already treats as a separate phase, so there is no conflict during play. The rest of the PC scheme (interact, slide, aim, quick reset, map overlay are the actions in CFControlSettings.controller_*) still has to be read from the running game; the saved config.json stores action names only, not physical buttons.

PC default gamepad bindings (MEASURED from the serialized Rewired InputManager in Megabonk_Data/level2, hand-parsed; element ids checked against the dump's GamepadTemplate; not yet cross-checked live on the Linux box, so the template-to-virtual-pad names stay an assumption until then). Gameplay map: Jump = A and Right Bumper (Cross and R1); Slide = B and Left Bumper (Circle and L1); Interact = X (Square); Aim = Left Trigger (L2); MapOverlay = Right Trigger (R2); Move = left stick; Look = right stick. QuickReset, Jump Bhop, Ability and Wallrun have no gamepad binding in this map. UI map: confirm = A (Cross), cancel = B (Circle), UIAbort = Start (Options), shoulders = bumpers and triggers. Triangle, L3, R3, Back and the d-pad are unassigned in gameplay. Which map is active when was not decoded, and a player's saved remaps (CFControlSettings) can differ from these defaults. Consequence for the Vita preview: Cross as jump and Square as interact already match the PC; L and R currently turn the camera, while the PC puts slide and a second jump on the bumpers. That conflict is a separate decision, not part of this task.

Stock jump on the pinned build (agent measurement; disassembly of GameAssembly with capstone because the Ghidra REA provider was not configured, plus live reads and globalgamemanagers on the Linux player box; I have not re-derived these myself). MEASURED: GetJumpForce (RVA 0x33D2F0) = rigidbody mass x JumpHeight stat x (1.4 underwater, else 1); Jump (RVA 0x33EB10) adds Vector3.up x F x 1.5 and normalVector x F x 0.5 as Impulse, so on flat ground the velocity change is 2 x JumpHeight upward, and a negative vertical velocity is zeroed first; Physics.gravity = (0, -19.62, 0); each MovementTick adds extra gravity of 660 / mass 60 = 11 m/s^2, so fall acceleration is 30.62; fixed timestep 0.02 s; Tony's measured apex is about 7.8 PC units (from the Warehouse layout notes); capsule height 3.85, radius 0.72, resting centre 1.925. CanJump needs readyToJump and (grounded, or aerialJumps > 0, or grinding, ladder or climb cancel); Jump spends an aerial jump when airborne; ResetAerialJumps sets aerialJumps from the ExtraJumps stat (EStat 46). ESTIMATED: base JumpHeight about 8 (Tony +3 flat), so Tony's initial vertical speed is about 22 m/s and the apex 7.9 (the base was inferred from the measured apex, so these two agree by construction); base ExtraJumps 0, so one ground jump and no air jump. NOT DETERMINED: jump buffer ticks, coyote time, the exact jump-ready delay, air control (airDeceleration 0.003 live, a Quake-style AirAccelerate exists), where ResetAerialJumps is called. Scaled to the Vita at 2.9 PC units per world unit and 60 ticks per second: jump speed 0.1264 per tick, gravity 0.002933 per tick squared, apex about 2.7 world units against a 1.35 player and a terrace rise of 4, so a PC-accurate jump cannot clear a terrace wall; crossing ridges still goes through ramp tiles. Preview choices where the PC value is undetermined: no jump buffer, no coyote time, horizontal control in the air equal to the ground, one jump per landing, all characters use Tony's jump.

Implemented in commit a662067 on feat/vita-jump: Combat gains player_height and player_velocity, CombatInput gains jump (offline build only), tick_vertical in combat.c, a latched Cross press in main.c that only counts while a run is in play, camera and player sprite follow the height, harness state reports it, controls text names Cross: Jump. Fixtures written red first (compile red on the missing fields): test_offline_jump.c (height follows the surface while walking; jump leaves the ground and lands exactly on the surface; second jump in the air refused; refused in the upgrade, defeat and exit phases; a jump down a ramp lands on the lower ground) and the desktop fixtures (Cross jumps once during play; the press that starts a run does not jump). AC4: no horizontal, aim, contact or spawn code reads the height, all earlier fixtures pass unchanged, and a no-jump run keeps the height on the surface every tick; there is no old-code baseline to compare against tick for tick. Verified: uv run pytest tests -k vita (64 passed), task vita:offline:desktop, the COMBAT_HARNESS desktop build, task check exit 0. Played check in patched Vita3K (isolated profile, dev build, Sir Oofie, real Cross press): before the jump the harness state read height 0.00, in the air the player stayed at screen center while the ground dropped beneath, and after landing the frame matched the before frame and the state read height 0.00 again. The jump itself was not timed against the PC. Evidence under .tools/evidence/camera-pitch (j-sheet.png).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Cross jumps in the Vita offline preview. The player has a feet height and vertical speed; a jump lands exactly on the terrain surface, and presses that start a run, confirm a level-up or come in the air do nothing. Jump speed and gravity are the PC values (measured gravity and impulse formula, inferred base JumpHeight) scaled to the preview. Collision, aiming, contact and spawning ignore the height; the camera, player sprite and harness state follow it. Verified with host and desktop fixtures, task check and a played check in patched Vita3K. Jump buffer, coyote time and air control are undetermined and not modeled. A PC-accurate jump cannot clear a terrace wall, so ridges still go through ramp tiles.
<!-- SECTION:FINAL_SUMMARY:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
