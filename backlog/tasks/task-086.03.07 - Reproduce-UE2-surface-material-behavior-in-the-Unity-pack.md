---
id: TASK-086.03.07
title: Reproduce UE2 surface material behavior in the Unity pack
status: Done
assignee: []
created_date: '2026-11-27 21:46'
updated_date: '2026-11-30T09:18:00Z'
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
modified_files:
  - docs/kf1-mountain-pass.md
  - scripts/kf1_mountain_pass.py
  - scripts/kf1_oracle/Classes/KFSurfaceAuditCommandlet.uc
  - scripts/kf1_oracle/build.sh
  - taskfiles/kf1.yml
  - tests/test_kf1_mountain_pass.py
  - tests/test_kf1_pack.py
  - unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs
  - unity/pack-authoring/Assets/Kf1Surface.shader
  - unity/pack-authoring/Assets/Kf1Surface.shader.meta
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
- [x] #1 Record representative original material chains, opacity inputs, flags and expected behavior, including two-sidedness and animated inputs where used.
- [x] #2 Synthetic fixtures distinguish opaque alpha, masked and translucent surfaces; exercise nested materials and cyclic or missing inputs without hanging.
- [x] #3 Build and inspect a Unity 2023.2.22f1 preview: foliage has cutout edges, opaque surfaces do not disappear, and source-backed reflections, emission and UV motion are verified or discrepancies documented.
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
1. Audit materials referenced by the exported static slots and brush faces against grouped property dumps and the accepted oracle poses. Preserve package/group identity and record any missing native data.
2. Add failing Python fixtures for opaque alpha, explicit alpha test and translucent/modulated blend, nested material references, and invalid graphs. Resolve KF1 material properties from the exports, with separate opacity and UV inputs where backed by source; retain the legacy texture fallback where property data is absent.
3. Render the resolved properties with a KF1-specific shader through the existing preview builder. Keep the shared shader and production release workflow in place. Use Unity 2023.2.22f1 and matched views to inspect the result; record unsupported source operations and unverified visual behavior explicitly.
4. Run the focused tests, task check, and preview validation; document the representative source chains and results before finalizing.

Use the locally installed KF1 SDK in an isolated copy to read native texture flags and inspect LightFlicker’s sequence where umodel omits them. Use the exported shader chains and the native results together to distinguish confirmed rendering rules from remaining approximations.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pose comparison from the accepted capture (2026-11-30), bearing on AC#1 and AC#3. Two-sidedness: pink or magenta backface slivers appear along the lower edge of the helicopter wreck at `spawn`, at the crown of the rock face at `road`, and floating in the sky at the left of `exterior`. The original shows no such faces from these poses, so the port is rendering geometry the source's culling or `bTwoSided` behavior hides. Masked surfaces: the original's grass tufts, ferns and deck-edge grasses read as alpha-tested billboards, and the port substitutes opaque shrub blobs, so no pose shows a cutout edge at all. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.

The static-slot audit resolved Grunge_2_SHDR/Grunge_3_SHDR to their Foundry_T.Grunge.Grunge_Decal_[23] diffuse textures. Both shader property dumps show OutputBlending=OB_Modulate, ZWrite=false, TwoSided=false and AlphaTest=false; binding the images as opaque/cutout leaves bright gray decal patches in the port. See .tools/kf1/source-audit/grouped/Foundry_T/Grunge/*.props.txt and replay-slots-after/port/road.png. LabTubLight2 slot 0 is overridden by KillingFloorLabTextures.Statics.LightFlicker, a MaterialSequence umodel cannot export. The two placements are accounted for in static_material_slots.json; get its frames/sequence behavior from UE2 rather than guessing a replacement image.

The initial resolver fixtures failed on opaque alpha, nested framebuffer state, and cyclic or missing branches as expected; the focused converter, BSP, and pack tests now pass (112 tests). The preliminary regenerated preview resolves the swamp shader and its separate opacity input, all three grunge shaders as modulated, and the lab glow texture and mask. The isolated Unity build and native SDK audit are in progress.

The KF1 SDK commandlet read 86 direct texture flag sets. The grass and fir cards are masked and two-sided; the chain-link fence and bloody lorry glass alpha-blend and are two-sided; the wreck exterior (alpha min 40) and bus (alpha min 0) are opaque and one-sided. LightFlicker’s native sequence is two 5 ms show frames (LabLightShader, LabTubeLightOff), looping and unpaused. The native TexOscillator OT_Pan branch confirmed fractional-cycle sine translation; the Unity preview uses those parameters. The preview has 2,156 meshes and exactly matches the baseline positions, triangle indices, UV arrays, and collision. Source changes committed as 457d4e4; task check passed (3,154 passed, one skipped, one expected failure).

Unity 2023.2.22f1 built the isolated Windows and Linux preview bundles and rendered the six accepted poses and eight cards under .tools/kf1/material-preview/. The grass and fir silhouettes cut out, chain-link openings are transparent, and the wreck atlas and skin stay solid. Comparing render controls, switching lab emission changed 13,323 pixels inside the lamp-card crop and advancing the water to its quarter cycle changed 74,181 pixels inside the water-card crop. The source notes document the omitted environment reflections, secondary stream mix, lab sequence playback, and terrain decoration scatter.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Mountain Pass preview resolves source material graphs and native texture flags, applies KF1-specific culling, cutout, blending and separate opacity, and preserves masked self-illumination and source-backed sinusoidal water UV motion. Added an SDK commandlet for texture flags and sequence inspection, plus regression fixtures for nested, cyclic, and missing material inputs. Verified both bundles and the pose/card renders in Unity 2023.2.22f1; task check passed. Documented the remaining reflection and sequence differences in docs/kf1-mountain-pass.md.
<!-- SECTION:FINAL_SUMMARY:END -->
