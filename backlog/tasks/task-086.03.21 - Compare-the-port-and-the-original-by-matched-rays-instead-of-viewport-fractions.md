---
id: TASK-086.03.21
title: >-
  Compare the port and the original by matched rays instead of viewport
  fractions
status: To Do
assignee: []
created_date: '2026-12-01T20:37:00Z'
labels:
  - kf1
  - lighting
dependencies: []
documentation:
  - docs/kf1-mountain-pass.md
modified_files:
  - scripts/kf1_lighting.py
  - tests/test_kf1_lighting.py
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: medium
type: enhancement
ordinal: 343000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The brightness comparison in scripts/kf1_lighting.py samples each side's own viewport fractions: VIEWPORT_THIRDS takes the 0 to 1/3, 1/3 to 2/3 and 2/3 to 1 rows of the active viewport, TONE_BAND takes a fraction of the native's own height, and pose_rows does the same per pose. The two sides do not draw the same rays. The port renders 85 degrees vertical; the original's 85 degrees is horizontal, bUseTrueWideScreenFOV=True, so on its 2084x775 viewport, aspect 2.69, it is 37.6 degrees vertical. The same row fraction is therefore up to 2.25 times apart in elevation, and the wider side includes ground the narrower side never shows. Measured on the current six-pose capture, the agreement geomean over the 18 rows is 1.17 by fractions against 1.10 by matched elevation and azimuth bands, and the upper band inverts: fractions report the port's upper third at 1.40 at spawn and 1.04 at road, matched rays report 0.77 and 0.84, so the port reads too dark there and not too bright. The ground and middle conclusions survive the change, the upper band conclusions do not, and this is why the valley veil was misattributed once already. Both sides are pitch-zero per pose except road at -7.0 and trader at -4.4 degrees, so matching is row = 0.5 + (pitch - elevation) / vFOV, column = 0.5 +/- azimuth / hFOV, which the sampling needs to do directly. Matching also needs the FOV and aspect of each side recorded with the capture rather than assumed: the port's from Camera.main.fieldOfView and its viewport size, the original's from the mutator's recorded fov and viewport geometry and bUseTrueWideScreenFOV. See docs/kf1-mountain-pass.md, 'Comparing the port at the captured poses'.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each capture records the camera that made it: vertical or horizontal FOV, which axis was authored, the aspect and the active viewport box, so the comparison reads them instead of assuming them
- [ ] #2 The region sampler takes matched elevation and azimuth bands relative to the camera pitch, and a shared band is clipped to what both cameras can see
- [ ] #3 The 18-row pose table is re-derived under the matched metric and the old fraction-based numbers are replaced, not kept beside them
- [ ] #4 Tests cover the row and column mapping, including the pitch-zero poses and the two pitched poses, and reject a match that silently samples outside one side's frame
- [ ] #5 Stock materials and stock maps are unaffected
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
