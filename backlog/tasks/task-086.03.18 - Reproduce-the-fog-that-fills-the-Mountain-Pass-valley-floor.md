---
id: TASK-086.03.18
title: Reproduce the fog that fills the Mountain Pass valley floor
status: In Progress
assignee: []
created_date: '2026-12-01T06:03:00Z'
updated_date: '2026-12-01T21:03:00Z'
labels:
  - kf1
  - lighting
dependencies:
  - TASK-086.03.16
  - TASK-086.03.22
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
- [ ] #2 The pack builder binds that value to the built material so a glowing sheet draws lit rather than at texture times fog color
- [x] #3 Tests assert the parsed glow values and the property or keyword that carries them into the material
- [ ] #4 Over the `lake` left wedge, azimuth -38 to -12 degrees, the port's veil from -1 to -9 degrees below the horizontal reaches the original's band: per-channel gain over the fog color between 1.28 and 1.46, the three channels agreeing to within 0.05, and a per-pixel standard deviation no higher than the original's in the same bands
- [ ] #5 The near field is held: the deck and pier bands at `lake` do not move, so the lift is the veil and not a global brightening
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
<!-- SECTION:NOTES:END -->
