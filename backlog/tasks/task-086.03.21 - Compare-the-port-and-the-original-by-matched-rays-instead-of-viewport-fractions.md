---
id: TASK-086.03.21
title: >-
  Compare the port and the original by matched rays instead of viewport
  fractions
status: Done
assignee: []
created_date: '2026-12-01T20:37:00Z'
updated_date: '2026-12-02T00:07:00Z'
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
- [x] #1 Each capture records the camera that made it: vertical or horizontal FOV, which axis was authored, the aspect and the active viewport box, so the comparison reads them instead of assuming them
- [x] #2 The region sampler takes matched elevation and azimuth bands relative to the camera pitch, and a shared band is clipped to what both cameras can see
- [x] #3 The 18-row pose table is re-derived under the matched metric and the old fraction-based numbers are replaced, not kept beside them
- [x] #4 Tests cover the row and column mapping, including the pitch-zero poses and the two pitched poses, and reject a match that silently samples outside one side's frame
- [x] #5 Stock materials and stock maps are unaffected
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Sampling is by matched rays now. Every capture carries `<frame>.camera.json` with its side, field of view, the axis that field was authored on, the active viewport's aspect and box, the camera pitch and where the record came from, and `--compare` refuses a frame without one. A ray reaches a pixel through the pinhole relation the frames are drawn with (`column = 0.5 + tan(azimuth) / (2·tan(hFOV/2))`, `row = 0.5 − tan(elevation − pitch) / (2·tan(vFOV/2))`), the three bands are thirds of the elevation window every side can see over the azimuth window every side can see, and a band that would leave a side's frame raises naming that side instead of clamping. `pose_rows()` and `VIEWPORT_THIRDS` are deleted, and every statistic that depended on the fraction sampler was re-measured: the 18-row table and its aggregates, the Wine/native agreement, the fog A/B, the cyan and horizon-veil A/Bs, the 3x7 ground grid, green dominance, the tone band's fog-floor shares, and the quad-visibility camera-overlap numbers.

## What shipped

- `camera_record`, `load_camera`, `camera_path`, `port_camera_record`, `camera_angles`, `visible_elevation`, `visible_azimuth`, `ray_fractions`, `shared_bands`, `band_box`, `pose_pitch` and `record_oracle_cameras` in `scripts/kf1_lighting.py`; `pose_measurements` and `compare_capture` require a record per side.
- Two CLI verbs: `--record-cameras` writes the oracle and port records for a whole comparison, `--record-camera` writes one frame's record with its FOV, axis, pitch and provenance. `port_capture_commands` emits a record line after each screenshot so a fresh capture cannot ship without one.
- 74 tests in `tests/test_kf1_lighting.py`, written first: the row and column mapping at pitch zero and at the two pitched poses, the axis and aspect handling, the shared-window intersection, and a match that would sample outside one side's frame.
- `docs/kf1-mountain-pass.md`: the camera-record schema, the two field-of-view paragraphs with how 73.74 was measured, the metric paragraph, the replaced 18-row table, and the re-measured dependent statistics.

## Corrections to the description

The description says the original's 85 is horizontal and so 37.6 vertical on the 2.69 aspect. That is wrong in a way that changes the sample: `bUseTrueWideScreenFOV=True` makes `DesiredFOV` the wide-screen horizontal value, and what the engine holds fixed across aspects is the vertical field, `2·atan(tan(85/2)/(4/3))` = 73.74 degrees, confirmed by edge registration at 73.5 to 74.0 on all twelve frames of both aspects. Matching uses 73.74 vertical for the original and 85 vertical for the port.

The description's mapping, `row = 0.5 + (pitch − elevation) / vFOV`, is linear in angle; the implementation uses the tangent relation, which is where a rectilinear frame actually puts a ray. The prototype's upper-band inversion quoted in the description (`spawn` 1.40 to 0.77, `road` 1.04 to 0.84) did not survive that correction: with the tangent mapping and the shared window clipped by all three sides, those bands read 1.26 and 1.07.

## What the matched metric changed

- It is stricter, not friendlier. The table's capture measured rmse 0.253 by fractions and 0.290 matched, at 12 bands inside 25% either way.
- The cyan skirt sheet sat in the middle elevation band, not the upper third. Hiding it takes `lake` middle 0.84 to 0.76 and `road` 0.89 to 0.83 while every upper ratio holds, so the earlier "upper region" reading was a frame-fraction artifact.
- The horizon veil's one claimed regression was an artifact too: matched, `exterior` middle goes 0.020 to 0.000 absolute luma error rather than the other way, and total error over the 18 bands falls 0.829 to 0.769.
- One band moved with no mechanism: `interior` upper 1.10 to 1.23 across the terrain weight fix, with 12.8% of that pose's pixels differing. Recorded as unattributed rather than folded into the explanation.

## Left open by this change

- The `spawn` ground band on the current build is 54.2% flat zone fog color (91.5% of the rows below the original's lowest visible ray, 23.1% of that pose's tone band), where the table's capture had 0.5% and both originals have 0.0%. The quad visibility filter uncovers it and its identity is unnamed; `small/rasterize.py` with `DUMP=` at that pose is the check. Until then the `spawn` lower ratio of 1.96 is not a lighting result.
- The sun glow's cells stop at 19 degrees of elevation because of the discarded 18.8-degree field reading; the range should widen to the followed horizon and the term refit.
- The tone tables are the pre-filter capture and should be re-taken once the sheet question settles.
- `TONE_BAND` and `KF2_TONE_TARGET` stay a frame-fraction band on purpose: the KF2 reference has no camera record and is a different level, so no ray can be matched, and re-deriving the band would invalidate the target constants. The rationale is in the doc.
<!-- SECTION:FINAL_SUMMARY:END -->
