---
id: TASK-086.03.06
title: Recover missing Mountain Pass static mesh material slots
status: Done
assignee: []
created_date: '2026-11-27 21:46'
updated_date: '2026-11-30T08:20:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.02
references:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
documentation:
  - docs/kf1-mountain-pass.md
  - docs/asset-bundles.md
modified_files:
  - scripts/kf1_mountain_pass.py
  - scripts/kf1_umodel_material_sources.patch
  - tests/test_kf1_mountain_pass.py
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: medium
ordinal: 309000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Baseline at 5612816: 308/2,196 static primitives use a fallback, including 212 dummy_material slots, 41 Leaves and 45 Grunge_2_SHDR/Grunge_3_SHDR instances. Trace original StaticMesh sections to package material slots and actor Skins overrides using the original packages, not the placeholder name or visual similarity. Use the export and the static_material lookup; distinguish truly absent or intentionally invisible slots from missing exports.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Regenerating the real map reports counts by mesh, slot and qualified source. Every baseline fallback is resolved or classified with source evidence and documented.
- [x] #2 Tests cover two actors sharing a mesh with different skin overrides, same-named materials in different packages, and a genuinely empty slot.
- [x] #3 In-game foliage and representative office/foundry props match the KF1 references; no changes to prop transforms or the player-height calibration.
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
1. Recapture and diff all six installed-pack views against replay-terrain; isolate the road terrain fins from the static-mesh regressions.
2. Recover authored section references from original UE2 packages using umodel, with actor Skins taking precedence. Resolve qualified textures and diffuse chains; retain an explicit distinction between empty slots, absent exports and materials requiring separate surface-behavior work.
3. Write failing fixtures for scoped material lookup, actor skin isolation, empty slots and the per-mesh/slot/reference audit. Regenerate the real map, account for baseline fallbacks, and check that geometry, placements and collision are unchanged.
4. Build and install the bundle, recapture the six poses and check representative objects against the original. Document reproducing the export and the remaining limitations, run task check and commit.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pose comparison from the accepted capture (2026-11-30). Untextured props: the crashed helicopter wreck at `spawn` (fuselage, tail boom and the rotor blade lying on the ground) is a flat gray solid; the log on the ground at `trader` is missing with two flat gray slabs in its place; the guardrails at `exterior` and `road` are flat white; the boardwalk planks and balustrade at `lake` are flat white. Foliage: the original's dense grass tufts and ferns at the `spawn` and `trader` ground lines are two shrub clumps in the port, and the deck-edge grasses at `lake` are absent. Two cases are not material-slot fixes and should be separated before counting slots: the stacked drainage-pipe rack at `road` does not appear anywhere in the left third of frame where the original has it against the rock face, so it needs classifying as a mesh missing from the pack versus present with no material; and at `trader` the trader beacon tower stands mid-frame with its marker where the original shows open ground and a distant dead tree from the same pose, which is a placement question. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.

Baseline recaptured in .tools/kf1/oracle/replay-slots-before; six pixel diffs against replay-terrain. The road fins match the old green terrain silhouette in replay-final, so they are a terrain/BSP boundary issue rather than static slots. Current converter reproduces 308/2,196 fallback primitives.

Stock umodel confirmed GUP-ViewpointPlatform section 0 has 2,272 faces and uses house_ledge_wood imported from KillingFloorManorTextures. Added a small UEViewer patch to export fully qualified section and diffuse references; regenerating with the full original install resolves ambiguities that cannot be recovered from the old glTF alone. The scoped skin and cross-package diffuse fixtures failed before converter changes and now pass.

Regenerated the original packages: 2,193 textured, 1 empty, 2 unresolved out of 2,196 static primitives, with 305 of 308 baseline fallbacks now textured and zero texture regressions. LondonCabASE slot 1 is None with zero faces in the original dump. Both unresolved LabTubLight2 placements use the unsupported MaterialSequence LightFlicker; Grunge diffuse is present but still needs original modulation. Both behavior findings are recorded on TASK-086.03.07.

Installed the Unity 2023.2.22f1 bundle and captured all six poses under replay-slots-after. Compared native close-ups of Ground_Leaves at the road, Foundry Safety_Sign at the west room, and Office Detritus and O_Sink under replay-slot-props and replay-slot-office. Matching painted details are visible; the scene's lighting and BSP occlusion still differ. Static transforms, vertices, indices, UVs, unchanged brush texture data, collision and placements all matched the baseline.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Recovered 305 of 308 static primitive fallbacks using package-qualified export metadata, contextual actor Skins, and qualified diffuse references. The generated static_material_slots.json accounts for all 2,196 primitives; an empty zero-face cab slot and two animated lab-light overrides are the only non-textured entries. Rebuilt, installed and reread six verified poses, with native close-up comparisons for leaves and Office/Foundry props. No geometry, transforms, collision or player scale changed. task check passed (3,146 Python tests); implementation 14a8d34.
<!-- SECTION:FINAL_SUMMARY:END -->
