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
Below the boardwalk at lake the original lifts the whole valley to a flat pale sheet: over the left wedge, azimuth -38 to -12 degrees, that veil is the zone fog color RGB 67, 65, 62 multiplied by a gain uniform across the three channels to within 0.01, 1.46 at -1 to -2 degrees below the horizontal, 1.44 at -3 to -4.5, 1.39 at -6 to -7.5 and 1.28 at -7.5 to -9, with a per-pixel standard deviation of 0.0 to 0.5 in the top two bands that rises to 24 only where the terrain enters. No mix of terrain textures holds a channel gain that flat, so it is a self-lit sheet carrying the fog color's own hue well above the fog color. The port has nothing over those rays: its gains there run 0.93, 0.90 and 0.69, non-uniform with blue furthest behind, which is the valley's own terrain with the fog part-applied. The zone fog is not the missing term. It is declared identically in all eleven ZoneInfo actors and the shader applies it as authored through saturate((distance - start) / (end - start)) over -77 to 385 m, so the original must be adding light on top of the fog there, and the level's account for that light is AmbientGlow: 150 of 255 on each of the two valley sheets StaticMeshActor2026 and 2027, 170 on the horizon haze rings, 32 on the sky dome. UE2 has two independent self-lit sources and the port implements one: a material's SelfIllumination texture reaches the shader as _EmissionTex behind _HasEmission, while the actor's AmbientGlow scalar is read by kf1_lighting.py for reporting and bound by nothing, so these sheets, which have no SelfIllumination texture, draw at their diffuse times the fog color and nothing more. The other candidates were excluded on the export, not by impression: no DistanceFogMode or DistanceFogDensity is declared for any zone, no post-process fog property name exists in the export tables of the 19 .u packages on the player box, and of the 30 KFSmoke haze emitters 15 sit behind the lake camera, 14 outside its 85 degree wedge, and Emitter27 alone inside it at 108 m ahead, past its own 115 m cull distance. Two things to settle before choosing a model: whether UE2 reaches those luma values by adding the glow directly or by blooming it through the LevelInfo0 pass (blur 0.75, ratio 0.30), and whether the sheets' 256-row alpha ramp does the vertical falloff on its own or the geometry is needed too, since the sheet bodies run from 1.8 m below the lake surface down to -372 m. Measure against the native frames before changing the shader. See docs/kf1-mountain-pass.md, "The lighting the level asks for".
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The converter records `AmbientGlow` for every pack mesh that declares one, with the two valley sheets and the horizon haze rings carrying their authored 150 and 170
- [ ] #2 The pack builder binds that value to the built material so a glowing sheet draws lit rather than at texture times fog color
- [ ] #3 Tests assert the parsed glow values and the property or keyword that carries them into the material
- [ ] #4 Over the `lake` left wedge, azimuth -38 to -12 degrees, the port's veil from -1 to -9 degrees below the horizontal reaches the original's band: per-channel gain over the fog color between 1.28 and 1.46, the three channels agreeing to within 0.05, and a per-pixel standard deviation no higher than the original's in the same bands
- [ ] #5 The near field is held: the deck and pier bands at `lake` do not move, so the lift is the veil and not a global brightening
- [ ] #6 The zone fog color and range are unchanged, and stock materials and stock maps are unaffected
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
