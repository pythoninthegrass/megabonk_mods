---
id: TASK-086.03.13
title: Cover the Mountain Pass ground with its scattered grass and fir decoration
status: To Do
assignee: []
created_date: '2026-11-30T20:13:00Z'
updated_date: '2026-11-30T20:13:00Z'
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
- [ ] #1 The built level contains instances of both decoration meshes: the grass thicket where KF-MountainPass.Main_DecoGrass weights the heightmap and the fir card where KF-MountainPass.Main_DecoFoliage weights it.
- [ ] #2 Instance placement follows each layer's own density map, with no instances on samples the density map leaves empty and a density inside that layer's source range.
- [ ] #3 Each instance uses its layer's source draw-scale range and sits on the terrain surface at the source layer offset with the source alignment.
- [ ] #4 The cards render with the masked, two-sided material path from TASK-086.03.07, so leaf edges show the scene behind them from either side instead of being culled or drawn as solid quads.
- [ ] #5 No decoration instance covers or displaces a shrine, chest, power-up or spawn anchor, and level load time with the decoration is measured against the load time without it.
- [ ] #6 A matched-pose comparison against the guest-native original frames shows ground cover at the same landmarks, with the differences that remain listed per view.
- [ ] #7 Tests are written first for the density, scale and placement rule, and docs/kf1-mountain-pass.md records how the scatter is derived and any source behavior left unreproduced.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
