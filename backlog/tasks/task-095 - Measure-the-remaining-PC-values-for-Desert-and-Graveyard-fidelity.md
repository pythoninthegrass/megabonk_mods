---
id: TASK-095
title: Measure the remaining PC values for Desert and Graveyard fidelity
status: To Do
assignee: []
created_date: '2026-12-20 01:13'
updated_date: '2026-12-20 03:02'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.05
parent_task_id: TASK-084.05
priority: medium
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Inputs the other pc-fidelity subtasks need and the previous measurement pass could not read. Unread: each BossLamp's serialized charge time, go-out window and radius (private fields, so not reachable by query-objects; needs an asset read or a native read of the serialized layout); lava and pillar cycle timings; the boss dungeon time limit; the boss room's spawn delay and gate-open delays; the Desert height curve and falloff. Untested on the PC: a walking player at the Desert edge and its corners, and the south and west edges; the Graveyard map's actor scale and camera framing (a harness load with map 8 starts inside the crypt). Evidence stays in ignored .tools/; use the Linux player box offline and check ps before launching or quitting.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each unread value above is read from the pinned build or reported not reachable with the cause, marked measured or estimated.
- [ ] #2 Desert walking-edge and corner behavior is observed with a player moving into the edge, on all four sides.
- [ ] #3 Graveyard map framing and actor scale are captured on the PC map itself, past the first crypt.
- [ ] #4 Results are written to docs/vita-offline.md and the dependent subtasks' descriptions.
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
2026-12-19 measurements (pinned build 21750826, GameAssembly SHA-256 4350a7ae...3d9e verified on the authoring box and the Linux player box). Evidence in .tools/evidence/pc-open-measurements/ (static-reads.md, desert-terrain-noise.json, desert-edge-walk/, frames/). Results are in docs/vita-offline.md and the descriptions of TASK-092, 093 and 094. MEASURED statically (constructor immediates and code, private fields carry no SerializeField so a scene cannot override them): boss spawn delay 3.0 s, gate delay 3.0 s, light fade 0.25 s start and 4.0 s length, bossDeadGracePeriod 10.0 never read, lava interval 30, duration 25, rise 4.0 with 0/3.0/4.5 s stagger, lowering 0/2.0/3.5 s stagger, 13 unit travel, boss death stops the cycle; lamp charge 3.0 s, drain 4x, go-out window 20 to 75 s (exclusive bound ESTIMATED), zone radius 11 (live SphereCollider) plus 0.25; dungeon time limit formula sum(traverseTime) x 1.2 Normal / 1.0 boss, overtime spawns GhostInvincible (EEnemy 48). MEASURED live: boss present 3.0 to 3.6 s after the leave interaction; boss dungeon 11+15+19 = 45 s and a boss-flagged enemy with float-max hp appeared 44 s after a walk inside (timer start trigger not identified, so +/- a few seconds); minPieces and maxPieces read 3 and 3 in the scene (constructor 3 and 5 overridden); Desert height curve keys, multiplier 11, uniformScale 1, useFalloff false from live TerrainData; mesh extents 480/528/576 and WorldCollider 576/633.6/691.2 on stages 1 to 3. Desert walking edge, all four sides plus four corners: east, north, south about 481, west about -482 (at z 350), stage 3 east about 577; no wall, fall and return about 2 s later, no damage; the west side at z -200, -10 and 200 was blocked by a terrain rise on this seed. Why the virtual stick failed last time: each menu start makes a new pad and the game pauses on the controller-connect event, and an axis command is held for only 0.12 s; fixed by starting the service once, resuming, and sending long batches with --settle 0 (written into docs/gamepadui.md). NOT done or unread: a lamp charge and go-out watched live (the player died to the boss when invulnerability was cleared), the lava's damage, what starts the dungeon timer, stage 2's edge walked (only its collider read), Unity PerlinNoise reproduction and the surface tolerance, matched-depth Graveyard actor scale (needs spawn-enemy and the rebuilt DLL; frames on the map were compared by eye only). OPEN: the harness spawns on the Graveyard map showed zombies and skeletons while the recorded timeline starts with Ghost; not investigated. Handling: game launched offline from a separate tree copy, original DLL untouched, harness queue cleared, game quit and ps confirmed empty, menu service stopped.

Follow-up: the open item about zombies and skeletons on the harness Graveyard map is resolved by the Graveyard enemy pool measurement (docs/vita-offline.md): same pool as a stock run, ordinary card draws after the Ghost start.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
