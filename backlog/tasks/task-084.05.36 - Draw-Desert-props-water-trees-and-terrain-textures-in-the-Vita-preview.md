---
id: TASK-084.05.36
title: Draw Desert props, water, trees and terrain textures in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-29T06:30:22Z'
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
- [ ] #1 Desert draws terrain textures, water, props and trees from locally generated assets
- [ ] #2 The preview still runs without those assets, falling back to the current shading
- [ ] #3 Draw cost stays within the documented sprite budget, checked in patched Vita3K with a scratch profile
- [ ] #4 docs/vita-offline.md records what is drawn, what still differs from the PC and that hardware is unmeasured
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
