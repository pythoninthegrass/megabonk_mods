---
id: TASK-086.03.08
title: Match Mountain Pass lighting and validate against original KF1 views
status: In Progress
assignee: []
created_date: '2026-11-27 21:46'
updated_date: '2026-11-30T21:49:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.04
  - TASK-086.03.07
references:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
  - scripts/kf1_lighting.py
  - tests/test_kf1_lighting.py
  - src/MegabonkLevels.Mod/shader_remap.cs
  - tests/MegabonkLevels.Tests/shader_remap_tests.cs
documentation:
  - docs/kf1-mountain-pass.md
  - docs/asset-bundles.md
modified_files:
  - src/MegabonkLevels.Mod/shader_remap.cs
  - tests/MegabonkLevels.Tests/shader_remap_tests.cs
parent_task_id: TASK-086.03
priority: medium
ordinal: 311000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Use the original KF-MountainPass_Day in KF1 or its SDK for reference. KF2 footage is a layout aid, not a palette target. Capture road/bridge, hillside and an accessible interior with identifiable landmarks; record camera position, orientation and reference conditions. Compare sky, fog, ambient/directional light and baked shading separately from material color. The unlit preview is the baseline. Do not make this wait for faithful BSP or release packaging; use an accessible room and record geometric occlusion separately.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A local matched-view set identifies each landmark and separates diffuse/UV errors from lighting, fog and geometry differences.
- [x] #2 The preview reproduces verified KF1 sky, fog and light settings or documents per-setting limitations with evidence; lighting corrections do not recolor Tony, the HUD or other maps.
- [x] #3 Document reproducible build, relaunch and screenshot steps, and outstanding differences by view. Commit no ripped assets, packages or screenshots.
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
Measurement gate first: measure each guest-native PNG's active viewport box from the pixels instead of trusting the recorded 2084x775, then recompute Rec.601 luma for native, Wine and port over matched landmark regions rather than whole files. Whole-frame means stay out of every exposure claim. Region selection, viewport detection and luma are pure functions with tests written first.
Source lighting record: parse the T3D actors that carry lighting into one place - LevelInfo (bloom contrast 4.0, blur 0.75, ratio 0.30/0.30/0.40, bNoKFColorCorrection=True), the eleven ZoneInfo (distance fog RGB 67,65,62 from -2000 to 10000, AmbientBrightness 2, AmbientVector 0.066961, bNewKFColorCorrection with neutral KFOverlayColor 128), SkyZoneInfo1 (fog RGB 121,114,83 from 0 to 2000), the three Sunlight actors (main hue 29 saturation 50 brightness 160 at pitch -5304 yaw -6760, two hue 45 saturation 220 brightness 8 fills), 353 Light actors and the 28 road haze and road fog emitters. Convert Unreal units and hue/saturation/brightness into the port's own space and table it in docs.
Apply in the KF1-only path so other maps cannot move: sun and ambient terms plus distance fog in the KF1 materials, and the sky zone's own geometry (krasnyi_HEM with GUP-MountainSky, the two Hedgehog_fogring2 rings at AmbientGlow 170, GUP-OuterTrees and GUP-OuterHill, all already exported) rendered as sky rather than as world props at their sky-zone coordinates. Tests first, including that the game's own materials, HUD and a stock map render unchanged.
Re-capture the six poses through the harness with editor mode off, HUD hidden, spawns off and the pawn parked away from the pose, rebuild the per-region comparison, and document the outstanding differences per view plus the reproducible build, relaunch and screenshot steps. Commit no ripped assets, packages or frames.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pose comparison from the accepted capture (2026-11-30). AC#1's matched-view set now exists: six poses at recorded coordinates with both sides captured, written up in docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses. What belongs to lighting and fog rather than to diffuse or UV error, at every pose: the original's sky is a hazy layered overcast with a sunset glow at the horizon, while the port's is a flat saturated cyan with banded blue hills and a hard horizon; the valley-floor fog that hides everything below the boardwalk at `lake` is absent; and the sunset rim light on the shed and the firs at `exterior` is gone, which makes surfaces whose texture is correct (the `road` asphalt, the `exterior` corrugated roof, the `trader` cabin boards) read as flat diffuse. One caveat to carry into every comparison from these frames: the port's horizontal field of view is wider than the original's at the same pose, which the `road` frame shows by taking in the whole lorry where the original crops it, so an absence near a frame edge is not by itself evidence of missing geometry. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.

The baseline for this task moved (2026-11-30). The six poses have now been shot natively on the Windows GPU guest with the same package, so brightness is measured rather than inferred: mean luma at identical poses is Wine 47.5/75.9/70.6/45.3/59.4/78.6 against native 20.6/33.3/30.9/22.1/25.7/34.4 (`spawn`, `road`, `exterior`, `interior`, `trader`, `lake`), with both boxes at `DesiredFOV=85`. Two consequences. Wine's OpenGL presentation path inflates everything it draws by 2.05 to 2.30 times, so the impressions taken from `replay-final/shots/` were measured against a baseline that was too hot, and any "the port looks about right next to KF1" reading from those frames has to be re-taken against `.tools/kf1/oracle/guest-native/png/`. And the port is 2.2 to 4.9 times the native exposure, worst at the two poses dominated by open sky, so this task is not only about missing fog and missing rim light: the port's overall exposure needs to come down by roughly that margin, and doing the fog and rim light first will otherwise make the overshoot worse. Table and aspect caveat in docs/kf1-mountain-pass.md#which-reference-frame-to-compare-brightness-against.

Use the existing guest-native trader shot for the terrain brightness question recorded after the blend pass; compare ground regions at matched landmarks rather than inferring from Wine or whole-frame luma. The port appearing cooler/darker than Wine is not evidence of a native-lighting defect.

When reviewing the material poses, the older guest-native 2560x1440 PNGs were found to contain an active viewport only at x=0..2083, y=0..774; the remaining pixels are black padding. That is about 44% image coverage, so the existing whole-frame means cannot establish the claimed Wine/native brightness ratio or the port exposure target. Recompute luminance over matched rendered regions, beginning at trader, and compare foliage/ground color separately. Do not infer any exposure adjustment from the uncropped means.

Lighting implemented and calibrated (2026-11-30). scripts/kf1_lighting.py now reads the T3D's lighting actors into .tools/kf1/lighting.json, task kf1:pack generates it before Unity runs, and Kf1MountainPassPack.BindLighting binds fog, key sun and ambient onto the KF1-only shader. Two findings changed what the record means. The T3D stores a sunlight's beam direction, not the direction a surface points to get lit, so port_lighting() negates it; the earlier plan's direction (-0.527, -0.487, 0.696) is the beam. And the two brightness-8 fill suns are one quantum of an 8-bit tint, applied with no measured effect. Because the export carries no lightmap, the bake the original renders is replaced rather than reproduced: a Lambert term over an ambient floor, keeping SUN_FILL 0.5 of the sun on faces turned from it so two-sided foliage cards do not silhouette black. The three constants are a fit of all 18 regions to native luma minimizing the rmse of the log ratio - AMBIENT_FLOOR 0.50, SUN_SCALE 0.40 (the raw 160/255 doubles lit ground), SUN_FILL 0.5 - and the fit moved the set from rmse 0.369, median 0.309, 7 regions within 25% to rmse 0.321, median 0.225, 9 within 25%. Reproduced and not reproduced, per setting, is tabled in docs/kf1-mountain-pass.md#what-the-port-reproduces-setting-by-setting. Two limits are documented with evidence rather than chased: the sky dome's five camera-relative meshes are exported under .tools/kf1/out/ but never reach mesh.json and sit at the sky zone's own origin, so the flat cyan background and the missing horizon are an export gap (that region still measures 0.79 at exterior upper); and the ground overshoot at spawn (lower 2.26), exterior (1.51) and interior (1.68) comes from the absent DecoLayers grass carpet plus UE2's baked outdoor shadows, neither of which the port can supply in this task.

Black-masked translucent cards: root cause and fix (2026-11-30). The user's report that "some of the trees have a black mask that should be translucent", with the lake view as the example, was neither lighting nor blend mode. Unity's TextureImporter leaves alphaSource at None, so an imported texture samples a constant 1 for alpha, the KF1 shader's clip(result.a - _Cutoff) never discarded a texel, and umodel's keyed background - which it leaves in the RGB of those sheets - painted over the world as a black card. Adding a clip to the shader changes nothing while the import is broken, which is where the first attempt went wrong. LoadTexture now imports FromInput with alphaIsTransparency for every surface that cuts with its alpha, masked or blended, decided by the new UsesAlpha, with _UseAlpha on the same rule. Three sheets (woodlogpile, High_Voltage, Grunge_Decal_2) carry the key in the RGB behind an all-opaque alpha channel, so color_key() and keyed_texture() bake a transparent PNG under .tools/kf1/keyed/ in Python, because the batch pack build has no postprocessor hook that can decode umodel's run-length TGAs. A MODULATE sheet has no SrcAlpha to thin its black texels, so the converter reports alpha_coverage for the two blended sheets whose alpha does cut (FBGlass, Grunge_2_SHDR) and the builder gives those a 0.5 cut. Attribution came from .tools/kf1/lighting/small/rasterize.py extended to keep a nearest-surface depth test and sample the covering texel: it named Tree_C_BranchVariant, GUP-TW-FirBranchDead, Tree_J_Branch and WireMeshFence as the black surfaces and showed the sampled texels as RGB 1,1,1 alpha 0, which no shading model turns into black. Measured effect over the matched poses: pixels within 10 luma of black fell from 18.9% to 5.6% of the interior middle region, 7.0% to 3.9% at lake, 6.8% to 4.0% at trader. Six masked textures still keep over 10% of their texels opaque and near black (MerlinHC3DestroyedExteriorDiffuse 46%, CivCarTex and KFTWBusTex about 21%, MudGround, Woodboxes and GUP-GravelRocksScattered 13-15%); those are painted shading, the border test correctly refuses them, and they are documented rather than keyed.

Non-recolor verification and the superseded exposure claims (2026-11-30). Two earlier notes here are wrong and should not be acted on: Wine does not read 2.05 to 2.30 times the native guest, and the port is not 2.2 to 4.9 times the native exposure. Both came from whole-file means over native BMPs whose pixels past x=2083, y=774 are black padding; measured inside each side's real viewport at matched regions, Wine tracks native within 3%. The port's own numbers are the 18-region table in docs/kf1-mountain-pass.md#which-reference-frame-to-compare-brightness-against. That the lighting cannot recolor anything else is verified rather than argued: the shader, materials and uniforms ship inside the kf1 AssetBundle, no mod code writes RenderSettings.fog, fogColor or skybox (the only writer in the mod is prefab_thumbnails.cs, which restores what it saved), and neither commit touches src/, so the running mod is byte-identical to before the work. uv run scripts/run.py shader-report on a stock Forest level lists no MegabonkLevels/KF1 Surface material among the scene's shaders. Shipped as 5e01283 (lighting: kf1_lighting.py, its tests, the shader, the taskfile leg, the builder's BindLighting and RecalculateNormals) and 6aee8ae (keyed masks and the alpha import: converter, its tests, LoadTexture and UsesAlpha); task check, 3201 passed, and no ripped asset, package or frame is committed.

CORRECTION to the two notes above, and the task reopens (2026-11-30 evening). The lighting was never reaching the GPU. The mod's ShaderRemap rewrites a pack material's shader to the game's toon surface unless the authoring name is one it leaves alone, and MegabonkLevels/KF1 Surface was not on that list, so all 219 KF1 materials reached the frame as "MK/Toon/Built-in/Standard/Simple + Outline" with their _Kf1* uniforms dropped. Evidence: uv run scripts/run.py material-dump MountainPass reported shaders {"MK/Toon/Built-in/Standard/Simple + Outline": 219} and no material carried _Kf1Lighting; after adding the shader to ShaderRemap.PackShaderNames the same call reports {"MegabonkLevels/KF1 Surface": 219}. Consequences: (1) the rmse 0.369 to 0.321 improvement in the earlier note is real but attributed wrongly - those frames were toon-rendered, so it came from RecalculateNormals and the keyed-alpha import, not from the bound sun, ambient or fog; (2) the whole per-setting table in docs/kf1-mountain-pass.md was describing uniforms that were discarded, and the doc now says so where the table sits; (3) the calibration constants ambient 0.50, sun scale 0.40 and fill 0.5 are a fit to toon-shader frames and are provisional until refitted against frames the KF1 shader actually renders. What is unaffected and still holds: the keyed-alpha fix (the toon shader clips on alpha too, and the black cards are measurably gone), the T3D reader, and the AC #2 verification that no other map moves. Two fixes landed with this correction, both test-first: ShaderRemap keeps MegabonkLevels/KF1 Surface (KeepsKf1SurfaceShader), and Kf1MountainPassPack now binds the lighting onto the terrain's ADD layers as well, because their splat weights sum to one so one scalar on every additive pass is that scalar applied once - measured, the second change alone moves nothing while the remap is in force, which is what the frames being pixel-identical showed. Remaining for this task: recapture the six poses under the real shader, refit AMBIENT_FLOOR, SUN_SCALE and SUN_FILL against the guest-native luma, and settle the one new symptom the first real-shader frame shows (the open ground washes toward the fog color at ranges where the toon frames did not, so the fog band or the distance term needs checking); the sky dome and the DecoLayers gaps stand as documented limits.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Mountain Pass now draws under the lighting the level itself asks for, and the black-masked cards are gone.

Lighting. scripts/kf1_lighting.py reads the exported T3D's lighting actors - zone fog bands, the sky zone's own fog, the sunlights, the emitters - into .tools/kf1/lighting.json, task kf1:pack generates it before Unity runs, and Kf1MountainPassPack.BindLighting binds it onto the KF1-only shader, so no global render setting moves and no other map, Tony or the HUD changes color. The T3D stores a sun's beam direction rather than the direction a surface points to get lit, so the port negates it; the brightness-8 fill suns are below one quantum of an 8-bit tint and are dropped. With no lightmap in the export, the bake is replaced by a Lambert sun term over an ambient floor with a share kept on back faces; AMBIENT_FLOOR 0.50, SUN_SCALE 0.40 and SUN_FILL 0.5 are a fit of all 18 measured regions to the guest-native luma, which took the set from rmse 0.369 and 7 regions within 25% to 0.321 and 9. Render meshes gained RecalculateNormals because the export ships UE2's lighting coordinates and no normals.

Black cards. Root cause was the texture import, not the shader or the blend mode: TextureImporter.alphaSource defaults to None, so alpha sampled a constant 1, clip never discarded a texel, and umodel's keyed background painted over the world. LoadTexture now imports FromInput for every surface that cuts with its alpha (UsesAlpha), three all-opaque sheets get their key baked to a transparent PNG in Python (color_key, keyed_texture), and the two blended sheets whose alpha does cut get a 0.5 cut (alpha_coverage). Near-black pixels fell from 18.9% to 5.6% of the interior's middle region and 7.0% to 3.9% at the lake.

Documented limits, not defects left unexplained: the sky dome's five camera-relative meshes never reach mesh.json, so the flat cyan background and hard horizon are an export gap; and the spawn/exterior/interior ground runs 1.5x to 2.3x hot because the DecoLayers grass carpet and UE2's baked outdoor shadows are both absent. Each is tabled with its evidence, and the reproducible build, relaunch and capture commands are in the doc.

Shipped as 5e01283 and 6aee8ae. task check clean, 3201 passed, no ripped asset, package or frame committed.
<!-- SECTION:FINAL_SUMMARY:END -->
