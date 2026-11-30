---
id: TASK-086.03.14
title: Render the Mountain Pass sky dome and horizon pieces camera-relative
status: Done
assignee: []
created_date: '2026-11-30T22:05:00Z'
updated_date: '2026-11-30T23:02:00Z'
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
modified_files:
  - scripts/kf1_mountain_pass.py
  - scripts/kf1_lighting.py
  - tests/test_kf1_mountain_pass.py
  - tests/test_kf1_lighting.py
  - unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs
  - unity/pack-authoring/Assets/Kf1Surface.shader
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
- [x] #1 The converter exports the sky dome, both horizon haze rings, GUP-OuterTrees, GUP-OuterHill and the valley fog sheets into the kf1 pack with their textures and material behavior, with tests written first.
- [x] #2 The sky pieces follow the camera at runtime on the Mountain Pass level only, and a stock map, Tony and the HUD render unchanged with the rebuilt mod (shader-report and a captured frame as evidence).
- [x] #3 The six poses are re-captured with editor mode off and the upper-region luma and mean color are measured against the guest-native frames inside each active viewport, with the sky-zone fog applied to the sky pieces.
- [x] #4 docs/kf1-mountain-pass.md updates the per-setting table and per-view differences, and no ripped assets, bundles or screenshots are committed.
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
Research findings
- The seven actors (StaticMeshActor287 dome, 3406/3407 haze rings, 3216 OuterTrees, 3229 OuterHill, 2026/2027 valley fog) already reach mesh.json via ACTOR_CLASSES and unpack_map, so the description's "absent from mesh.json" is stale. What is wrong: the five sky-zone pieces are baked at world coordinates (dome spans x -118..-40, z 611..690, about 650 m off-map), and every one is treated as a lit, world-fogged surface (dome OPAQUE, rings and fog sheets MASK) instead of a self-lit sky piece. docs/kf1-mountain-pass.md carries the same stale claim and gets corrected.
- UE2 draws the sky zone with the viewer at the SkyZoneInfo origin and only the view rotation applied, so camera-relative means: geometry baked relative to the sky origin, drawn at the camera position, drawn before everything else, never occluding the world.

Approach
1. Converter (tests first, tests/test_kf1_mountain_pass.py): actors whose Region zone is the SkyZoneInfo are rendered with the sky origin as the origin, into a separate "Sky" node set; their materials get a `sky` flag (plus `selfLit` for AmbientGlow pieces). The two ZoneInfo7 valley fog sheets stay world-placed and take only the `selfLit` flag. Zone and glow come from kf1_lighting.parse_lighting, so the converter and the lighting record agree on which pieces are sky.
2. Shader (Kf1Surface.shader): a `_Kf1Sky` property. Vertex stage keeps the object-to-world rotation and scale, drops its translation and adds _WorldSpaceCameraPos; Queue Background+n, ZWrite Off, ZTest Always so the 40 m dome cannot reject world geometry behind it. Fog is the existing distance term fed the sky-zone fog (RGB 121,114,83, 0 to 77 m), which is correct once positions are camera-relative. Everything is inside the kf1 AssetBundle, so a stock map, Tony and the HUD cannot be reached; no mod C# changes.
3. Pack builder (Kf1MountainPassPack.cs): bind sky fog and no sun on sky materials, skip BindLighting for selfLit materials, set huge mesh bounds on sky meshes so frustum culling cannot drop them (their object-space bounds are off-screen).
4. lighting.json / unity_material_settings: add the sky fog and glow values the builder reads.
5. Verify in the running game: task kf1:pack, task mod:build only if needed (not expected), relaunch, shader-report and material-dump on a stock map for no KF1 shader, six poses with editor off, kf1_lighting.py --compare for upper-region luma and mean color against guest-native.
6. Docs: correct the stale "none reaches mesh.json" text, update the setting table rows (sky-zone fog, sky dome and horizon) and per-view differences with the measured numbers. No ripped assets, bundles or screenshots committed.

Risks
- ZTest Always with ZWrite Off leaves sky pieces ordered by render queue, not depth, so OuterHill/OuterTrees overlap order depends on queue assignment; check against the guest-native upper region.
- AmbientGlow to brightness mapping is fitted from the measured poses, like AMBIENT_FLOOR; it is not in the T3D as a final color.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Done and tested (177 passing in test_kf1_mountain_pass/lighting/pack): converter tags SkyZoneInfo pieces (zone class parsed from Region), bakes them relative to the sky origin into nodes marked sky, flags their materials sky, flags the ZoneInfo7 fog sheets selfLit, keeps separate materials per flag set; lighting record carries sky fog (RGB 121,114,83, 0 to 77 m); KF1 shader pins sky pieces to _WorldSpaceCameraPos on the far plane; builder binds sky fog without sun, selfLit gets world fog without sun, sky meshes get huge bounds. No mod C# change, nothing outside the kf1 bundle touched.

Found in game: queue Background (1000) is painted over by the game's own skybox, which draws after the opaque queue at far-plane depth. Sky now queues at GeometryLast+1+order. With that the dome draws camera-relative overcast sky on the KF1 level.

Six-pose capture (editor off) in .tools/kf1/lighting/kf1shader-sky, measurements in kf1shader-sky.measurements.json. Upper region port/native luma before -> after: spawn 1.33 -> 1.62, road 1.02 -> 1.11, exterior 0.94 -> 1.28, interior 1.03 -> 1.04, trader 1.09 -> 1.09, lake 0.92 -> 1.28. Hue is fixed from cyan (R 0.06 B 0.61) to grey-blue (R 0.49 G 0.53 B 0.53 at lake) but native is warm (R 0.44 G 0.41 B 0.34): the dome texture is cool blue-grey and the sky zone's warm light (ambient hue 30 sat 200) is not applied.

Open: (1) a cyan band at and below the horizon where the game's clear color shows through; the dome rim is about -17 degrees and OuterHill/OuterTrees/fog rings are tiny pieces within 3 m of the camera that do not visibly cover it yet. (2) warm tint and brightness for sky pieces need a fitted constant like AMBIENT_FLOOR. (3) AC2 evidence on a stock map, docs, commit still to do.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Sky-zone pieces now draw camera-relative on the KF1 level only. The converter tags actors whose Region zone is the SkyZoneInfo, bakes them relative to the sky origin into sky nodes with sky-flagged materials, and flags the ZoneInfo7 valley fog sheets selfLit. The KF1 shader pins sky materials to the camera on the far plane with no depth write, queued past the opaque range because the game's own skybox otherwise paints over them; the sky-zone fog (121,114,83, 0 to 77 m) and a fitted warm tint (hue 30 sat 200 shared 50% toward white, scale 0.90) apply to them. Everything is inside the kf1 bundle; no mod C# changed. Stock forest shader-report lists no KF1 shader and its frame (Tony, HUD, stock skybox) is unchanged. Six poses re-shot with editor off: upper-region port/native luma spawn 1.40, road 0.99, exterior 1.09, interior 1.04, trader 1.01, lake 1.08, mean color cyan (0.06,0.49,0.61) to (0.46,0.45,0.34) against native (0.44,0.41,0.34). Task check passes (3235 tests). Known gaps, documented: the stock sea planes show as a cyan band under the horizon, and the horizon rings and fog sheets use a hard mask cutoff where the texture is an alpha gradient.
<!-- SECTION:FINAL_SUMMARY:END -->
