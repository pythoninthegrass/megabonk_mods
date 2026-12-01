---
id: TASK-086.03.22
title: Honor the original Mountain Pass terrain visibility
status: To Do
assignee: []
created_date: '2026-12-01T21:03:00Z'
labels:
  - kf1
  - terrain
dependencies:
  - TASK-086.03.13
  - TASK-086.03.20
documentation:
  - docs/kf1-mountain-pass.md#the-lighting-the-level-asks-for
  - docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses
parent_task_id: TASK-086.03
priority: medium
type: bug
ordinal: 344000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Mountain Pass port renders the full heightmap, including terrain hidden in the original, so a bare wall covers the valley haze below the boardwalk. In the matched lake view, at five azimuths from -38° to -12° and four elevations from -1.5° to -8.25°, all 20 terrain hits are in words omitted from the export's sparse TerrainInfo.QuadVisibilityBitmap. With omitted words treated as zero, none of those rays hits terrain. The bitmap affects the full map, so confirm its interpretation against the original and check the other landmark poses before tuning haze lighting. This task owns terrain rendering and terrain decoration coverage; the fog task owns ring placement, glow and veil parity.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The KF1 terrain renders only quads marked visible in the authored export, consistently across all texture layers; tests cover sparse words, bit order and grid orientation.
- [ ] #2 Terrain decoration does not appear on hidden quads; tests cover the visibility boundary.
- [ ] #3 The render-only change preserves collision, reachable placements, and the deck and pier at lake.
- [ ] #4 Matched native and port captures across the six landmark poses verify the coverage change, including removal of the spurious terrain wall from the sampled lake rays. Document the bitmap interpretation and any remaining coverage differences.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
