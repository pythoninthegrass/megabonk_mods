---
id: TASK-086.03.18
title: Reproduce the fog that fills the Mountain Pass valley floor
status: To Do
assignee: []
created_date: '2026-12-01T06:03:00Z'
labels:
  - kf1
  - lighting
dependencies:
  - TASK-086.03.16
parent_task_id: TASK-086.03
priority: medium
type: feature
ordinal: 340000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Below the boardwalk at lake the original lifts the whole valley to haze: its 50 to 60 per cent strip of frame height averages RGB 76,70,62 where the port stays at 56,53,44, so the port reads as a dark flat plane. The map's two valley sheets, StaticMeshActor2026 and 2027, are the only candidates and they do not reach there: they span x -365..335, z -337..426, stacked in height from y -1.8 down to -372 m, so their opaque body is underground and only their translucent top 16 texels of GUP-MountainFogRing2's 256-row alpha ramp face the camera. Check whether the original's valley fog is those sheets at a scale the export loses, a level-wide height fog the T3D does not declare, or ZoneInfo7's distance fog applied over a longer range than the port uses. Measure against the native frames before changing the shader. See docs/kf1-mountain-pass.md, "Outstanding differences by view under the KF1 shader".
<!-- SECTION:DESCRIPTION:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
