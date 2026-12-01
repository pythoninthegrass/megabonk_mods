---
id: TASK-086.03.20
title: >-
  Stop the Mountain Pass ground from painting flat black where another terrain
  layer covers it
status: Done
assignee: []
created_date: '2026-12-01T18:04:00Z'
updated_date: '2026-12-01T18:51:00Z'
labels:
  - level
  - kf1
dependencies: []
modified_files:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: medium
ordinal: 342000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Around the crashed helicopter the ground carries flat black quads and black panels lying in the grass, and a player meets them at the spawn. Rasterizing the same pose names the surface: the front-most geometry at those pixels is the base terrain layer carrying a vertex colour of about 8 of 255, that is its own coverage weight, so where a later layer claims the ground the base is drawn black and the layer above it adds nothing where its own texels are dark. The original draws the base at full brightness and adds the later layers over it, so the black is the port's, not the map's. The weight currently normalizes the layers to sum to one, which is what leaves the base at zero.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A capture at the helicopter spawn contains no contiguous ground region darker than luma 32: nothing that reads as a black card lying in the grass
- [x] #2 A test pins the base layer's coverage weight so the base terrain pass can never be drawn from a near-black vertex colour
- [x] #3 Layers that paint over the base still read as their own texture rather than as a brightened base, checked at the poses where they currently cover ground
- [x] #4 The keyed foliage sheet that also draws black at the same pose, opaque in the export while its texture carries an alpha key, is recorded with its own follow-up work
- [x] #5 Python tests cover the coverage rule and task check passes
- [x] #6 docs/kf1-mountain-pass.md records why the base layer is not multiplied by its own coverage, with the measured state before and after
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
## Where the black comes from

- Rasterizing `mesh.json` through the verified spawn pose and masking the near-black pixels of a capture names the front-most surface: the terrain layers, with their splat weight in the vertex colour reading about 8 of 255 while their texture texels there are ordinary brown. Peeling the layers off shows the same picture for each: earth_1051 8, grass_2589 8, MudGround 5.
- The map declares Layers(0,1,2,3,4,6,7) in `export/KF-MountainPass.t3d` (no slot 5). The port renumbers contiguously, so its slot 5 is the map's Layers(6): texture `KF-MountainPass.GUP-MountainGrass` with `AlphaMap=KF-MountainPass.Main_DecoGrass`, UScale 1.0. The next layer paints `Main_DecoGrass` itself as a texture, which `paintable_layers` correctly rejects as decoration.
- `terrain_layer_weights` walked the slots from the highest down, each taking its mask times what `remaining` left, then divided every sample by its total. A plateau of 253 in the top slot therefore left the ground slot about 0.008, the vertex colour of 8 of 255 the rasterizer measured on the black quads.

## Ruled out

- The mask channel census first raised `mask_summary` reading the wrong channel as a suspect. It does not: every `Main_*` AlphaMap is flat grey in colour and carries its weight in alpha, and the coverages are genuine (`Main_Dirt` fully on, `Main_DecoGrass` 0.54 with 0.43 fully off). Step 2 of the original plan is nothing to do.
- Reading the weight from colour would have given every layer a constant half weight. The port reads alpha, which is right, and `mask_summary` reports the channel it used.

## Steps

1. Red first: rewrite the tests that pinned the sum-to-one contract to the new one, and add a regression test that a plateau in a later slot cannot starve the base.
2. Change `terrain_layer_weights` so the ground paints its own coverage and fills whatever the later slots leave, and the later slots divide one unit among themselves. Lance chose this contract over letting a layer take only where its texture paints, and over documenting the old one.
3. Regenerate the geometry with `prepare --csg`, rebuild the pack, relaunch, and capture the verified spawn pose and the road pose.
4. Record the before and after in docs/kf1-mountain-pass.md and run task check.

## Risk and blockers

- A coverage change moves the terrain's brightness, and the KF1 and KF2-referenced lighting tables in docs/kf1-mountain-pass.md were fitted under the old contract. They need re-measuring before the fog decision.
- `WyreTex.Statics.FoliageBTex` exports OPAQUE while its texture carries a real alpha key, mean 132, so it paints a standing black card at the same pose. Separate fault, recorded as follow-up in the doc's TODO.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
## Measured cause (settled)

- `mask_summary` reads each AlphaMap's weight from its alpha channel, and the maps are genuine coverage: Main_Dirt is fully on (alpha full share 1.00), Main_Grass 0.11, Main_Forest 0.08, Main_DecoGrass 0.54 with 0.43 fully off, Main_DecoFoliage 0.19. Around the verified spawn the 5x5 neighbourhood of Main_DecoGrass is a plateau of 253, with Main_Rock and Main_Gravel at 0 and Main_Dirt at 255.
- `terrain_layer_weights` walks the slots from the highest down, each taking its mask times what `remaining` leaves, then renormalizes so the shares sum to one. A plateau of 253 in the top slot therefore leaves the ground slot about 0.008, which is the vertex colour of 8 of 255 the rasterizer measured on the black quads.
- The covering layer is `KF-MountainPass.GUP-MountainGrass`, a 1024x256 blade sheet whose own alpha is 0.66 fully transparent. As the pack's additive pass (`_SrcBlend One _DstBlend One`, `_UseAlpha` 0 so nothing clips) its keyed texels add nothing. Black base plus an additive sheet that is two thirds key is a flat black quad with the grid cell's straight edges.
- The native oracle at that pose shows bare earth with scattered blades, so the original does not let that layer replace the ground: it draws the ground whole and puts the layer over it.

## The change

- `terrain_layer_weights` now gives the ground its own mask and whatever the later slots leave, `max(own, remaining)`, and the later slots still consume `remaining` from the top down so they cannot sum past one between themselves. The normalization that made the ground give way is gone.
- The additive passes never relied on weights summing to one: a pass puts its texture's opaque share and albedo on screen, not its weight, which is why freeing the base does not push the composite toward white. Measured contributions: `earth_1051` 0.229 mean luma, the five later passes together 0.079.
- Five tests in tests/test_kf1_mountain_pass.py pinned the opposite contract and were rewritten under Lance's authorization; `test_terrain_layer_primitives_paint_the_base_opaque_and_the_rest_added` now expects the base's vertex colour to be fully on.

## Before and after, measured

- `terrain_layer_weights` on the real masks over the full 256x256 grid. Before, the base `Landscape_T.Soil.earth_1051` had p50 weight 2, 41,016 of 65,536 vertices under 32, and 9,206 exactly 0. After, all 65,536 carry 255 and none is under 32.
- The five covering layers are unchanged to the last digit: `grass_2589` p50 0 and 97.54% under 32, `GUP-MountainRock` p50 0 and 90.23%, `GUP-GravelRocks` p50 0 and 94.86%, `MudGround` p50 0 and 96.14%, `GUP-MountainGrass` p50 227 and 43.88%. The old division touched only the ground, because the later slots already divided one unit among themselves. That is the evidence that a covering layer's own paint is exactly what it was.
- Regenerated `.tools/kf1/mesh.json` with `prepare --csg` and rebuilt the pack: the base primitive reads weight p1 255, p50 255, p95 255, none under 32, over its 65,536 vertices.
- At the verified spawn pose, in a ground-only viewport band, mean luma 48.7 to 56.3, p50 48.5 to 54.9, p95 66.4 to 84.4, sub-luma-12 0.00% both. Longest horizontal run of sub-luma-32 pixels 136 px before and 136 px after, with no run reaching 300 px in either, so nothing reads as a card.
- What the dark mass in the frame belongs to now, from the rasterizer at that pose: the wreck's `kf_generic_t.MerlinHC3DestroyedExteriorDiffuse` at texel rgb 23, 24, 20; `Tree_C_BranchVariant` sheets near texel rgb 20 with alpha near 90; `GUP-MountainGrass` blades; and `earth_1051`'s own dark texels, now at vertex rgba 255 255 255 with texel rgb 66, 55, 40 rather than a starved tint. None of those is the terrain pass this task covers.

## Risk

- The terrain now paints at full coverage map-wide, so the KF1 and KF2-referenced lighting tables in docs/kf1-mountain-pass.md, fitted under the old contract, need re-running before the fog decision.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
## What shipped

- `terrain_layer_weights` no longer divides a sample by the total of its weights. The ground paints its own mask and fills whatever the later slots leave, `max(own, remaining)`; the later slots still consume `remaining` from the top down, so they cannot sum past one between themselves.
- Base `Landscape_T.Soil.earth_1051` over the 256x256 grid: 41,016 of 65,536 vertices under weight 32, 9,206 exactly 0, p50 2, before. All 65,536 at 255 and none under 32, after. The five covering layers are identical before and after to the last digit, which is the check that a layer painting over the ground still paints with its own weight.
- Five tests that pinned the sum-to-one contract were rewritten to the new one, and `test_terrain_layer_primitives_paint_the_base_opaque_and_the_rest_added` now expects the base's vertex color fully on. `task check` passes: build, installer tests, 3278 Python tests, markdownlint, ruff and the site checks.
- Committed as fix(kf1): keep the terrain ground layer at its own coverage.

## What the capture shows, and what it does not

- At the verified spawn pose, ground-only viewport band: mean luma 48.7 to 56.3, p50 48.5 to 54.9, p95 66.4 to 84.4. Sub-luma-12 is 0.00% in both frames, and the longest horizontal run of sub-luma-32 pixels is 136 px in both with no run reaching 300 px, so the straight-edged card signature is not present in either frame.
- Honest caveat: the sub-luma-32 share in that band did not move, 7.96% to 7.97%. Rasterizing the same pose attributes it to the wreck's `MerlinHC3DestroyedExteriorDiffuse` hull at texel rgb 23, 24, 20, the `Tree_C_BranchVariant` and foliage sheets at texel rgb near 20, `GUP-MountainGrass` blades, and `earth_1051`'s own dark texels, which now carry vertex rgba 255 255 255 instead of the starved tint. So the terrain no longer owns any of it, and the dark that remains is props and texture grain, which is the tone and fog work, not this fault.
- `WyreTex.Statics.FoliageBTex` paints a standing black card at the same pose: OPAQUE in the export while its texture carries a real alpha key at mean 132. Recorded as a TODO in docs/kf1-mountain-pass.md, deliberately not folded into this fix.

## Left open by this change

- The KF1 and KF2-referenced lighting tables in docs/kf1-mountain-pass.md were fitted while the terrain painted at a median weight of 2. The terrain now paints at full coverage map-wide, so those tables need re-running before the fog decision, and TASK-086.03.19 stays open pending it.
- Where a full-weight layer overlaps the ground, the weights now sum past one, so `_Kf1FogWeighted` charges those samples fog more than once. Documented; separating the fog weight from the albedo weight is the lever if it reads as haze rather than light.
<!-- SECTION:FINAL_SUMMARY:END -->
