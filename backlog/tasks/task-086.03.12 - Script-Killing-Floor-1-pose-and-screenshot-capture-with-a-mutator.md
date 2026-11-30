---
id: TASK-086.03.12
title: Script Killing Floor 1 pose and screenshot capture with a mutator
status: Done
assignee: []
created_date: '2026-11-29 04:21'
updated_date: '2026-11-30T09:05:00Z'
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
- [x] #1 The mutator package compiles on the Windows guest with the Killing Floor SDK's UCC.exe (app 1260, which installs into the game folder), confirmed from UCC's own output, and the package it produces matches the Wine-built one apart from the package GUID
- [x] #2 The package loads in the running game on the Windows guest, confirmed from the game's own log (the Wine-route load is already proven)
- [x] #3 A single console or startup action places the player at a given location, yaw and view pitch, and the pose reported by `showdebug` matches the requested one within one Unreal unit and one rotation unit
- [x] #4 A list of poses is replayed with no keystroke injection: each pose produces one clean screenshot (no HUD, no console) and one log line holding the pose and the screenshot name
- [x] #5 Whether the mutator can keep the map free of enemies is recorded: either it does, with the evidence, or the specific blocker is written down
- [x] #6 The six reference poses (spawn, a road, a building exterior, a building interior, a trader pod, the lake) are stored as a pose list and replayed to produce the oracle frames under the gitignored .tools tree
- [x] #7 A conversion from the logged Unreal pose to the port's coordinates is checked against `world_point` in scripts/level_geometry.py and the port is rendered at the same poses for comparison
- [x] #8 Docs are updated, including the mutator's build and run commands, and task check passes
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
Approach (researched 2026-11-30, pre-implementation; pending Lance approval on the open decisions at the end).

## Environment facts established this session
- The staged KF1 copy on the authoring Mac (`~/steamapps/common/KillingFloor`, 086.03.11) ALREADY carries `System/UCC.exe`, `System/UccDepend.exe` and every `Classes/` source tree (Core, Engine, KFMod, KFChar, KFMutators, ...). So the SDK (app 1260) is available locally; the mutator can be compiled and iterated under Wine on this Mac without the guest, and the guest is only needed to satisfy AC#1's "compiles/loads on the guest" clause.
- Plain Wine 11.18 (`~/Applications/wine11`) launches the staged game (086.03.11 AC#2 done): `KillingFloor.exe KF-MountainPass.rom?Game=KFMod.KFGameType -windowed` from `System`, via a one-shot LaunchAgent in gui/<uid> (docs/development.md#plain-wine-on-the-authoring-mac). No .tools/kf1/oracle yet.
- `world_point` lives in `scripts/kf1_mountain_pass.py:156`, NOT `scripts/level_geometry.py` (that file does not exist). Conversion is Megabonk[x,y,z] = SCALE*[Uy,Uz,Ux], ORIGIN (0,0,0), SCALE 3.85/100=0.0385, UE2 rotator 65536/turn. AC#6 wording is wrong on the path; intent is check against kf1_mountain_pass.world_point.

## UE2 mutator hooks confirmed from staged Classes source
- `Mutator extends Info` → has `SetTimer(rate,bLoop)`/`Timer()` from Actor; hooks `ModifyPlayer(Pawn Other)` (gives the player pawn → `.Controller` is KFPlayerController), `CheckReplacement(Actor,out byte)`, `Mutate(string,PlayerController)`.
- Screenshot: `shot` is an exec console command (Engine PlayerController); call `KFPlayerController.ConsoleCommand("shot")` from script → writes `ScreenShots/ShotNNNNN.bmp`.
- HUD off from script: `HideHud(HUD)` on the controller, or set the HUD class default `bShowHUD=False`.
- Pose: `Pawn.SetLocation(v)`, `Pawn.SetRotation(rot)`, set `PC.ViewPitch` (short, 65536/turn), `PC.SetViewTarget(Pawn)`; confirm against `showdebug` (Location / Rotation pitch,yaw,roll / viewpitch / EyeHeight 44).
- Mutator load: put package in `System`, add `ServerPackages=KFOracle` and launch with `...?Game=KFMod.KFGameType&mutator=KFOracle.KFOracleCapture`.
- Spawn suppression (AC#4): `ZombieVolume` (KFMod/Classes) is the spawner; `CheckReplacement` returning false / `ReplaceWith(Other,"None")` on `ZombieVolume` + a Timer that destroys `KFMonster` pawns (and/or `Level.Game.NextWaveTime`/bGameEnded) is the plan to test.

## Steps
1. (TDD) Python helper `scripts/kf1_oracle.py`: pose-list schema, BMP→PNG, KillingFloor.log parse of the mutator's pose+shot log lines, and UE-pose→Unity conversion reusing kf1_mountain_pass.world_point. Tests first in tests/test_kf1_oracle.py. Pure logic only.
2. Author `scripts/kf1_oracle/KFOracleCapture.uc` (kept under scripts/, compiled output stays in .tools) — a Mutator that reads a pose list, and via a Timer loop: hide HUD, set pose, wait for a couple rendered frames (wined3d is 5-15fps so needs generous delay), ConsoleCommand("shot"), log one line with pose + shot filename; plus a mutate verb to trigger a run. Iterate under Wine UCC until package version 128/29 loads.
3. AC#4 experiment: add/flip ZombieVolume suppression, capture a frame right after spawn window would open, record evidence or the blocker in docs.
4. Six poses (spawn, road, building exterior, building interior, trader pod, lake) as a pose list under .tools/kf1/oracle/; replay → BMPs converted to PNG there.
5. AC#6: run kf1_mountain_pass.world_point on the six logged poses → teleport/screenshot the port at the same poses via megabonk MCP; record the pose table + conversion in docs.
6. AC#1 guest leg: build on the GPU guest with its UCC and load there, OR (preferred, pending approval) build under Wine here and only load on the guest; needs the current guest SSH route (086.03.10 used a now-unlisted IP; CLAUDE.local.md shows the GPU guest is fedora's win11-ltsc with RTX 500 Ada passthrough).
7. Docs: docs/kf1-mountain-pass.md + docs/development.md mutator build/run commands; add `task kf1:oracle` targets in taskfiles/kf1.yml. Conventional commit, no attribution.

## Open decisions to confirm before implementing
A. Dependency: 086.03.11 is still In Progress (AC#1,3,4,5,6,7 open). Its pose/screenshot ACs are essentially what this mutator delivers, so 086.03.12 unblocks 086.03.11, not the reverse. OK to build 086.03.12 now with that overlap, or close/sequence 086.03.11 first?
B. Build host: compile under Wine on this Mac (fast, self-contained, same UCC.exe+Classes) and use the guest only to confirm it loads (recommended), vs. literally compiling on the guest as AC#1 states.
C. Guest access: the GPU guest is the `win11-ltsc` domain on the Fedora host (RTX 500 Ada passthrough). RESOLVED: SSH to its tailnet address, recorded under "Windows 11 VM on fedora" in `CLAUDE.local.md`, works from the authoring Mac in BatchMode with host keys already verified there. `query user` reads `Disc`, so a GUI launch needs the console-session attach; a console build like `UCC.exe make` does not.
D. AC#6: confirm `scripts/kf1_mountain_pass.py` (not level_geometry.py) is the intended world_point reference.

## Decisions approved by Lance (2026-11-29)
A. Build 086.03.12 NOW. Its mutator unblocks 086.03.11's pose/screenshot ACs (dependency runs forward); note the overlap in both task records.
B. Compile/iterate the mutator under Wine on this Mac (same UCC.exe + Classes); use the Windows guest only to confirm the produced .u loads.
C. (deferred to the guest step) current live SSH route to the GPU guest; 086.03.10's IP is stale.
D. AC#6 uses world_point from scripts/kf1_mountain_pass.py:156 (the AC's level_geometry.py path is a typo); record the correction in docs.

## Contract to implement
- Pose list: .tools/kf1/oracle/poses.json, list of {id, location:[x,y,z], yaw, pitch:0, roll:0, viewPitch} in UE units (65536/turn).
- Mutator KFOracleCapture (UC source under scripts/kf1_oracle/): on load, read poses, and via SetTimer loop hide HUD, set Pawn location/rotation + PC.ViewPitch + view target, wait for frames (wined3d 5-15fps), PC.ConsoleCommand('shot'), log one line per pose with requested + readback pose + shot filename. Bring up with poses in defaultproperties, then data-drive from KFOracle.ini via GetPerObjectConfig/config. No console/keystroke input.
- Log line (parsed by Python): 'LogKFOracle: POSE id=... shot=ShotNNNNN.bmp req=...,...,..., yaw=..., vp=..., act=...,...,..., yaw=..., vp=...'

## Implementation order (TDD where testable)
1. scripts/kf1_oracle.py pure logic + tests/test_kf1_oracle.py FIRST: pose schema/load, UE-pose->Unity via kf1_mountain_pass.world_point, log-line parse. BMP->PNG.
2. KFOracleCapture.uc; compile under Wine UCC; iterate until it loads in the Wine game (log confirms) and one pose works end to end.
3. AC#4 spawn-suppression experiment + evidence/blocker in docs.
4. Six poses -> pose list -> replay -> PNGs under .tools/kf1/oracle.
5. AC#6 port render at same poses via megabonk MCP; pose table + conversion in docs.
6. AC#1 guest load-confirm (needs route C).
7. Docs + taskfile kf1:oracle targets; conventional commit no attribution.

Before bounded Wine capture, scope teardown to the configured KF1 Wine prefix. Inspection found active Steam in a separate prefix, and the existing global process matches can stop its Wine server. Verify scoped cleanup with a regression test and keep Steam running.

Current scope: defer Windows GPU guest verification until explicitly resumed. Do not contact the guest or require its route to continue Wine capture and port comparison. AC #1 remains open for the deferred guest load; retain the prior SDK compile and Wine load evidence.

Use the proven isolated Wine route (D3DDrv and QuickStart) in the capture harness. Test isolated game/user INI generation and per-run screenshot numbering against the persisted ShotCount found in User.ini. Disable capture pawn collision and movement, hide its weapon, and report runtime spawn state. Compile in the KF1-only prefix, verify the original spawn request and screenshot against the live game, then validate six export-derived poses and render the corresponding port cameras. Guest load remains deferred.

Increment 5 (2026-11-30): finish AC#5 framing. Scout poses in the Megabonk port (fast, reliable, same converted geometry) and confirm in KF1 with the mutator, instead of burning Wine launches on composition. The export census settles the water landmark: no bWaterZone in KF-MountainPass.rom, no water texture besides the 25Tex.Common.WaterSplash particle, one GUP-Stream mesh at (-2580,-228,-8), one GUP-ViewpointPlatform at (-3504,4656,-64), six GUP-PicnicBench. KF1 Mountain Pass has no lake, so the KF2 lake boardwalk is a KF2 addition; the sixth pose frames the KF1 counterpart, the viewpoint boardwalk, and docs record the finding. Candidates from the export plus port renders: exterior (-4350,2500,200) yaw 32768 facing the corrugated-iron shack; trader (4450,-3350,420) yaw 0 viewPitch -800 framing the beacon pod by the wooden cabin; boardwalk (-2750,4700,60) yaw 32768 down the plank walk with its railings and lamp post. spawn, road and interior keep the read-back poses from the successful replay. Capture in an unused KF1-only prefix with the Megabonk Wine game quit so the two Wine clients do not share the GPU, then re-render the port at the verified read-back poses.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Increment 1 done (2026-11-29): scripts/kf1_oracle.py + tests/test_kf1_oracle.py, 17 tests, TDD green, ruff clean; no KF1 regressions. Provides Pose schema + load_poses (dup-id reject), signed_rotator, pose_to_unity (position = kf1_mountain_pass.world_point; forward/up via kf1.rotation_matrix + axis permute, verified: yaw0->port +Z, yaw90->+X, neg viewPitch->-Y), parse_pose_log, poses_match, convert_shot (PIL BMP->PNG).

Next: KFOracleCapture.uc bring-up under Wine UCC.exe (headless compile first), then load in the Wine game and get one pose end-to-end. Log line contract: 'LogKFOracle: POSE id=<id> shot=<file> req=x,y,z,yaw,vp act=x,y,z,yaw,vp'. Pose list JSON key is viewPitch (camelCase).

Increment 2 (2026-11-29): built the UE2 mutator + Wine build/capture harness; PROVEN via live game runs.

DONE / PROVEN:
- scripts/kf1_oracle.py + tests/test_kf1_oracle.py: 19 tests green, ruff clean. Pure logic (pose schema, load_poses dup-check, signed_rotator, pose_to_unity checked against kf1_mountain_pass.world_point, parse_pose_log, poses_match, convert_shot, render_config_ini). PIL + kf1_mountain_pass made LAZY imports so pure-logic runs under plain python3 (no manifold3d).
- scripts/kf1_oracle/Classes/KFOracleCapture.uc: Mutator config(KFOracle), struct OraclePose{Id,Loc,Yaw,ViewPitch}, config array<OraclePose> Poses. PostBeginPlay SetTimer; Timer state machine (cheats+god+hide HUD -> place -> shot -> next -> done -> quit). GetMyPC walks Level.ControllerList for PlayerController with Pawn (NOT Player!=None: on a listen server the server-side controller's Player is client-side-only and is None, which was the bug that made every tick log 'no player controller'). CheckReplacement/ReplaceWith None on ZombieVolume; tick log + DescribeControllers diagnostics.
- scripts/kf1_oracle/build.sh: syncs .uc into game tree, registers EditPackages=KFOracle + ServerPackages=KFOracle, rm -f KFOracle.u then 'UCC.exe make' (make SKIPS an existing .u so must delete to recompile), copies KFOracle.u to .tools. Compiles clean under Wine (UCC 128/29), ~9KB .u, AC#1 build half satisfied.
- scripts/kf1_oracle/capture.sh: renders KFOracle.ini from poses.json via kf1_oracle.render_config_ini, clears ScreenShots (backs up prior), writes a gui/$U LaunchAgent that launches KillingFloor.exe 'KF-MountainPass.rom?Game=KFMod.KFGameType?Mutator=KFOracle.KFOracleCapture' -windowed, retries the launch (fast fail if KillingFloor.log stays empty ~35s = pre-logging D3D stall), waits for 'KFOracleCapture done', wipes wine between attempts, converts BMP->PNG via venv.
- LIVE EVIDENCE (game log): 'LogKFOracle: KFOracleCapture loaded; poses=1' and Timer 'tick 1..N phase=0' printed in the running game => mutator LOADS and its Timer RUNS in-process. AC#3 mechanism (script-driven, zero keystroke injection) works. Plain map (no mutator) launch reached 'Finished precaching geometry in 41.8s'.

BLOCKED (environment, not code): the live Wine game now stalls at D3D/window init BEFORE UE2 opens KillingFloor.log (0-byte log). This is intermittent: earlier today the SAME mutator launch loaded and rendered fine; later stretches stall 100%. Renderer is wined3d+MoltenVK on an Apple M4 (DXVK present at ~/kf1-oracle/dxvk/d3d9.dll with a prefix dxvk-orig-x32 backup => DXVK was tried before and reverted). Cannot be fixed from mutator/harness side (hang is pre-logging). Two remote SSH sessions under the console user were live on this host and may contend for the display/GPU.

NEXT (need a decision): make launches reliable. Options: (A) install DXVK d3d9.dll/dxgi.dll into the CrossOver prefix (invasive shared-prefix change, needs permission per RULE #1; likely most stable on Apple Silicon); (B) keep brute-force retrying wined3d hoping for a good stretch; (C) commit the tested mutator+harness+Python now, defer the pixel capture + 6-pose table + AC#6 port render + AC#1 guest-confirm + AC#4 spawn evidence until launches are stable. Then resume: read DescribeControllers dump to confirm GetMyPC finds the pawn, capture shot00000 at spawn, verify pose vs showdebug (AC#2), then 6 poses (PlayerStart0 (1208.6,-1709.0,974.5) yaw -40944; four ShopVolume trader pods at (+/-4816,-3464,488)...; still need building-interior + lake coords), AC#6 port render via megabonk MCP, docs + taskfile kf1:oracle targets, conventional commit no attribution.

Env facts: Wine ~/Applications/wine11 (wine-11.18), prefix ~/Library/Application Support/CrossOver/Bottles/Steam, USER/LOGNAME=crossover, run from System via gui/$U launchctl bootstrap. Game 128/29. ScreenShots at KillingFloor/ScreenShots (numbering = next free ShotNNNNN; must clear for deterministic Shot{i:05d}).

Increment 3 (2026-11-29): committed the tested increment (Lance approved "commit now, defer pixel capture").

LANDED (task check passes: build, installer tests, 3105 pytest, markdownlint, ruff, site lint):
- scripts/kf1_oracle/Classes/KFOracleCapture.uc, build.sh, capture.sh; scripts/kf1_oracle.py; tests/test_kf1_oracle.py (27 tests); taskfile targets kf1:oracle-build / oracle-capture / oracle-verify / oracle-test; docs/kf1-mountain-pass.md section "Scripted pose capture with a mutator"; docs/development.md subsection "Scripted pose capture under Wine".
- New offline CLI: 'uv run python scripts/kf1_oracle.py verify --poses <json> --log <log>' (also task kf1:oracle-verify). verify_poses() pairs each requested pose with its POSE line: found/matched flags, req/act, and the port position/forward/up from kf1_mountain_pass.world_point computed from ACT, not the request. Reports a pose that never logged instead of dropping it; exits 1 if any pose is missing or outside tolerance, so it gates a capture run. 8 tests added first (TDD), verified against a synthetic log.
- Fixed two real mutator bugs found on review: the done phase fell through and issued 'quit' in the same tick (final shot could be lost before flushing; Phase 11 now returns), and CheckReplacement called Destroy() on KFMonster on top of returning false, a double-destroy (returning false is sufficient: Mutator.CheckRelevance -> the engine removes the actor).
- capture.sh: dropped a duplicated pre-launch wine-teardown loop (wipe_wine() covers it, called at the top of each attempt) and now exits 1 when the run ends incomplete instead of 0.
- tests/test_kf1_pack.py: the guard asserting the kf1 taskfile's exact task set was updated to allow the four oracle tasks (ORACLE_TASKS constant, comment says they add no pack build leg). The locality guard (no KF1_UNITY_HOST/rsync/ssh strings) is unchanged and still passes.

AC STATUS:
- AC#1 half: compiles with the SDK UCC.exe under Wine (128/29, ~9.1KB .u). Load in the Wine game proven once by 'LogKFOracle: KFOracleCapture loaded; poses=1' + tick lines. Guest load-confirm still open (needs a live SSH route; 086.03.10's IP stale).
- AC#3 mechanism proven (loads, Timer runs, zero keystroke injection); the BMP + one-log-line-per-pose output is NOT yet captured.
- AC#2, #4, #5, #6 (port render) still open: they need a frame from the running game. Conversion half of AC#6 is done and test-covered; only the port render at the same poses waits.
- AC#7 docs: done for the build/run/harness commands.

BLOCKER unchanged: the live Wine game stalls at wined3d/MoltenVK D3D device creation before UE2 opens KillingFloor.log (0-byte log), intermittent but currently ~100%; a plain no-mutator launch stalls too, so it is not mutator-side. docs/development.md records the two failure shapes and that DXVK was already ruled out (docs/development.md#plain-wine-on-the-authoring-mac: 32-bit d3d9 reaches 'DxvkAdapter: Failed to create device'), so the prefix was left untouched.

RESUME BY: get one good launch (a good stretch makes capture.sh's retry loop land it), then read the DescribeControllers tick dump to confirm GetMyPC finds the pawn, capture Shot00000 at spawn, run task kf1:oracle-verify for AC#2, expand .tools/kf1/oracle/poses.json to the six poses, and render the port at those poses via the megabonk MCP. Two SSH sessions under the console user on the CrossOver box were checked: one plain bash, one opencode -- benign, no GPU contention.

Increment 4 (2026-11-29): Prefix-scoped cleanup and bounded live attempt. The existing global process-name kills could stop Steam in a different Wine prefix. capture.sh now uses the launch Wine binary's companion wineserver -k/-w with the configured KF1_PREFIX. A stubbed launch test failed on the old global kills and passed after the fix (28 focused tests). Both active Steam processes remained running across the attempt. No DLL changes, key injection, or mutator rebuild; the archived and installed KFOracle.u compared byte-for-byte equal.

Live result: KF1_ORACLE_ATTEMPTS=3 task kf1:oracle-capture rendered the single spawn config, then all three GUI launches timed out before game logging. The final System/KillingFloor.log was 0 bytes, with no DescribeControllers, POSE line, or new BMP. task kf1:oracle-verify exited nonzero with found=false and matched=false. This is the documented pre-logging stall, so there is no player-controller evidence yet and no frame to assess whether mid-wave spawns are suppressed. The KF2 footage can guide layout only; candidate KF1 road, interior, and lake locations need the KF1 export and actual captured frames. Six-pose replay, port render comparison, and Windows guest package load remain open; confirm the live route before contacting the guest.

Verification for increment 4: task check passed after the documentation updates (3,106 Python tests passed, one skipped and one expected failure; 2,874 mod tests passed; installer checks and lint passed). The build/run documentation criterion is complete. The controller, capture, spawn-suppression, pose replay, port comparison, and guest-load evidence is still pending; retain In Progress.

Handoff after 84f1834: Windows guest work is explicitly deferred. Resume on the authoring Mac with the installed KFOracle.u and the existing spawn-only .tools/kf1/oracle/poses.json; do not rebuild either. Run KF1_ORACLE_ATTEMPTS=3 task kf1:oracle-capture against an idle KF1 prefix. If System/KillingFloor.log is 0 bytes after the bounded batch, record the pre-logging stall and stop retries. Read the game log, not wine.log, for the first eight DescribeControllers ticks on a launch that reaches the mutator. Preserve Steam and the shared prefix's DLLs; no keystroke injection.

On a good launch, confirm a PlayerController with a pawn from the controller dump, then require Shot00000.bmp, its clean PNG, one POSE row, and task kf1:oracle-verify exiting zero with matched=true. For spawn suppression, inspect a frame after the normal spawn window and document what it shows or the specific blocker. Use the KF1 export plus visually checked KF1 frames to build the six-pose list (spawn, road, exterior, interior, trader pod, lake); keep the pose list and shots under gitignored .tools/kf1/oracle. Render the installed port pack at the verified read-back poses using the Megabonk camera tool, and document the comparison. AC #7 is checked; AC #1–#6 remain open.

2026-11-30 UTC: Ran the handoff's bounded three-attempt capture on the authoring Mac with the installed package and existing spawn pose. All three launches timed out before game logging. System/KillingFloor.log measured 0 bytes; no BMP or controller dump. kf1:oracle-verify exited nonzero (spawn found=false, matched=false, shot=null). The separate Steam process survived. Stopped retries at the handoff limit. No guest access or port comparison; no change to acceptance criteria.

Long plain-game diagnostic: the original GUI LaunchAgent ran without the mutator for 120 seconds. KillingFloor.log remained empty, but the live game was holding a Critical Error dialog: General protection fault in CreateDirect3D <- UD3D9RenderDevice::Init. This launch crashed rather than simply exceeding the log timeout. A fresh minidump records 0xc0000005; open files confirm built-in d3d9.dll and wined3d.dll. A separate-INI OpenGLDrv run recognized the GPU but explicitly rejected missing GL_EXT_bgra or glDrawRangeElements in SetRes. Dialog captures and the D3D9 dump are in .tools/kf1/oracle/plain-{kf1,gl}-error.png and plain-kf1.dmp. Stopped both launches; Steam survived.

Plain D3D9 Wine trace: the 4.4 context request failed, but wined3d successfully opened OpenGL 4.1 Metal on the Apple M4 Max and ran framebuffer format probes. The first logged access violation followed the R16_FLOAT post-pixelshader blending check (which itself reported success); repeated faults occurred during exception handling. This is before map load, not a capture timeout. Trace chronology does not establish that this format caused the crash. Local evidence: .tools/kf1/oracle/d3d9-startup.log.gz (startup through first exception handling) and d3d9-trace.log.gz (full trace). Stopped the traced launch; Steam remained running.

Same Wine 11.18 binary, game files, INI and GUI route: a new KF1-only prefix (.tools/kf1/oracle/fresh11) brought Mountain Pass up, precached geometry in 40.692 s and rendered around 14–17 FPS. Switching back to the old prefix triggered another crash dump. Subsequent plain fresh-prefix launches rendered again, including one visually confirmed at the KF-MountainPass_Day lobby waiting for Ready (.tools/kf1/oracle/play-fresh.png). A live rendering launch still had a zero-byte game log: do not use that alone as a crash signal. One fresh-prefix mutator capture with a 120-second prelog timeout still timed out and produced no BMP. The lobby requires Ready before play; verify pawn availability and lobby state during the mutator run. Working plain GUI LaunchAgent: .tools/kf1/oracle/play-fresh.plist (local-only). Exact old-prefix setting responsible remains unknown.

First live spawn capture without input: fresh11 prefix, alternate game INI selecting bundled D3DDrv.D3DRenderDevice, map URL ?Game=KFMod.KFGameType?Mutator=KFOracle.KFOracleCapture?QuickStart=1, -windowed -nosplash -log=KFOracleQuick.log -FORCEFLUSH. D3D9 attempts did not reach capture. With D3DDrv the game reported KFPlayerController pawn=True on tick 1, took one shot and quit normally. Screenshot .tools/kf1/oracle/shots/Shot00004.png shows the crashed helicopter with no HUD/console; the first-person pistol remains visible. Log .tools/kf1/oracle/spawn-quick.log. Verify found=true, matched=false: X/Y/yaw/view pitch match but requested Z=974.50, actual Z=983.50 (+9.00). Screenshot filename was also predicted incorrectly: log Shot00000.bmp vs real Shot00004.bmp despite no top-level BMPs before launch. Preserve both discrepancies for fixes. QuickStart bypasses the manual Ready step; do not require OS input. This run is not evidence of mid-wave spawn suppression.

The updated package compiles with SDK UCC under Wine. The harness prepares temporary game and user INIs, starts above existing BMP numbers, verifies the new BMPs against the game log, and checks the actual pose against the input JSON. Stubbed launch tests confirm that old BMPs and stock INIs survive, and that the new BMP is archived and converted. The verify output now includes the converted eye-height camera position when a FRAME row is present.

The six export-derived candidates are in .tools/kf1/oracle/poses-candidates.json. The port loaded kf1/MountainPass and rendered candidate views under .tools/kf1/oracle/port-preview; spawn-readback.png uses the original partial run’s actual location/yaw and the normal standing eye height. Treat the other port frames as previews until they have verified KF1 read-back poses.

A newly initialized KF1-only prefix completed the first six-pose replay with D3DDrv and QuickStart. The engine log, six new BMPs, PNGs and verified camera transforms are in .tools/kf1/oracle/replay-fresh. All requested positions and rotations passed, including the stock showdebug read-back fields (pawn location, pawn yaw, controller view pitch). The port was captured at all six converted read-back camera positions and orientations. The exterior and trader candidate framings needed adjustment. Four frames after the wave started logged wave=True monsters=0; no enemies are visible in those frames.

A confirmed D3D8 failure in the reused prefix was CreateDirect3D <- UD3DRenderDevice::Init, before the map or mutator, even after moving Running.ini aside. The separate original launch configuration and both explicit Vulkan and OpenGL/512 MiB Wine configurations also failed to load the map in the reused prefix. The successful run used an unused KF1-only prefix rather than changing DLLs or touching the shared prefix.

Comparison evidence: .tools/kf1/oracle/replay-fresh/comparison.jpg pairs each KF1 frame with a Megabonk camera screenshot at the logged yaw, pitch and position plus the recorded 44-unit eye height. The helicopter silhouette, road, corridor alignment and stream line up; the port has missing helicopter materials and effects, gaps and displaced surfaces around the bridge, and exposed sky in the bunker corridor. Conversion uses scripts/kf1_mountain_pass.py:world_point (the acceptance criterion names the wrong file).

The replayed list is now the default local .tools/kf1/oracle/poses.json (and archived with the run); the earlier spawn-only list was preserved. The first exterior camera is inside the covered vehicle tunnel, the trader camera shows the wall beside the Trader 4 site, and the lake camera shows the KF1 stream rather than the KF2 lake. Three bounded launches of the re-framed list (.tools/kf1/oracle/poses-refined.json) in unused prefixes all stopped before mutator load, after object subsystem initialization. The verified first comparison is usable; keep AC #5 open for the requested landmark framing and AC #1 open for Windows guest load confirmation. Do not diagnose those pre-map failures as pose errors.

Verified the default local list against the successful engine log with task kf1:oracle-verify (six matches, all camera transforms present). task check passed with 3,110 Python tests, one skip and one expected failure; targeted docs lint and git diff checks passed. Code and docs committed as 1a669b9.

Increment 5 complete (2026-11-30): AC #5 closed. The scout-camera recipe worked: candidates were framed in the Megabonk port at the converted pose, where a try costs seconds, and only confirmed framings were spent on a KF1 launch. Six poses in .tools/kf1/oracle/poses.json (spawn 1208.55,-1708.98,974.50 yaw -40944; road 4245,1686,514 yaw 14041 viewPitch -1274; exterior -4350,2500,200 yaw 32768; interior 5076,3484,79 yaw -113; trader 4450,-3350,420 yaw 0 viewPitch -800; lake -2750,4700,60 yaw 32768) replayed on the first attempt of one bounded run in an unused prefix with the Megabonk Wine instance stopped: KF1_ORACLE_OUT=.tools/kf1/oracle/replay-final KF1_PREFIX=.tools/kf1/oracle/final-prefix-1 KF1_ORACLE_ATTEMPTS=4 task kf1:oracle-capture -- .tools/kf1/oracle/poses-final.json. Six clean BMPs and PNGs, six POSE lines, task kf1:oracle-verify exit 0 with matched=true for all six, and six port renders at the verified read-back poses under replay-final/port/. comparison.jpg and kf1-contact-sheet.jpg sit with the frames, log and verified-poses.json.

The lake landmark is settled from the export: no bWaterZone on any of the 11 ZoneInfo actors, no water texture beyond 25Tex.Common.WaterSplash, one GUP-Stream at (-2580,-228,-8), and one GUP-ViewpointPlatform at (-3504,4656,-64) with its StreeLamp at (-3970,4309), GUP-PicnicBench at (-3236,4328) and GUP-CamperTrailer at (-3176,3720). KF1 Mountain Pass has no lake; the hazy water under the boardwalk in the KF2 footage is a KF2 addition, so the sixth pose frames the KF1 viewpoint boardwalk and keeps the id "lake".

Two port-side findings for the camera work: while editor mode is open, EditorMode.Fly re-applies its own pose every frame so the harness camera command appears to do nothing, and hud off does not hide the editor palette, so port renders are taken with editor off after teleporting the pawn out of frame (teleport refuses y below the kill floor at -72). docs/kf1-mountain-pass.md gains the six-pose table, the per-pose alignment notes, the port-render procedure, the no-lake finding replacing the KF2-vs-KF1 open question, and the ShotCount and unsigned-viewpitch (requested -1274 logs 64262) gotchas; docs/development.md gains the reused-prefix wglSwapBuffers page-fault shape and the GPU-contention rule. AC #1 remains open for the Windows guest load confirmation, which stays deferred by scope. task check passed (3,110 Python tests, one skip, one expected failure); focused oracle tests 32 passed; markdownlint clean on both docs.

Increment 6 (2026-11-30): AC #1 split into the compile leg (#1) and the guest load leg (#2); the compile leg is done. Compiled on the Windows GPU guest over SSH as a console build only: no GUI launch, no console-session attach, no Steam. Identity confirmed first (the GPU-passthrough guest, RTX 500 Ada present; host keys already verified, connected under strict host key checking). Staged KFOracle/Classes/KFOracleCapture.uc with its sha256 checked against the repository file, backed up System/KillingFloor.ini as KillingFloor.ini.bak-kforacle, registered EditPackages=KFOracle after the EditPackages=FrightScript anchor, then ran UCC.exe make from System. UCC reported "Mutator exported successfully: KFOracle.KFOracleCapture" and exited 0; KFOracle.u is 10652 bytes. All 30 shipped .u files hash identical to the pre-run snapshot, so the only change under System is the new KFOracle.u; ServerPackages was not touched, so the game does not load the package. Rollback copies of System/*.u, the pre-run hash list, the build script and the UCC log live in a scratch directory under the guest's user profile.

Parity: rebuilding the same source under Wine on the authoring Mac produces the same length and differs from the guest package in exactly 16 bytes at offset 36, the package GUID Unreal randomizes per build. Bytecode and everything else are byte-identical, so the Wine-route artifact and a native Windows build are the same package.

Two corrections. The earlier note that the guest's recorded address had gone stale was wrong: it conflated the two win11-ltsc guests, the software-rendered one on the asset box and the GPU-passthrough one; the GPU guest's tailnet node is online and its domain is running. And task kf1:oracle-build carries desc and summary but no cmds, so it exits 0 having compiled nothing; the path that works is "bash scripts/kf1_oracle/build.sh". Docs name the task, so that is a trap worth fixing.

AC wording: the original AC #1 said "the SDK's UCC". Neither route has ever used the standalone SDK; both use the UCC.exe that ships in the game's System folder, which is what the split criterion now says.

Still open on #2: the guest's session reads Disc, so a GUI launch needs the console-session attach through an admin scheduled task, and launching the game starts a Steam play session that can disconnect another box.

Correction to the increment-6 note (2026-11-30): its claim that neither route uses the standalone SDK is wrong, and criterion #1 has been restored to say the SDK's UCC.exe. The SDK (app 1260) installs into the game folder and is what adds KFEd.exe and UCC.exe to System/, so the base game (app 1250) ships no UCC.exe at all. Evidence: the guest's steamapps holds appmanifest_1260.acf (name "Killing Floor SDK", installdir "KillingFloor"), and System/UCC.exe plus System/KFEd.exe hash identically on the guest and in the staged tree on the authoring Mac (UCC.exe sha256 6945f4be...d82a5f on both). Both the native guest compile and the Wine compile therefore used the SDK's UCC.exe, which is what the criterion always asked for.

Increment 7 (2026-11-30): task kf1:oracle-build ran no command at all. It declared desc and summary but no cmds, so it exited 0 having compiled nothing while docs/kf1-mountain-pass.md and the criteria named it as the build step; the only working path was invoking scripts/kf1_oracle/build.sh directly. The task now runs that script, verified by compiling the package through it (10652 bytes, the same length as the guest build). tests/test_kf1_oracle.py guards it two ways: every task in the kf1 taskfile must declare cmds, and oracle-build must name the build script. task check: 3112 passed, 1 skipped, 1 xfailed; markdownlint and ruff clean.

Correction to how I rewrote criterion #1 in increment 6. I called the criterion's "the SDK's UCC" unproven on both routes and changed it to the UCC.exe shipped in the game's System folder. That was wrong and the criterion is restored. The Killing Floor SDK (app 1260) installs into the game folder and is what adds UCC.exe and KFEd.exe to System/, so the base game (app 1250) ships no compiler at all. Evidence: the guest's steamapps holds appmanifest_1260.acf with installdir KillingFloor, and System/UCC.exe hashes identically on the guest and in the staged tree on the authoring Mac (sha256 6945f4be...d82a5f). Both the native compile and the Wine compile used the SDK's UCC.exe, which is what the criterion always asked for.

Redaction: this task and TASK-086.03.10 carried the GPU guest's tailnet address, the CrossOver box's tailnet address, an SSH username and a guest home path in committed files. Those are replaced with role wording and a pointer to CLAUDE.local.md. That file now also records the guest's KF1 install and SDK manifest, that a console build needs no console-session attach while a GUI launch does, the two same-named guests and how to tell them apart, and the scratch state left on the box. One of its claims is stale: the guest admin password is documented at ~/.config/win11/admin.pass on the Fedora host, but that directory holds only authorized_keys, so criterion #2 first needs that file restored (linux_setup/tasks/gaming.yml reads it as win11_autologon_password_file).

Increment 8 (2026-11-30): AC #2 closed on the guest, natively, on the first attempt. Attached the session to the console with a SYSTEM scheduled task running `tscon 1 /dest:console`, confirmed the box by its video controller (`NVIDIA RTX 500 Ada Generation Laptop GPU`, not the software-rendered guest), staged `KFOracle.u` plus `KFOracle.ini` and generated run INIs into the scratch folder under the guest's user profile (`D3DDrv.D3DRenderDevice` and `ServerPackages=KFOracle` in the game INI, `[Screenshots] ShotMask`/`ShotCount=9001` in the user INI, the guest's own `KillingFloor.ini` and `User.ini` untouched because the run names its own), and launched the game from a second scheduled task with `/ru <domain>\<user> /it` running a `.bat` in `System`. The game log holds `KFOracleCapture loaded; poses=6`, six `POSE` rows with `act` equal to `req`, and `KFOracleCapture done`; `task kf1:oracle-verify` against that native log matched all six. Six 2560x1440 BMPs pulled to `.tools/kf1/oracle/guest-native/`, all real frames (no white frame, non-trivial per-channel stdev). The process was stopped and both scheduled tasks deleted afterwards; Steam was left running.

The two things that note above gets wrong about this criterion. The console attach and the game launch need no guest password at all: the SSH token for the maintainer account is already elevated (`BUILTIN\Administrators` enabled, High mandatory level, from `whoami /groups`), so `schtasks /create /ru SYSTEM` is accepted outright, and a task registered `/it` for the logged-in account stores no credential. `WIN_USER` and `WIN_PASSWORD` in `.env` were never read by anything. Nothing waits on `~/.config/win11/admin.pass`. What the console attach does cost is the Remote Desktop session: session 1 moved from `rdp-tcp#0` to `console`, `tsdiscon` refuses to release the console session on this SKU, and only a new RDP connection moves it back.

The native frames also settled a question the Wine capture could not. At the same six poses with the same package and `DesiredFOV=85` on both boxes, Wine's mean luma is 2.05 to 2.30 times the native guest's at every pose, and the port is 2.2 to 4.9 times the native. Wine frames are therefore a reference for layout and content only; light levels come from `.tools/kf1/oracle/guest-native/`. The table and the caveats are in docs/kf1-mountain-pass.md#which-reference-frame-to-compare-brightness-against.
<!-- SECTION:NOTES:END -->
