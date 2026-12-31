---
id: TASK-084.05.36
title: Draw Desert props, water, trees and terrain textures in the Vita preview
status: Done
assignee: []
created_date: '2026-12-29T06:30:22Z'
updated_date: '2026-12-31T18:08:38Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.31
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: low
type: enhancement
ordinal: 425000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Desert uses the stock heightmap terrain but shades it by slope only: stock props, water, trees and textures are not drawn, so it does not look like the PC map and its framing cannot be compared against it. TASK-084.05.31 provides the working sprite budget this has to fit within. Game-derived assets are read from the user's own install and stay under ignored .tools/ paths; the VPK carries none. Split the task if planning shows it does not fit one change.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Desert draws terrain textures, water, props and trees from locally generated assets
- [x] #2 The preview still runs without those assets, falling back to the current shading
- [x] #3 Draw cost stays within the documented sprite budget, checked in patched Vita3K with a scratch profile
- [x] #4 docs/vita-offline.md records what is drawn, what still differs from the PC and that hardware is unmeasured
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
Approved sequence:
1. TASK-084.05.36.01: draw sand and water using the existing Desert terrain, stage assets from the local PC install, preserve slope shading without art, and verify surface draw cost in patched Vita3K.
2. TASK-084.05.36.02: identify stock Desert scenery and confirm how placement relates to stage and terrain seed. Generate local billboards, preserve the graybox fallback, and measure actual sprite submissions against the documented budget.
3. Keep derived files out of Git and the VPK. Record terrain and water rendering cost separately from sprite counts. Close the parent only after both children are verified.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Initial survey: existing terrain uses projected, slope-colored quads; the optional world-art path is a sorted billboard queue. Local sand art and a patched Vita3K are available. One saved PC Stage 3 transform capture contains 300 DesertBush, 120 cactus and 15 DesertTree instances. That capture establishes visible scenery families and density for one run, not a seed placement rule. Terrain/water batching and scenery extraction/placement are separate changes with independently testable outcomes.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Closed on the evidence of TASK-084.05.36.01 (textured sand and static water, merged in 7ed2a18) and TASK-084.05.36.02 (seeded bush, cactus and tree billboards, merged in 2e6a1d4). Both fall back to slope shading or no props without local art, stayed within 3.4% of the emulator sprite budget in patched Vita3K scratch profiles, and are recorded in docs/vita-offline.md with PC differences and unmeasured hardware.
<!-- SECTION:FINAL_SUMMARY:END -->
