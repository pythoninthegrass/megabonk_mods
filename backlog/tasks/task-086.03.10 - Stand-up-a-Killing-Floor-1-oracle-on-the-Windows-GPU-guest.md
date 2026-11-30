---
id: TASK-086.03.10
title: Stand up a Killing Floor 1 oracle on the Windows GPU guest
status: Done
assignee: []
created_date: '2026-11-28T06:34:00Z'
updated_date: '2026-11-30T08:17:00Z'
labels:
  - level
  - kf1
dependencies: []
references:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: high
ordinal: 315000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Fidelity work on the Mountain Pass port has no ground truth for how KF1 renders; reference frames come from the KF2 footage. Run the original KF1 on real Windows with a real GPU and capture screenshots at fixed poses to compare against the port. Use the GPU-passthrough Windows 11 guest, not Wine: gamma, fog and alpha-test behavior are what the port keeps getting wrong, and a translation layer would add its own differences. Findings so far: KF1 is not installed in the CrossOver Steam bottle on the second Mac; the guest's Steam install (app 1250) is the route used, and the same files staged on the authoring Mac run under plain Wine there. The Linux box that exports assets has the copied game files (Textures, Maps, StaticMeshes, System) but no Architecture_T or Architecture_T2 package; the guest was not readable because SSH from the authoring Mac fails host-key verification (copy the already-verified known_hosts line from a box that trusts it instead of accepting the key blindly). Steam allows one game session per account, so installing through Steam can disconnect another box; copying the files from the asset box avoids a login, and KF1 does launch with Steam offline. Camera placement and screenshots do not go through the console: the `KFOracleCapture` mutator from TASK-086.03.12 places the pawn and issues `shot`, so nothing is typed into the game; the console commands it replaces (`ghost`, `shot`, `showdebug`) are since confirmed by hand. Looking Glass is not needed. First step, no oracle needed: read the map package's import table to name the package files that supply Architecture_T.Rooftops.concreteroof and Architecture_T2.Plaster.Stucco_1480_colored (674 brush faces still untextured).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The map package import table names the package files that supply the Architecture_T and Architecture_T2 textures, recorded in docs/kf1-mountain-pass.md
- [x] #2 The authoring Mac can SSH to the Windows GPU guest without accepting an unverified host key
- [x] #3 KF1 launches on the guest and loads KF-MountainPass, with the install route (Steam or copied files) and any Steam-offline requirement recorded
- [x] #4 A documented, repeatable way places the camera at a given pose and saves a screenshot, or Looking Glass is recorded as the fallback with the reason
- [x] #5 At least six reference poses (spawn, a road, a building exterior, a building interior, a trader pod, the lake) are captured and stored under the gitignored .tools tree with their coordinates
- [x] #6 The reference poses are compared with the port at the same poses and the differences are logged on the open fidelity tasks
- [x] #7 Architecture_T.utx and Architecture_T2.utx are copied from the guest into .tools/kf1/game/Textures and the two missing textures are exported with umodel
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
1. AC1: locate KF-MountainPass package on the asset box, read its import table (umodel or a small UE2 header parser, tests first), name the .utx files for Architecture_T and Architecture_T2, record in docs/kf1-mountain-pass.md.
2. AC2: copy the verified known_hosts line for the GPU guest from a trusting box; verify against the guest's real key fingerprint; confirm ssh works without accepting a new key.
3. AC3: scp KF1 files from the asset box to the guest (no Steam login), launch via schtasks /IT, check KF-MountainPass loads with Steam offline; record install route and offline requirement.
4. AC4: test UE2 console commands (ghost, setlocation, shot) for a repeatable pose + screenshot; otherwise record Looking Glass as fallback with the reason.
5. AC5: capture six poses (spawn, road, building exterior, building interior, trader pod, lake) with coordinates under .tools/kf1/oracle/.
6. AC6: render the port at the same poses via megabonk MCP teleport/screenshot, log differences on the open fidelity tasks.
7. DoD: docs updated, task check passes, conventional commit without attribution.
Risks: Architecture_T* packages may not be reachable anywhere (scope question for Lance); the guest game launch may conflict with Steam sessions.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
AC1 done: import table parsed (map is tag 0x9E2A83C2, version 128/29, 332 imports). Architecture_T and Architecture_T2 are top-level packages; files needed are Architecture_T.utx and Architecture_T2.utx, absent from the mf box (13 .utx there). The asset box is mf, reachable over tailscale only (LAN has no route from the authoring Mac). Next: AC2 SSH to the GPU guest.

AC2 done: SSH to the guest's tailnet address (recorded under "Windows 11 VM on fedora" in `CLAUDE.local.md`) works from the authoring Mac in BatchMode; the stored ED25519, RSA and ECDSA fingerprints match mini's known_hosts and the guest's own ssh_host_*_key.pub.

Finding: the guest already has Steam KF1 (app 1250, build 1074376) at C:/Program Files (x86)/Steam/steamapps/common/KillingFloor, with Maps/KF-MountainPass.rom identical (sha256 d1cdbf58...) and Architecture_T.utx (3.76 MB), Architecture_T2.utx (1.75 MB), Architecture_T3.utx (44 MB). No file copy from mf is needed for the install route, and the missing textures can be pulled from here. Steam is running on the guest; the console session is Disconnected (needs a session for a GUI launch). Launching KF1 may start a Steam play session and disconnect another box; waiting on Lance.

Scope: Lance approved adding the texture pull and export (AC #7) to this task, approved launching KF1 on the guest despite the Steam session risk, and said to try schtasks /IT for the GUI session.

AC7 done: Architecture_T.utx and Architecture_T2.utx copied from the guest to .tools/kf1/game/Textures (and to mf); umodel on mf exported out/Architecture_T/Rooftops/concreteroof.tga and out/Architecture_T2/Plaster/Stucco_1480_colored.tga, pulled to .tools/kf1/out. The converter and pack are not rebuilt yet. umodel-kf1.sh writes out/ as root on mf; chmod through a docker run before rsync.

AC3 in progress: schtasks /IT task kf1oracle runs `C:/Users/<user>/kf1-launch.bat` (KillingFloor.exe KF-MountainPass.rom?Game=KFMod.KFGameType -windowed) and the process starts and stays up (PID 5864), but it idles at 85 MB, 0% GPU, KillingFloor.log empty, so it is stalled before the map loads. The console session is Disconnected, so a GDI screenshot task returns a blank white 2560x1440; the stall cause is unseen. Looking Glass host runs on the guest; no looking-glass-client is running on fedora.

AC3 done. Root cause of the earlier stall: the console session was Disconnected, so UD3D9RenderDevice::Init found 'No Direct3D adapters found' and the game sat on a fatal-error dialog. Fix: reattach session 1 to the console with a SYSTEM scheduled task running 'tscon 1 /dest:console' (query user then shows console / Active). After that KillingFloor.exe (task kf1oracle -> `C:/Users/<user>/kf1-launch.bat`: KillingFloor.exe KF-MountainPass.rom?Game=KFMod.KFGameType -windowed) reached 656 MB / 33% GPU and KillingFloor.log shows 'Bringing Level KF-MountainPass.myLevel up for play'. Install route: the existing Steam install (app 1250), no copied files. Steam offline: the Steam client status bar read NO CONNECTION during the launch and the game still loaded, so no Steam login or online session is needed; no other box was disconnected. Remaining stale state to remember: tasks kf1oracle and the scratch scripts shot.ps1/kf1-launch.bat live in the guest user profile.

AC4, AC5 and AC6 closed (2026-11-30), natively on this guest, which is what the task asked for.

AC4: the repeatable mechanism is the `KFOracleCapture` mutator from TASK-086.03.12, not the console and not Looking Glass. Staging `KFOracle.u`, `KFOracle.ini` and generated run INIs into a scratch folder and launching the game from a `/it` scheduled task replays a pose list with zero keystroke injection, and the mutator writes the BMP and the pose row itself. The console-session attach needs no credential: the SSH token is already elevated, so `schtasks /create /ru SYSTEM` for `tscon` and `/ru <domain>\<user> /it` for the game both register without a password. Procedure in docs/development.md#windows-gpu-guest.

AC5: all six poses, first attempt, `KFOracleCapture loaded; poses=6` through `KFOracleCapture done` in the game's own log, six `POSE` rows whose `act` equals `req`, and six 2560x1440 BMPs pulled to `.tools/kf1/oracle/guest-native/` (`bmp/`, `png/` named by pose id, `pairs/<id>-wine-vs-guest.jpg` composites, `KFOracleCapture.log`, `verified-poses.json` carrying the requested and read-back coordinates with the port transform). Frames are real, not the blank white capture a disconnected session gives: zero white pixels per frame and per-channel stdev of 20 to 52. The sixth pose keeps the id `lake` while framing the `GUP-ViewpointPlatform` boardwalk, because KF1 Mountain Pass has no lake; docs/kf1-mountain-pass.md records that substitution rather than quietly renaming an agreed criterion.

AC6: the same-pose comparison against the port is docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses, and the per-pose defects are routed as scoped findings onto 086.03.02 (geometry), 086.03.04 (terrain layers), 086.03.05 (brush textures), 086.03.06 (static mesh slots), 086.03.07 (surface behavior), 086.03.08 (lighting and fog) and 086.03.09 (reachability). The port-vs-KF1 read was taken from the Wine frames; the native frames now fix the one thing Wine cannot answer, exposure. At identical poses and `DesiredFOV=85` on both boxes, Wine reads 2.05 to 2.30 times the native mean luma and the port reads 2.2 to 4.9 times it, so the lighting target is materially darker than the Wine frames suggested. Table and caveats in docs/kf1-mountain-pass.md#which-reference-frame-to-compare-brightness-against.

DoD #2 is checked because this task added no new testable logic; the pose schema, log parsing and UE-to-port conversion its artifacts depend on are test-covered in tests/test_kf1_oracle.py from TASK-086.03.12. Guest scratch state after this run: `kforacle_attach.ps1` and `kforacle_run.ps1` in the guest user profile, a `kforacle` scratch folder holding the staged INIs and `run.bat`, `Shot09001` to `Shot09006.bmp` in the game's `ScreenShots`, and the earlier `kf1oracle` task plus `shot.ps1`/`kf1-launch.bat`. The scheduled tasks created for this run were deleted, the game process was stopped, Steam was left running, and the guest's own `KillingFloor.ini` and `User.ini` were never modified because the run passes its own.

Reusing these native frames for material comparisons exposed padding in the old PNGs: the game viewport is 2084x775 at the upper left of the nominal 2560x1440 BMP. Preserve the verified camera poses and full captures; use the active viewport for future image statistics. The lighting task owns rerunning the exposure comparison.
<!-- SECTION:NOTES:END -->
