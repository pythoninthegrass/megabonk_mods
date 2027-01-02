---
id: TASK-084.05.49
title: Draw Forest props and keep the camera out of walls in the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:48Z'
updated_date: '2027-01-02T02:03:54Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/map-generation-determinism.md
  - docs/runtime-map-structure.md
parent_task_id: TASK-084.05
priority: low
type: feature
ordinal: 13000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Forest layout matches the PC but is bare, and the camera can sit inside a wall. Desert already has props from the user's own art (TASK-084.05.36.02); follow that work.

**Already known**
- Forest Stage 1 lists six prop groups in `StageData.randomMapObjects` (generated `.tools/vita-offline/content.json`, `catalog.maps.Forest.stages[0]`): 300, 40, 100, 150 (six variants), 100 and 8 objects. Size ranges are 0.75-2.5, 0.75-1.5, 0.75-1.25, 1-7, 1-2 and 0.75-2. The records do not name the prefabs.
- The PC spawner is `RandomObjectSpawner` (0x49C2A0), described in docs/map-generation-determinism.md. Tile prefabs also carry their own decoration, such as ruins and dead trees (docs/runtime-map-structure.md).
- Desert's version is `desert_scenery.c`, its sprites come from `task vita:offline:sprites`, and the per-frame sprite limit is in docs/vita-offline.md.
- The PC pulls the camera in front of terrain. The preview does this on Desert only; see the camera section of docs/vita-offline.md and `camera.c`.

**Still to establish**: which prefab each group is, and whether any of them blocks the player, enemies or shots on the PC.

**Decided, do not reopen**
- Billboards from the user's own install, never in Git or the VPK. Missing art leaves the current look.
- Use the recorded counts and sizes with a separate seeded random stream. Matching each PC position is not a goal.
- If a prop blocks movement on the PC, record it and ask before adding collision, because it changes pathing.
- All three Forest stages use the same code with their own records. The new camera rule is Forest only.

Establish unknown PC values from the pinned build's native code or a measured PC run, and record the source. If sources disagree or a value cannot be found, stop and ask instead of guessing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each Forest Stage 1 prop group is identified, with its blocking behavior and source recorded
- [ ] #2 Props draw at the recorded counts and sizes, and the same seed gives the same props
- [ ] #3 Gameplay results for a seed are identical with and without props
- [ ] #4 With 240 enemies and props on screen the frame stays inside the sprite limit, with the draw counts recorded
- [ ] #5 Camera fixtures, written red first, show the camera stays in front of Forest walls and never changes aim or movement
- [ ] #6 The preview still runs with no prop art installed
- [ ] #7 A patched Vita3K run on a scratch profile shows it working, with harness-assisted steps labeled
- [ ] #8 docs/vita-offline.md describes the new behavior and lists any remaining difference from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
