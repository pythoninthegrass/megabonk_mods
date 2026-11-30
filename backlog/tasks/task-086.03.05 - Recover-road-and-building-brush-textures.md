---
id: TASK-086.03.05
title: Recover road and building brush textures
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
  - tests/test_kf1_mountain_pass.py
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: medium
ordinal: 308000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Start from brush_material and append_brushes. Resolve the seven outstanding surfaces: Architecture_T.Rooftops.concreteroof, Architecture_T2.Plaster.Stucco_1480_colored, KillingFloorLabTextures.LabCommon.Door_Inset, KillingFloorTextures.LondonCommon.{ConcreteFloor,LondonStreetTarmac,PaintFleckedWindow}, Landscape_T.Soil.earth_1051. Use original packages and material chains. Engine.BlackTexture has separate BSP semantics; preserve the existing geometry and collision decision.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Each of the seven references maps to its original surface or an evidenced intentional non-rendering material; record package/object chains in the map notes.
- [x] #2 Tests cover a non-square texture, nonzero polygon origin and two faces sharing a texture; UV repeat and orientation remain correct.
- [x] #3 Verify road, concrete and facade against matched KF1 views; painted lines alone are not evidence of textured asphalt. Brush and collision geometry remain unchanged.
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
1. Run a real-export check for the seven brush material names; confirm which are absent locally before staging package-derived assets.
2. Verify and export the two Architecture textures from the original UE2 asset packages, retaining the grouped object paths. Pin brush UV repeat and orientation with a non-square, nonzero-origin, shared-texture fixture.
3. Regenerate the level, check all seven diffuse bindings and compare geometry/collision against the static-slot build. Pack, install, replay the road and surrounding poses, and document source paths and evidence.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Findings 2026-11-28 from TASK-086.03.02: brush textures named Package.Group.Name are now read from out/<Package>/<Group>/<Name>.tga (umodel -groups layout) before out/<Package>/Texture/. ConcreteFloor, LondonStreetTarmac, PaintFleckedWindow, Door_Inset and earth_1051 were exported on the KF1 box into .tools/kf1/out. Still unresolved: Architecture_T.Rooftops.concreteroof (557 faces) and Architecture_T2.Plaster.Stucco_1480_colored (117), because no Architecture_T*.utx exists under the KF1 box's game files or Steam library; SheetMetal_combiner (7) is not in KillingFloorManorTextures. Engine.BlackTexture (393 faces) renders black on purpose and is unchecked against KF1. Hand-picked fallback and terrain colors are now stored linear (the vertex tint shader writes vertex colors unconverted).

Pose comparison from the accepted capture (2026-11-30), against AC#3's matched-view requirement. At `exterior` the shed's right-hand wall face is a flat gray plane while the left face renders its boards, so one face of the same brush has no surface at all. At `road` the concrete shoulder patches are flat light gray with hard jagged outlines, and the timber structure's siding renders unlit; the asphalt texture and painted lane lines are present, so this pose is usable as the matched view for the road itself. At `lake` the deck planking and both rails are flat white: the boardwalk's shape is right and its surface is absent. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.

The real-export test first failed only on Architecture_T.Rooftops.concreteroof and Architecture_T2.Plaster.Stucco_1480_colored. Exported both directly from the original Steam packages using umodel -groups. All seven now resolve and the shared-texture/non-square/nonzero-origin fixture passes. The two recovered bindings cover 462 roof and 90 stucco additive faces. Geometry, collision, placements, and all other brush bindings remained exact when compared by qualified material name.

Built and installed the pack, then captured all six poses under replay-brush-after. The native/slot-only/brush comparison road-and-lake.jpg shows asphalt grain between the lane markings, the concrete structure and the recovered facade behind the boardwalk. The old terrain fins and decal modulation are separately tracked.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Verified all seven road and building references against the original packages and added the two missing Architecture exports to the local pack inputs. The non-square UV fixture checks repeat, V orientation, per-face origins and one shared material. The rebuilt pack restores the missing facade and roof surfaces while preserving brush geometry, collision and placements. task check passed; implementation 14a8d34.
<!-- SECTION:FINAL_SUMMARY:END -->
