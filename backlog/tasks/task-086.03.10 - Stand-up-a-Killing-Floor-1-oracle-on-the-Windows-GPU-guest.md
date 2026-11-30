---
id: TASK-086.03.10
title: Stand up a Killing Floor 1 oracle on the Windows GPU guest
status: In Progress
assignee: []
created_date: '2026-11-28T06:34:00Z'
updated_date: '2026-11-29 00:20'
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
Fidelity work on the Mountain Pass port has no ground truth for how KF1 renders; reference frames come from the KF2 footage. Run the original KF1 on real Windows with a real GPU and capture screenshots at fixed poses to compare against the port. Use the GPU-passthrough Windows 11 guest, not Wine: gamma, fog and alpha-test behavior are what the port keeps getting wrong, and a translation layer would add its own differences. Findings so far: KF1 is not installed in the CrossOver Steam bottle on the second Mac or in the plain-Wine prefix on the authoring Mac; the Linux box that exports assets has the copied game files (Textures, Maps, StaticMeshes, System) but no Architecture_T or Architecture_T2 package; the guest was not readable because SSH from the authoring Mac fails host-key verification (copy the already-verified known_hosts line from a box that trusts it instead of accepting the key blindly). Steam allows one game session per account, so installing through Steam can disconnect another box; copying the files from the asset box avoids a login, if KF1 launches with Steam offline (unconfirmed). Camera placement and screenshots would use the UE2 console (ghost, shot) but the accepted commands are unverified; Looking Glass is the fallback. First step, no oracle needed: read the map package's import table to name the package files that supply Architecture_T.Rooftops.concreteroof and Architecture_T2.Plaster.Stucco_1480_colored (674 brush faces still untextured).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The map package import table names the package files that supply the Architecture_T and Architecture_T2 textures, recorded in docs/kf1-mountain-pass.md
- [x] #2 The authoring Mac can SSH to the Windows GPU guest without accepting an unverified host key
- [x] #3 KF1 launches on the guest and loads KF-MountainPass, with the install route (Steam or copied files) and any Steam-offline requirement recorded
- [ ] #4 A documented, repeatable way places the camera at a given pose and saves a screenshot, or Looking Glass is recorded as the fallback with the reason
- [ ] #5 At least six reference poses (spawn, a road, a building exterior, a building interior, a trader pod, the lake) are captured and stored under the gitignored .tools tree with their coordinates
- [ ] #6 The reference poses are compared with the port at the same poses and the differences are logged on the open fidelity tasks
- [x] #7 Architecture_T.utx and Architecture_T2.utx are copied from the guest into .tools/kf1/game/Textures and the two missing textures are exported with umodel
<!-- AC:END -->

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
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
