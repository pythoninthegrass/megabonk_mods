---
id: TASK-086.03.17
title: Give the Mountain Pass sky the original's sun warmth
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
ordinal: 330000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
At lake the port sky is close on brightness (upper-region port/native luma 1.08) and far off on color: the original's haze is warm (r-g about +23) where the port is neutral (+2), and inside its clouds the sun's own glow reaches RGB 245,181,107 while the port's brightest sky pixel sits near 147. The sky rows are one camera-pinned dome skinned GUP-MountainSky, multiplied by one flat _Kf1SkyTint, with no fog because Kf1Surface.shader applies zone fog only inside its if (_Kf1Lighting) block and sky materials never set _Kf1Lighting. SkyZoneInfo1 declares DistanceFogColor=(B=83,G=114,R=121), DistanceFogStart=0, DistanceFogEnd=2000, so the pack record already carries skyFogColor/Start/End and Kf1MountainPassPack binds them for sky pieces, but the shader ignores them. Decide between the sky zone's own distance fog, a sun-direction term from the level's Sunlight beam, and an HDR sun-glow term in the dome skin, and fit the choice against the six poses rather than by eye. See docs/kf1-mountain-pass.md, "The horizon veil that rode on the camera", and its remaining TODO.
<!-- SECTION:DESCRIPTION:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
