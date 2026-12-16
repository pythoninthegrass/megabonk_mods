---
id: TASK-086.04.05.05
title: Keep Mountain Pass authored placements reachable on drawn ground
status: Done
assignee: []
created_date: '2026-12-16T03:57:34Z'
updated_date: '2026-12-16T04:00:27Z'
labels: []
dependencies: []
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04.05
type: bug
ordinal: 382000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The generated Mountain Pass level places an authored interactable at a spot reported unreachable on the rendered map, although placement accepted it on the collision geometry. Preserve the placement density while preventing the generator from emitting spots players cannot walk to on drawn ground.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The generated Mountain Pass level passes the authored-spot reachability check without relaxing the check.
- [x] #2 A fixture reproduces a route only reachable through undrawn collision and verifies that placement rejects it.
- [x] #3 The regenerated level preserves the expected chest and shrine density and full repository checks pass.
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
1. Reproduce the generated-level failure and compare both reachability graphs at each authored spot's floor height.
2. Add a red fixture for an anchor reached via an undrawn collision bridge.
3. Require placement reachability on both collision and drawn geometry, preserving the existing collision-based grounding and density selection.
4. Regenerate the CSG-packed map locally, verify the authored floors and density, update the guide and run task check.
<!-- SECTION:PLAN:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Mountain Pass placement now uses collision for grounding and requires both collision and drawn-ground reachability. The regression fixture reproduces a route that crosses an undrawn collision bridge, and the generated-level test checks each spot at its actual floor height. Regenerated the CSG level: the authored spots pass, collision geometry is unchanged, and the level retains 46 chests and 15 eligible shrine spots for 14 shrines per run. Full task check passed (3,232 Python tests passed, 156 skipped, one expected failure; build, mod tests, installer tests, and lint passed). Generated assets remain local. Implementation commit: 312fd19.
<!-- SECTION:FINAL_SUMMARY:END -->
