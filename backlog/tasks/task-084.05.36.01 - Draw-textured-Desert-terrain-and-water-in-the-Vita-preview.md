---
id: TASK-084.05.36.01
title: Draw textured Desert terrain and water in the Vita preview
status: Done
assignee: []
created_date: '2026-12-31T16:25:50Z'
updated_date: '2026-12-31T16:39:06Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05.36
priority: low
type: enhancement
ordinal: 426000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Desert already reproduces the PC heightfield but its flat slope colors hide the sand detail and waterline used for visual comparison. The user supplies the pinned game art locally; keep generated assets out of Git and the VPK.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Desert draws locally staged sand texture on the existing terrain and shows water at the verified PC waterline.
- [x] #2 Desert retains its current slope shading when local surface assets are absent.
- [x] #3 Patched Vita3K captures in a scratch profile confirm the shoreline, terrain and fallback and record surface draw cost.
- [x] #4 The offline preview documentation records staging, observed PC differences and that hardware is unmeasured.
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
1. Identify the pinned Desert sand and water materials and check the PC water plane against saved live state.
2. Stage a local surface atlas through the art manifest. Cover manifest staging and shoreline clipping with red-first host fixtures; keep the atlas out of the VPK.
3. Reuse the stitched Desert terrain path, submitting sand and water together in a bounded textured batch. Fall back to slope shading if the atlas is absent or submission fails.
4. Verify the textured shoreline and graybox fallback in matched patched Vita3K views; record surface vertices and atlas memory separately from the billboard budget.
<!-- SECTION:PLAN:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added optional Desert sand from the pinned PC install and a static water surface at PC y=6. The original slope shading remains the fallback. Patched Vita3K scratch profiles at seed 424242 verified both paths at the same shoreline pose. One surface draw submitted 8,952 vertices at spawn and 11,979 at the shoreline, including 1,248 water vertices; the atlas occupied 768 KiB in guest texture memory. The PC shader's side-rock blend, waves, transparency, and foam are not reproduced. Hardware is unmeasured. Focused tests passed (16), task vita:offline:desktop, both VPK builds, and task check passed. No derived art is included in the VPK.
<!-- SECTION:FINAL_SUMMARY:END -->
