---
id: TASK-086.03.11
title: >-
  Run Killing Floor 1 under Wine on macOS to capture Mountain Pass reference
  poses
status: To Do
assignee: []
created_date: '2026-11-29 01:21'
labels:
  - level
  - kf1
dependencies: []
references:
  - docs/kf1-mountain-pass.md
  - docs/development.md#killing-floor-1-oracle
  - TASK-086.03.10
parent_task_id: TASK-086.03
priority: medium
ordinal: 316000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Map fidelity (geometry, placement, what exists where) matters more here than exact gamma, fog or alpha-test behavior, so the original game running under the same Wine/CrossOver setup the repo already uses for Megabonk is good enough to capture reference views and compare layout with the port. The Windows GPU guest remains the reference for exact color and lighting; this task is about a Mac-local route that is easy to drive and script.

Context for a fresh session: the Steam install of Killing Floor 1 (app 1250, build 1074376, 6.1 GB, folder `KillingFloor`, with `appmanifest_1250.acf`) exists on the Windows GPU guest and inside the FX Steam Launcher SteamOS VM on the authoring Mac. It is not installed in the CrossOver Steam bottle on the second Mac or in the plain-Wine prefix on the authoring Mac. The map is `Maps/KF-MountainPass.rom`; the command line that loads it is `KillingFloor.exe KF-MountainPass.rom?Game=KFMod.KFGameType -windowed` from the `System` folder, and Steam can be offline. KF1 is a 32-bit Direct3D 9 game. The UE2 console key is `Tilde` and the in-game `shot` command is the intended screenshot path; the console commands that move the camera are not yet verified. The FEX route in the SteamOS VM was started but is slow (Proton prefix build and shader compile on first launch) and is a longer translation chain than Wine, so it is not the path this task depends on. Docs for the existing Wine and CrossOver launch routes are in `docs/development.md` ("Launching under Wine (macOS)", "Launching under CrossOver"). Game files and exports stay under the gitignored `.tools/`; nothing extracted from the game is committed.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 KF1 is installed in a Wine or CrossOver prefix on a Mac, with the install route (copied files and manifest, or a Steam download) and any Steam-offline requirement recorded in docs/development.md
- [ ] #2 KF1 launches under Wine and loads KF-MountainPass, confirmed from the game's own log
- [ ] #3 A documented, repeatable command places the camera at a given pose and saves a screenshot to disk without manual pointer input, or the specific blocker is recorded
- [ ] #4 At least six reference poses (spawn, a road, a building exterior, a building interior, a trader pod, the lake) are captured with their coordinates and stored under the gitignored .tools tree
- [ ] #5 The same poses are rendered in the port and the layout and geometry differences (missing, misplaced or wrongly sized surfaces and props) are logged on the open fidelity tasks
- [ ] #6 Where the Wine frames and the Windows guest frames can both be captured at one pose, any visible difference caused by Wine is noted so it is not mistaken for a port defect
- [ ] #7 Docs are updated and task check passes
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
