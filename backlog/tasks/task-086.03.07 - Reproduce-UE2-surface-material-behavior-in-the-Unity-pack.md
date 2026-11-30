---
id: TASK-086.03.07
title: Reproduce UE2 surface material behavior in the Unity pack
status: To Do
assignee: []
created_date: '2026-11-27 21:46'
updated_date: '2026-11-30T08:11:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.05
  - TASK-086.03.06
references:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
documentation:
  - docs/kf1-mountain-pass.md
  - docs/asset-bundles.md
parent_task_id: TASK-086.03
priority: medium
ordinal: 310000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview follows Diffuse and guesses cutout from texture alpha. Inspect exported .props.txt and material chains for surfaces actually used by this map. Compare foliage, fence, vehicle/glass, water and emissive examples where present. Distinguish masked opacity from blending and opaque alpha used for specularity. Use KF1-specific material handling; production pack wiring remains TASK-086.04.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Record representative original material chains, opacity inputs, flags and expected behavior, including two-sidedness and animated inputs where used.
- [ ] #2 Synthetic fixtures distinguish opaque alpha, masked and translucent surfaces; exercise nested materials and cyclic or missing inputs without hanging.
- [ ] #3 Build and inspect a Unity 2023.2.22f1 preview: foliage has cutout edges, opaque surfaces do not disappear, and source-backed reflections, emission and UV motion are verified or discrepancies documented.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pose comparison from the accepted capture (2026-11-30), bearing on AC#1 and AC#3. Two-sidedness: pink or magenta backface slivers appear along the lower edge of the helicopter wreck at `spawn`, at the crown of the rock face at `road`, and floating in the sky at the left of `exterior`. The original shows no such faces from these poses, so the port is rendering geometry the source's culling or `bTwoSided` behavior hides. Masked surfaces: the original's grass tufts, ferns and deck-edge grasses read as alpha-tested billboards, and the port substitutes opaque shrub blobs, so no pose shows a cutout edge at all. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.

The static-slot audit resolved Grunge_2_SHDR/Grunge_3_SHDR to their Foundry_T.Grunge.Grunge_Decal_[23] diffuse textures. Both shader property dumps show OutputBlending=OB_Modulate, ZWrite=false, TwoSided=false and AlphaTest=false; binding the images as opaque/cutout leaves bright gray decal patches in the port. See .tools/kf1/source-audit/grouped/Foundry_T/Grunge/*.props.txt and replay-slots-after/port/road.png. LabTubLight2 slot 0 is overridden by KillingFloorLabTextures.Statics.LightFlicker, a MaterialSequence umodel cannot export. The two placements are accounted for in static_material_slots.json; get its frames/sequence behavior from UE2 rather than guessing a replacement image.
<!-- SECTION:NOTES:END -->
