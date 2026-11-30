---
id: TASK-086.03.04
title: Blend and align Mountain Pass terrain layers
status: To Do
assignee: []
created_date: '2026-11-27 21:46'
updated_date: '2026-11-30T06:25:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.03
references:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
documentation:
  - docs/kf1-mountain-pass.md
  - docs/asset-bundles.md
parent_task_id: TASK-086.03
priority: high
ordinal: 307000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Consume the preceding layer inventory. terrain_primitive currently emits solid vertex color and no UVs. Use the layer masks in source order and the UE2 texture transforms, not a height or slope classifier. Preserve the existing 256×256 height samples, indexing, collision and 0.0385 scale. Extend the KF1 preview import as needed; do not wait on the release packaging task. Keep maps, baked textures and screenshots local.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A small asymmetric fixture verifies row/column orientation, a 50% blend, overlapping masks in slot order and different U/V repeat rates.
- [ ] #2 prepare produces terrain material data loadable by the Unity preview; terrain vertices, collision indices and grounded anchors match the pre-texture baseline.
- [ ] #3 Matched original KF1 and Megabonk views of the road shoulder and hillside show corresponding grass, dirt, rock and gravel boundaries and tiling; record poses and local evidence paths.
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
Pose comparison from the accepted capture (2026-11-30), against AC#3's matched-view requirement. Four of the six poses show the ground as a flat untextured mid-green plane where the original has distinct surfaces: the dirt-and-grass apron at `spawn`, the dirt path between cabin and boulder at `trader`, the bare dirt apron around the shed at `exterior`, and the marsh grass strip beyond the boardwalk at `lake`. At `road` the layer leaks rather than merely missing: large flat-green polygons with hard jagged outlines sit on top of the road surface and against the timber structure, and a green band runs up the rock face, so there are no shoulder boundaries to compare yet. At `trader` the same plane cuts the cabin's base at a hard horizontal line, which is a height problem at that anchor as well as a texture one. The poses and local evidence paths AC#3 asks to record are written down; the corresponding grass, dirt, rock and gravel boundaries themselves are not there yet. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.
<!-- SECTION:NOTES:END -->
