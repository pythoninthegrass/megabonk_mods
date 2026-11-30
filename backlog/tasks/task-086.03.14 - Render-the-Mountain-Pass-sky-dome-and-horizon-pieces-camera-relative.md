---
id: TASK-086.03.14
title: Render the Mountain Pass sky dome and horizon pieces camera-relative
status: To Do
assignee: []
created_date: '2026-11-30T22:05:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.08
references:
  - scripts/kf1_mountain_pass.py
  - scripts/kf1_lighting.py
  - unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs
  - unity/pack-authoring/Assets/Kf1Surface.shader
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: medium
ordinal: 318000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The port's sky is the game's flat cyan camera background because the five sky-zone meshes never reach the pack: the dome (HemispheresSM krasnyi_HEM skinned GUP-MountainSky, glow 32), the two Hedgehog_fogring2 horizon haze rings (GUP-MountainFogRing2, glow 170), and the horizon silhouettes GUP-OuterTrees and GUP-OuterHill (cull distance 6000 units). All are exported under .tools/kf1/out/ with textures but are absent from mesh.json. They sit around the sky zone's own origin at Unreal (16894, -2048, -48), which UE2 draws relative to the viewer, so placing them at exported coordinates leaves them about 650 m off-map. Every sky row in the six-pose comparison is wrong in hue (cyan against warm hazy overcast with a sunset glow) and the valley-floor fog sheets (two Hedgehog_fogring2 in ZoneInfo7 at Unreal Z -1839, glow 150) are also missing. Needs an export leg that puts the pieces into the pack and a camera-relative placement that follows the viewer, applied only on the KF1 level so other maps and the HUD are unaffected. Sky-zone fog (RGB 121,114,83, 0 to 77 m) belongs to these pieces. See docs/kf1-mountain-pass.md, sections "The lighting the level asks for" and "Outstanding differences by view under the KF1 shader".
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The converter exports the sky dome, both horizon haze rings, GUP-OuterTrees, GUP-OuterHill and the valley fog sheets into the kf1 pack with their textures and material behavior, with tests written first.
- [ ] #2 The sky pieces follow the camera at runtime on the Mountain Pass level only, and a stock map, Tony and the HUD render unchanged with the rebuilt mod (shader-report and a captured frame as evidence).
- [ ] #3 The six poses are re-captured with editor mode off and the upper-region luma and mean color are measured against the guest-native frames inside each active viewport, with the sky-zone fog applied to the sky pieces.
- [ ] #4 docs/kf1-mountain-pass.md updates the per-setting table and per-view differences, and no ripped assets, bundles or screenshots are committed.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
