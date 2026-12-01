---
id: TASK-086.03.16
title: >-
  Draw the Mountain Pass horizon haze rings and valley fog sheets as alpha
  gradients
status: In Progress
assignee: []
created_date: '2026-11-30T23:20:00Z'
updated_date: '2026-12-01T05:14:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.14
parent_task_id: TASK-086.03
priority: medium
ordinal: 320000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
GUP-MountainFogRing2 is a 32x256 grey texture whose alpha is a gradient (0 to 255), but the converter classifies it MASK with a 0.5 cutoff, so the two horizon haze rings (glow 170), the two valley fog sheets (glow 150, ZoneInfo7 at Unreal Z -1839) render as hard-edged cutouts instead of haze. Recover the skin's real blend behavior from the exported properties (or decide one from the original frames), carry it through the converter and pack builder for both the sky-flagged and selfLit materials, and check OuterHill and OuterTrees, which draw as small pieces around the camera and do not visibly cover the horizon yet. See docs/kf1-mountain-pass.md, "Outstanding differences by view under the KF1 shader".
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The fog ring material's blend mode is derived from the exported skin properties or a documented measurement, with tests written first.
- [ ] #2 The haze rings and valley fog sheets draw as gradients in the pack, and OuterHill and OuterTrees visibly sit at the horizon in a captured frame.
- [ ] #3 The six poses are re-shot with editor mode off and upper and middle region luma and mean color are re-measured against the guest-native frames.
- [ ] #4 docs/kf1-mountain-pass.md updates the per-setting table and per-view differences; no ripped assets, bundles or screenshots are committed.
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
The cyan under the dome is fixed (TASK-086.03.15): it was the stock WorldEdgeTop skirt saturating in the game's built-in fog, now hidden by the kf1 pack's hideStockHorizon manifest field. The six poses re-shot in .tools/kf1/lighting/kf1shader-no-horizon/ measure 0.00% cyan across all six, and the log confirms 2 renderers off on kf1 while a stock example-forest run keeps both.

What is left at the horizon is this task's: under the sky dome the band reads as a flat dark olive sheet, and lake has a green wall down its left edge. Both are pack geometry, not stock objects, so the alpha-gradient fix and the OuterHill/OuterTrees coverage check are what stand between the port and the original's valley haze.
<!-- SECTION:NOTES:END -->
