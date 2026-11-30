---
id: TASK-086.03.06
title: Recover missing Mountain Pass static mesh material slots
status: To Do
assignee: []
created_date: '2026-11-27 21:46'
updated_date: '2026-11-30T06:25:00Z'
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
- [ ] #1 Regenerating the real map reports counts by mesh, slot and qualified source. Every baseline fallback is resolved or classified with source evidence and documented.
- [ ] #2 Tests cover two actors sharing a mesh with different skin overrides, same-named materials in different packages, and a genuinely empty slot.
- [ ] #3 In-game foliage and representative office/foundry props match the KF1 references; no changes to prop transforms or the player-height calibration.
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
Pose comparison from the accepted capture (2026-11-30). Untextured props: the crashed helicopter wreck at `spawn` (fuselage, tail boom and the rotor blade lying on the ground) is a flat gray solid; the log on the ground at `trader` is missing with two flat gray slabs in its place; the guardrails at `exterior` and `road` are flat white; the boardwalk planks and balustrade at `lake` are flat white. Foliage: the original's dense grass tufts and ferns at the `spawn` and `trader` ground lines are two shrub clumps in the port, and the deck-edge grasses at `lake` are absent. Two cases are not material-slot fixes and should be separated before counting slots: the stacked drainage-pipe rack at `road` does not appear anywhere in the left third of frame where the original has it against the rock face, so it needs classifying as a mesh missing from the pack versus present with no material; and at `trader` the trader beacon tower stands mid-frame with its marker where the original shows open ground and a distant dead tree from the same pose, which is a placement question. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.
<!-- SECTION:NOTES:END -->
