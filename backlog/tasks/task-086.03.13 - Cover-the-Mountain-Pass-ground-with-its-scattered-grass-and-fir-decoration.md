---
id: TASK-086.03.13
title: Cover the Mountain Pass ground with its scattered grass and fir decoration
status: Done
assignee: []
created_date: '2026-11-30T20:13:00Z'
updated_date: '2026-11-30T22:36:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.08
  - TASK-086.03.03
  - TASK-086.03.07
references:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
  - .tools/kf1/terrain_layers.json
  - docs/kf1-mountain-pass.md#decoration-layers
  - .tools/kf1/oracle/guest-native/png/
documentation:
  - docs/kf1-mountain-pass.md
  - docs/asset-bundles.md
parent_task_id: TASK-086.03
priority: medium
type: enhancement
ordinal: 315000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
KF-MountainPass scatters ground cover over its terrain and the port draws none of it, so the hillside and valley floor read bare beside the original even where every texture and material is correct. The level's TerrainInfo1 carries two decoration layers: slot 1 scatters the grass thicket KF-MountainPass.GUP-GrassLOD wherever KF-MountainPass.Main_DecoGrass weights the heightmap (53.5 percent of samples above half weight) and slot 0 scatters the fir card WyreStatics.Forest.WyreMiddleFoliage wherever KF-MountainPass.Main_DecoFoliage weights it (19.0 percent). Neither mesh is instantiated anywhere in the converter.

This is a gap left open deliberately, not an unregarded one. TASK-086.03.03 recovered both meshes and their four diffuse textures into the umodel export, and TASK-086.03.07 recorded the scatter as not reproduced rather than approximating it. The terrain blend pass paints the seven color layers only; its slot 6 uses the same GUP-MountainGrass texture as a painted strip, which is not the same thing as the scattered cards.

The UE2 parameters a reimplementation needs are already measured and are in docs/kf1-mountain-pass.md#decoration-layers: per-layer draw-scale ranges (0.2-0.3 xyz for the fir, 0.8-1.0 xy and 0.5-1.0 z for the grass), per-layer density ranges (0.04-0.09 and 0.5-0.75), DecoLayerOffset -4, a 3000-unit fadeout, terrain alignment on, and the fir card's two shader slots. What is not established is how UE2 turns a density map and a density range into an instance count and distribution, so the source behavior needs reading from the actor plus one matched view rather than guessed.

Sequencing: this lands after TASK-086.03.08. That task sets the port's exposure, fog and rim light by comparing matched poses to the guest-native original, and thousands of masked alpha cards change both mean frame luminance and what the fog has to hide, so scattering first would move the baseline the lighting pass measures against.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The built level contains instances of both decoration meshes: the grass thicket where KF-MountainPass.Main_DecoGrass weights the heightmap and the fir card where KF-MountainPass.Main_DecoFoliage weights it.
- [x] #2 Instance placement follows each layer's own density map, with no instances on samples the density map leaves empty and a density inside that layer's source range.
- [x] #3 Each instance uses its layer's source draw-scale range and sits on the terrain surface at the source layer offset with the source alignment.
- [x] #4 The cards render with the masked, two-sided material path from TASK-086.03.07, so leaf edges show the scene behind them from either side instead of being culled or drawn as solid quads.
- [x] #5 No decoration instance covers or displaces a shrine, chest, power-up or spawn anchor, and level load time with the decoration is measured against the load time without it.
- [x] #6 A matched-pose comparison against the guest-native original frames shows ground cover at the same landmarks, with the differences that remain listed per view.
- [x] #7 Tests are written first for the density, scale and placement rule, and docs/kf1-mountain-pass.md records how the scatter is derived and any source behavior left unreproduced.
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
1. Research: both decoration meshes are tiny (grass 2 triangles, fir 6 triangles in two shader slots), so thousands of instances are affordable in mesh.json if merged into one primitive per material rather than one mesh per instance.
2. Tests first (tests/test_kf1_mountain_pass.py), then pure functions in scripts/kf1_mountain_pass.py:
   - deco_instances(heights, layer, density_mask, offset, seed): seeded, deterministic scatter per 64-unit heightmap cell. Count per cell scales with the cell's density-map weight and a per-cell density drawn inside the layer's DensityMultiplier range; zero weight gives zero instances. Position uniform in the cell, height interpolated on the same triangle split the terrain mesh uses (diagonal b-c), offset DecoLayerOffset along the terrain normal, yaw random, up axis aligned to the terrain normal when AlignToTerrain, scale drawn per axis inside the layer's range.
   - drop instances within a clearance radius of anchors (spawn, shrine, chest, power-up spots).
   - merge instances into one Decoration mesh, one primitive per (layer, material slot), reusing static_material so the masked two-sided path applies.
3. Wire into unpack_map/prepare via parse_terrain_layers()['deco_layers'] and deco_offset; resolve the fir slots' qualified shader references.
4. Open source behavior: how UE2 turns density map and range into an instance count is not established from the actor alone. The per-cell instance count scale is a named, unmeasured constant to be calibrated against one matched oracle pose; record it in docs as unreproduced until then.
5. Verify: task scripts:test, task mod:build/pack, measure load time with and without decoration, relaunch and compare matched poses against .tools/kf1/oracle/guest-native/png/, list remaining differences per view.
6. Docs: docs/kf1-mountain-pass.md decoration-layers section (derivation, unreproduced behavior), drop the stale 'not reproduced' mentions.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
UE2's scatter code is not public. The actor sets MaxPerQuad=1 on both layers (the parser ignored it), so the per-quad rule is: chance = density-map weight x drawn DensityMultiplier, capped at MaxPerQuad. The first unmeasured per-cell constant (4) was removed; it produced ~85k grass cards. Now ~21.5k grass and ~770 fir cards. Load time (harness load to KillFloor armed, 3 trials each): 1.9/2.3/2.1 s with, 2.0/2.0/2.3 s without. Matched-pose pairs in .tools/kf1/oracle/replay-decoration/. Unreproduced: engine RNG layout, FadeoutRadius, per-quad lighting. Note: prepare must run without --csg to match the existing baseline; non-decoration mesh content was verified identical to the pre-change mesh.json.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Scatters both TerrainInfo1 decoration layers into the Mountain Pass pack. Per quad, a card is placed with chance density-map weight x drawn DensityMultiplier, capped at MaxPerQuad (1), on the terrain triangle at DecoLayerOffset, tilted to the normal, scale per axis inside the layer range; anchors are kept clear. About 21.5k grass and 770 fir cards, masked and two-sided. Load time is unchanged within noise (about 2 s). Matched-pose comparison and unreproduced engine behavior (RNG layout, FadeoutRadius, per-quad lighting) are in docs/kf1-mountain-pass.md.
<!-- SECTION:FINAL_SUMMARY:END -->
