---
id: TASK-086.03.11
title: >-
  Run Killing Floor 1 under Wine on macOS to capture Mountain Pass reference
  poses
status: Done
assignee: []
created_date: '2026-11-29 01:21'
updated_date: '2026-11-30T09:05:00Z'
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

Context for a fresh session: the Steam install of Killing Floor 1 (app 1250, build 1074376, 6.1 GB, folder `KillingFloor`, with `appmanifest_1250.acf`) exists on the Windows GPU guest, inside the FX Steam Launcher SteamOS VM on the authoring Mac, and in a plain-Wine prefix on the authoring Mac, where the capture this task exists to enable was made. The CrossOver Steam bottle on the second Mac also holds a copied tree. The map is `Maps/KF-MountainPass.rom`; the command line that loads it is `KillingFloor.exe KF-MountainPass.rom?Game=KFMod.KFGameType -windowed` from the `System` folder, and Steam can be offline: the game's own log records `STEAMSTATS: Steam not Ready` and still plays. KF1 is a 32-bit Direct3D 9 game. Camera and screenshot control do not go through the console at all: the `KFOracleCapture` mutator places the pawn at a named pose and issues `shot`, so no keystroke is injected. The console commands `enablecheats`, `god`, `killzeds`, `ghost`, `walk` and `shot` are confirmed by hand and are documented in [Console commands in the original game](kf1-mountain-pass.md#console-commands-in-the-original-game). The FEX route in the SteamOS VM was started but is slow (Proton prefix build and shader compile on first launch) and is a longer translation chain than Wine, so it is not the path this task depends on. Docs for the existing Wine and CrossOver launch routes are in `docs/development.md` ("Launching under Wine (macOS)", "Launching under CrossOver", "Plain Wine on the authoring Mac"). Game files and exports stay under the gitignored `.tools/`; nothing extracted from the game is committed.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 KF1 is installed in a Wine or CrossOver prefix on a Mac, with the install route (copied files and manifest, or a Steam download) and any Steam-offline requirement recorded in docs/development.md
- [x] #2 KF1 launches under Wine and loads KF-MountainPass, confirmed from the game's own log
- [x] #3 A documented, repeatable command places the camera at a given pose and saves a screenshot to disk without manual pointer input, or the specific blocker is recorded
- [x] #4 At least six reference poses (spawn, a road, a building exterior, a building interior, a trader pod, the lake) are captured with their coordinates and stored under the gitignored .tools tree
- [x] #5 The same poses are rendered in the port and the layout and geometry differences (missing, misplaced or wrongly sized surfaces and props) are logged on the open fidelity tasks
- [x] #6 Where the Wine frames and the Windows guest frames can both be captured at one pose, any visible difference caused by Wine is noted so it is not mistaken for a port defect
- [x] #7 Docs are updated and task check passes
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Install files copied: Windows GPU guest -> tar over ssh to the authoring Mac (staging ~/steamapps/common/KillingFloor, 4,740 files, 6.05 GiB) -> rsync to the CrossOver Steam bottle on the second Mac under drive_c/Program Files (x86)/Steam/steamapps/common/KillingFloor, with appmanifest_1250.acf beside it. rsync exit 0, 4,740 files, 6.05 GiB logical, matching the guest. The first rsync died at 3.2 GiB when the authoring Mac slept; resuming with --partial and ssh keepalives finished it. Not yet done: launching in the bottle, and confirming Steam adopts the manifest offline.

AC2 done on the authoring Mac: plain Wine 11.18 (~/Applications/wine11) with the existing Steam bottle directory as WINEPREFIX, USER=crossover, running the staged ~/steamapps/common/KillingFloor/System/KillingFloor.exe 'KF-MountainPass.rom?Game=KFMod.KFGameType' -windowed. KillingFloor.log shows 'Bringing Level KF-MountainPass.myLevel up for play' and 'STEAMSTATS: Steam not Ready', so no Steam client is needed. Rendering is Wine's wined3d on OpenGL (the bottle has Wine's own d3d9.dll, no DXVK). Startup takes about a minute with a black screen before the splash and the map; CPU stays high. CrossOver is expired on both Macs, which does not matter here because the plain Wine build only borrows the bottle directory as a prefix.

Launching from SSH needs the GUI-session handoff: started straight from the SSH shell, Wine logs 'no driver could be loaded' and 'The explorer process failed to start' and exits. A one-shot LaunchAgent bootstrapped into gui/<uid> from a plist kept under ~/Library/Application Support/Megabonk/launchd/ (label kf1.oracle, KeepAlive false, WorkingDirectory the System folder, env WINEPREFIX/USER/LOGNAME) fixed it. Not yet done: camera and screenshot control (AC3), docs (AC1), poses (AC4).

Reconciled against the accepted capture (2026-11-30). Criteria 1, 3, 4, 5 and 7 are checked; 2 was already checked. The evidence for each: the install route and the Steam-offline requirement are in docs/development.md under "Plain Wine on the authoring Mac" (tar over ssh from the guest, `appmanifest_1250.acf` beside `common/`, no Steam client needed, and the LaunchAgent handoff `gui/<uid>` needs); the repeatable command is `task kf1:oracle-build` then `task kf1:oracle-capture`, which drives the `KFOracleCapture` mutator and injects no keystrokes; the six poses with their coordinates are `.tools/kf1/oracle/poses-final.json` with the accepted frames, log, `verified-poses.json` and the port renders in `.tools/kf1/oracle/replay-final/`; and the layout and geometry differences are written up in docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses and routed as scoped findings onto the six open fidelity tasks (086.03.02 geometry, 086.03.04 terrain layers, 086.03.05 brush textures, 086.03.06 static mesh slots, 086.03.07 surface behavior, 086.03.08 lighting and fog), with the two reachability findings also landing on 086.03.09.

This supersedes the "Not yet done" sentences in the two earlier notes: launching, camera control, screenshots, docs and poses are all done, and the plain-Wine prefix on the authoring Mac does hold the game, which the description no longer claims otherwise. The second Mac's CrossOver bottle was never launched and this task does not need it.

Criterion 6 is blocked, not unfinished: comparing a Wine frame with a Windows guest frame at the same pose needs a native guest capture, and the guest harness needs the console-session attach, which needs the guest admin password file that is currently absent from the Fedora host. Until someone runs a guest capture, no claim about Wine-vs-native fidelity here is measured; the port-versus-Wine differences logged on the fidelity tasks are the only comparison that exists. AC#3's caveat now also covers why: the port's horizontal field of view is wider than the original's at the same pose, so frame-edge absences in these pairs are not evidence on their own.

Criterion 6 closed (2026-11-30), and the note above is superseded in both of its predictions. The native capture happened: the console-session attach needed no password, because the SSH token on the GPU guest is already elevated, so a SYSTEM scheduled task ran `tscon 1 /dest:console` and a `/it` task launched the game (see TASK-086.03.12 increment 8 for the staging). The same six poses, the same `KFOracle.u`, `DesiredFOV=85` on both boxes, and the whole pose list replayed on the first attempt at 2560x1440.

What the comparison shows is one Wine artifact, uniform across all six poses: Wine's mean luma is 2.05 to 2.30 times the native guest's at every pose (`spawn` 47.5 against 20.6, `road` 75.9 against 33.3, `exterior` 70.6 against 30.9, `interior` 45.3 against 22.1, `trader` 59.4 against 25.7, `lake` 78.6 against 34.4), which is wined3d's OpenGL presentation path rather than anything in the level. Everything read off the Wine frames as brightness is inflated by that factor, so the per-pose findings stay valid for presence, placement and shape, and the lighting work now measures against `.tools/kf1/oracle/guest-native/`. The table, the aspect-ratio caveat and what it means for the port's own exposure (2.2 to 4.9 times native) are in docs/kf1-mountain-pass.md#which-reference-frame-to-compare-brightness-against.

DoD #2 is checked because this task added no new testable logic; the pose schema, log parsing and UE-to-port conversion its outputs depend on are test-covered in tests/test_kf1_oracle.py from TASK-086.03.12.
<!-- SECTION:NOTES:END -->
