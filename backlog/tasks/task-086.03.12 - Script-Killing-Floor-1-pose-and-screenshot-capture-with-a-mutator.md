---
id: TASK-086.03.12
title: Script Killing Floor 1 pose and screenshot capture with a mutator
status: To Do
assignee: []
created_date: '2026-11-29 04:21'
labels:
  - level
  - kf1
dependencies:
  - TASK-086.03.11
references:
  - docs/kf1-mountain-pass.md#console-commands-in-the-original-game
  - docs/development.md#plain-wine-on-the-authoring-mac
  - TASK-086.03.10
  - TASK-086.03.11
parent_task_id: TASK-086.03
priority: medium
ordinal: 317000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Reference shots of the original Killing Floor 1 Mountain Pass are taken by hand today: stand at a spot, hide the HUD, run `showdebug`, press F9, run `showdebug` again, press F9. The stock console cannot set a pose from numbers, so a shot cannot be repeated exactly, an empty-map frame depends on running `killzeds` before the next spawn, and driving the console from outside means injecting keystrokes that go to whichever app is frontmost. This task replaces that with a small UnrealScript mutator that sets the player's pose from coordinates, hides the HUD, takes the screenshot and logs the pose, so a list of poses can be replayed exactly and compared against the port.

Context for a fresh session: the game is run from its Steam install on the Windows GPU guest (Killing Floor SDK, Steam app 1260, is installed there and provides `System/UCC.exe` and the `Classes` source folders) and under plain Wine on the authoring Mac; both routes are written up in `docs/development.md` under Killing Floor 1 oracle, and the console commands confirmed in the running game (`enablecheats`, `god`, `killzeds`, `ghost`, `walk`, `teleport` aimed at a spot, `shot`, `showdebug`, `set HUD bHideHUD True`, F9 bound to `shot`) are in `docs/kf1-mountain-pass.md`. `showdebug` prints `Location: x,y,z Rotation pitch,yaw,roll`, the controller's `viewpitch N` and `EyeHeight 44.00`, in Unreal units at 65,536 rotation units per turn. `shot` writes `ScreenShots/ShotNNNNN.bmp` at the window size. `UCC.exe` splits its own path at spaces, so run it through a junction without spaces. The game is Unreal Engine 2 (package version 128/29, build 3339) and the SDK's `UCC.exe` must produce a package that this build loads. Nothing extracted from the game or compiled from its source is committed; outputs stay under the gitignored `.tools/`. Open question to settle first: whether a mutator can also keep wave spawning off (read `KFGameType` and the zombie volume classes in the SDK's `Classes` folders), since no console command that stops spawns has been found.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A mutator package compiles with the SDK's UCC on the Windows guest and loads in the game on both the Windows guest and the authoring Mac's Wine route, confirmed from the game's own log
- [ ] #2 A single console or startup action places the player at a given location, yaw and view pitch, and the pose reported by `showdebug` matches the requested one within one Unreal unit and one rotation unit
- [ ] #3 A list of poses is replayed with no keystroke injection: each pose produces one clean screenshot (no HUD, no console) and one log line holding the pose and the screenshot name
- [ ] #4 Whether the mutator can keep the map free of enemies is recorded: either it does, with the evidence, or the specific blocker is written down
- [ ] #5 The six reference poses (spawn, a road, a building exterior, a building interior, a trader pod, the lake) are stored as a pose list and replayed to produce the oracle frames under the gitignored .tools tree
- [ ] #6 A conversion from the logged Unreal pose to the port's coordinates is checked against `world_point` in scripts/level_geometry.py and the port is rendered at the same poses for comparison
- [ ] #7 Docs are updated, including the mutator's build and run commands, and task check passes
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
