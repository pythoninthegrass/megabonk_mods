---
id: TASK-086.03.18
title: Reproduce the fog that fills the Mountain Pass valley floor
status: In Progress
assignee: []
created_date: '2026-12-01T06:03:00Z'
updated_date: '2026-12-02T06:49:00Z'
labels:
  - kf1
  - lighting
dependencies:
  - TASK-086.03.16
  - TASK-086.03.22
references:
  - TASK-086.03.25
modified_files:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_lighting.py
  - tests/test_kf1_mountain_pass.py
  - unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs
  - unity/pack-authoring/Assets/Kf1Surface.shader
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: medium
type: feature
ordinal: 340000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Below the boardwalk at lake the original lifts the whole valley to a flat pale sheet: over the left wedge, azimuth -38 to -12 degrees, that veil is the zone fog color RGB 67, 65, 62 multiplied by a gain uniform across the three channels to within 0.01, 1.46 at -1 to -2 degrees below the horizontal, 1.44 at -3 to -4.5, 1.39 at -6 to -7.5 and 1.28 at -7.5 to -9, with a per-pixel standard deviation of 0.0 to 0.5 in the top two bands that rises to 24 only where the terrain enters. No mix of terrain textures holds a channel gain that flat, so it is a self-lit sheet carrying the fog color's own hue well above the fog color. The port has nothing over those rays: its gains there run 0.93, 0.90 and 0.69, non-uniform with blue furthest behind, which is the valley's own terrain with the fog part-applied. The zone fog is not the missing term. It is declared identically in all eleven ZoneInfo actors and the shader applies it as authored through saturate((distance - start) / (end - start)) over -77 to 385 m, so the original must be adding light on top of the fog there, and the level's account for that light is AmbientGlow: 150 of 255 on each of the two valley sheets StaticMeshActor2026 and 2027, 170 on the horizon haze rings, 32 on the sky dome. UE2 has two independent self-lit sources and the port implements one: a material's SelfIllumination texture reaches the shader as _EmissionTex behind _HasEmission, while the actor's AmbientGlow scalar is read by kf1_lighting.py for reporting and bound by nothing, so these sheets, which have no SelfIllumination texture, draw at their diffuse times the fog color and nothing more. The other candidates were excluded on the export, not by impression: no DistanceFogMode or DistanceFogDensity is declared for any zone, no post-process fog property name exists in the export tables of the 19 .u packages on the player box, and of the 30 KFSmoke haze emitters 15 sit behind the lake camera, 14 outside its 85 degree wedge, and Emitter27 alone inside it at 108 m ahead, past its own 115 m cull distance. Two things to settle before choosing a model: whether UE2 reaches those luma values by adding the glow directly or by blooming it through the LevelInfo0 pass (blur 0.75, ratio 0.30), and whether the sheets' 256-row alpha ramp does the vertical falloff on its own or the geometry is needed too, since the sheet bodies run from 1.8 m below the lake surface down to -372 m. Measure against the native frames before changing the shader. See docs/kf1-mountain-pass.md, "The lighting the level asks for".
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The converter records `AmbientGlow` for every pack mesh that declares one, with the two valley sheets and the horizon haze rings carrying their authored 150 and 170
- [x] #2 Reproduce the native sky-zone backdrop contribution to the Mountain Pass veil. Preserve the pack’s authored AmbientGlow binding and keep the backdrop behind the world geometry.
- [x] #3 Tests assert the parsed glow values and the property or keyword that carries them into the material
- [ ] #4 Over the `lake` left wedge, azimuth -38 to -12 degrees, the port's veil from -1 to -9 degrees below the horizontal reaches the original's band: per-channel gain over the fog color between 1.28 and 1.46, the three channels agreeing to within 0.05, and a per-pixel standard deviation no higher than the original's in the same bands
- [x] #5 The near field is held: the deck and pier bands at `lake` do not move, so the lift is the veil and not a global brightening
- [x] #6 The zone fog color and range are unchanged, and stock materials and stock maps are unaffected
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
1. Measure the active native and port lake viewports by matched rays, and intersect those rays against the exported rings to verify which bands AmbientGlow can reach before editing the shader.
2. Add failing converter and material binding tests, then carry the authored byte through the mesh material spec, including it in material deduplication. Keep the existing zone fog and stock render path intact.
3. Build and capture the KF1 bundle to check the contribution of the glow, the deck and pier, and the stock map. Document measured limits of the result and check off only verified criteria.

Before a shading change, confirm the map-wide terrain visibility change is in scope. A render-only trial should apply the exported bitmap to terrain and its decoration, then test world and camera-relative rings at the matched lake pose. Verify the six reference poses and near field before changing collision or placement.

Terrain rendering and decoration coverage are tracked separately in TASK-086.03.22. Resume ring placement, glow isolation, and matched veil/near-field verification after it provides a terrain render that honors the authored visibility mask.

With terrain visibility fixed, remeasure all four lake wedge bands using current camera records, and trace exact perspective rays through the generated mesh. Confirm which surfaces can contribute (including the sky backdrop) before using controlled KF1 and port captures to isolate the cause. Preserve the near field and authored zone fog; no global exposure fit.

The approved visible criterion now targets the native backdrop. Isolate individual sky actors with a positive control that removes their rendered geometry, then choose the smallest port rendering change supported by the captures. Write a failing regression test before production changes; build and capture the current lake pose, check the veil and unchanged deck/pier and sky, and compare all six poses and stock isolation before claiming parity.

Restore the confirmed lower ring as a camera-relative alpha backdrop using its exported positions and texture. Use the measured approximately 2× diffuse response in display RGB and bind the existing sky-zone fog; leave the world rings and the dome’s sun tint alone. Verify the new material draws after the dome at far depth without writing depth.

Use the isolated world-sheet captures to match the veil where the sheets overlap the restored sky ring. Apply the 4× linear diffuse gain to both fog layers and the measured approximately 2.2× linear fog-color gain only to the self-lit world sheets. Keep the original fog uniforms, geometry, alpha ramps and ordinary materials unchanged. Rebuild and measure the same ray mask and near-field samples.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Measured the native lake frame using the active 2084×775 viewport and an 85° horizontal FOV: the −38° to −12° wedge at −2° to −1° averages RGB 98/97/92, with per-channel standard deviation ≤0.02. The current port averages 61.3/57.9/43.0 across those rays.

In the exported geometry neither world ring intersects the central −25°/−1.5° ray. At −3.75°, −6.75° and −8.25°, actor 2026 intersects at 128–129 m and is occluded by terrain at 83.5–84.7 m. The sky-zone actor 3407 intersects all four rays when rendered camera-relative, but it is excluded by the size gate and would also be occluded by the port terrain depth. The T3D's sparse QuadVisibilityBitmap omits all sampled cells covering these rays; the converter currently draws every quad. Verify this distinct occlusion issue before fitting glow.

Failing tests were added and then passed for actor parsing, material cache identity and the normalized material binding. The generated mesh document has both world sheets at 150, both sky-zone rings at 170, the dome at 32, and 1,028 mesh primitives total with authored glow. The shader property is bound but deliberately has no visual model pending the occlusion and original ring visibility checks.

Committed the verified plumbing as 07a8330. task check passed (3,280 Python tests passed, one skipped, one expected failure); all 194 KF1 converter and lighting tests passed. Unity built both bundles and serialized 0.5882353 on both valley rings, 0.6666667 on both sky-zone rings, and 0.1254902 on the dome. The Windows pack is installed locally.

The direct interpretation of the export bitmap (one bit per heightmap sample, omitted words zero) retains 28,056 of 65,025 render quads. Applying that contract is a map-wide terrain rendering change, so it needs a scope decision before modifying production. Keep the glow and parity criteria open.

After installing the rebuilt bundle, a fresh lake capture left the upper veil at RGB 61.30/57.94/42.97 (before: 61.46/57.96/42.97). Sampled deck pixels moved by 0.47 RGB units on average, with a maximum of 3; this validates the binding-only build, not near-field parity of a future veil fix. The running stock forest shader report contained no KF1 shader. The authored fog remains RGB 67/65/62, −77 to 385 m.

A local UnrealScript ring ablation compiled, but the D3DDrv Wine launch stopped at engine initialization before reaching the map in two isolated-prefix attempts, including one with Megabonk stopped and a fresh prefix. There is no controlled original-game result yet for the world-ring, sky-ring or AmbientGlow toggles. Do not infer glow or bloom behavior from those attempts.

After the terrain visibility fix, the current port’s upper lake wedge measures RGB 173.70/121.12/88.83 with per-channel standard deviations 40.30/16.87/11.48, versus native 98.00/97.00/91.85 and 0.00/0.00/0.35, using the recorded camera projections. Exact intersections put the dome behind all 70 upper-band samples, with no world-ring hits; the second band intersects world ring 2026 on 61 of 70 rays. A controlled native repeat with ring, dome, and zone fog toggles is running on the GPU guest. No pack or shader change yet.

Two native Direct3D ablation runs captured 16 logged shots at exactly the requested lake pose (loc -2750/4700/60, yaw 32768, pitch 0); local artifacts are under .tools/kf1/oracle/fog-ablation/{extended,sky}/. Use the warmed-up repeat controls: first shot darkens the whole frame by roughly two RGB units. Zeroing glow on all four rings exactly matches the warmed-up upper band. Disabling or recoloring ZoneInfo7 changes the deck and lower wedge while leaving the upper band unchanged. Changing SkyZoneInfo1 fog red from 121 to 230 lifts the upper RGB red from 98 to 101 and open-sky red from 122.97 to 184.93. Shrinking and hiding all five sky-zone actors gives upper veil and sky both RGB 92/86/63, with sampled deck and pier unchanged. The native upper veil belongs to the backdrop draw; this group toggle does not distinguish which actor produces it.

The current acceptance criterion for visible ring AmbientGlow embeds an unsupported implementation assumption. Recommend replacing it with reproducing the native sky-zone backdrop contribution, retaining the authored glow binding and unchanged world fog, and comparing veil-only samples separately from terrain and boardwalk pixels in the lower bands. Await scope confirmation before changing criteria or production shading. Updated the Mountain Pass docs with the measured evidence.

Actor isolation using both bHidden and SetDrawScale(0.001) identified StaticMeshActor3407. Removing only that actor makes the warmed-up upper veil fall from 98/97/92 to 4/4/3, leaving the sampled deck and pier pixels identical. Removing actor 3406 or the dome leaves that band unchanged. The 3407 ring intersects the upper sample rays at 1.2–1.5 m axial depth; the source texture is RGB 49/48/46 and alpha is 255 on those rays. Native with sky fog disabled is RGB 97/95/91, consistent with doubling the captured diffuse RGB before sky-zone fog.

The initial port build restored the ring’s placement and left deck/pier changes at capture noise (0.45/0.50 RGB units mean), but the shader color-space branch yielded upper RGB 72/70/66. The game samples this bundle’s texture in linear light; a rebuild uses 4× linear diffuse, equivalent to the measured 2× display RGB on the ring texture. Native world/sky two-layer controls also show both world rings leave the upper band untouched and darken the lower veil by less than one RGB unit with the sky ring present; by difference their estimated foreground is about RGB 97/95/91 in the lower two bands. Use that as a reference if the lower bands remain too dark.

The rebuilt Windows pack with 4× linear diffuse renders the native backdrop geometry: 3,255 upper rays average RGB 98.87/96.33/92.10 versus native 98.00/97.00/91.85; mean absolute channel error is 0.67 (was 36.60). The deck and pier differ by 0.48 and 0.50 RGB units on average between port captures, with maxima of 2 and 4 and unchanged geometry. The six matched poses were captured; middle luma ratio moves 1.12 to 1.03 at lake and 1.13 to 1.08 at exterior. The stock forest shader report contains no KF1 Surface shader. Artifacts: .tools/kf1/lighting/kf1shader-sky-ring-linear/. In the deepest two bands, native ring-affected rays average about RGB 98/95/91; port averages 74/72/68 and 68/66/63. Keep the full-wedge criterion open during world-sheet investigation.

Four-way native controls separated the two layers. In the deepest bands the world-sheet foreground is about RGB 95/94/90 with outdoor fog disabled and 97/95/91 with the authored fog; raising the fog red byte from 67 to 150 raises the recovered foreground's red to about 150 while green and blue stay unchanged. That supports a boosted fog endpoint on those self-lit sheets, not a new global distance fog value or an additive glow.

Built Windows and Linux bundles and installed the Windows pack for live verification. Across the four native-ablation-selected bands, mean absolute RGB errors fall from 36.60/30.74/23.27/26.66 to 0.68/0.59/5.17/5.19. Exact port rays trace the lower residual to opaque GUP-ViewpointPlatform (StaticMeshActor2421): 171 of 2,002 and 117 of 1,290 native veil rays intersect its mesh in the deeper bands. Excluding those intersections gives 0.53 and 0.38 RGB units of error on shared veil rays. Port deck/pier differences average 0.47/0.49 units. Re-shot six matched poses, confirmed stock forest does not load the KF1 shader, and passed task check (2,949 .NET and 3,317 Python passes; one skip and one expected failure). The full-wedge criterion remains open: the native backdrop alone reaches a gain of 1.49 and the port's platform coverage raises the full-band variance. A platform silhouette change is outside the current veil work; seek approval before revising the criterion or filing related geometry work.
<!-- SECTION:NOTES:END -->

## Comments

<!-- COMMENTS:BEGIN -->
created: 2026-12-02T06:49:00Z

---

Manual Mountain Pass playtest: shrines appear light blue/cyan at long horizontal and vertical distances and return to their normal color up close. This is a diagnostic cross-reference for world/object fog; it does not measure the native KF1 lake wedge or establish a failure of AC #4. Keep the authored zone fog and the existing lake-wedge criteria unchanged.

---
<!-- COMMENTS:END -->
