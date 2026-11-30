---
id: TASK-086.03.12
title: Script Killing Floor 1 pose and screenshot capture with a mutator
status: In Progress
assignee: []
created_date: '2026-11-29 04:21'
updated_date: '2026-11-30T01:59:00Z'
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
- [x] #7 Docs are updated, including the mutator's build and run commands, and task check passes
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
C. Guest access: the GPU guest is fedora's win11-ltsc (RTX 500 Ada passthrough). Which SSH route is live right now (086.03.10 used `ssh lance@100.98.43.12`, not in CLAUDE.local.md)? Is it up / on console?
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

RESUME BY: get one good launch (a good stretch makes capture.sh's retry loop land it), then read the DescribeControllers tick dump to confirm GetMyPC finds the pawn, capture Shot00000 at spawn, run task kf1:oracle-verify for AC#2, expand .tools/kf1/oracle/poses.json to the six poses, and render the port at those poses via the megabonk MCP. Two SSH sessions under the console user (100.77.144.19) were checked: one plain bash, one opencode -- benign, no GPU contention.

Increment 4 (2026-11-29): Prefix-scoped cleanup and bounded live attempt. The existing global process-name kills could stop Steam in a different Wine prefix. capture.sh now uses the launch Wine binary's companion wineserver -k/-w with the configured KF1_PREFIX. A stubbed launch test failed on the old global kills and passed after the fix (28 focused tests). Both active Steam processes remained running across the attempt. No DLL changes, key injection, or mutator rebuild; the archived and installed KFOracle.u compared byte-for-byte equal.

Live result: KF1_ORACLE_ATTEMPTS=3 task kf1:oracle-capture rendered the single spawn config, then all three GUI launches timed out before game logging. The final System/KillingFloor.log was 0 bytes, with no DescribeControllers, POSE line, or new BMP. task kf1:oracle-verify exited nonzero with found=false and matched=false. This is the documented pre-logging stall, so there is no player-controller evidence yet and no frame to assess whether mid-wave spawns are suppressed. The KF2 footage can guide layout only; candidate KF1 road, interior, and lake locations need the KF1 export and actual captured frames. Six-pose replay, port render comparison, and Windows guest package load remain open; confirm the live route before contacting the guest.

Verification for increment 4: task check passed after the documentation updates (3,106 Python tests passed, one skipped and one expected failure; 2,874 mod tests passed; installer checks and lint passed). The build/run documentation criterion is complete. The controller, capture, spawn-suppression, pose replay, port comparison, and guest-load evidence is still pending; retain In Progress.
<!-- SECTION:NOTES:END -->
