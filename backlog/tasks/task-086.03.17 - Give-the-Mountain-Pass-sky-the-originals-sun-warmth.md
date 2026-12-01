---
id: TASK-086.03.17
title: Give the Mountain Pass sky the original's sun warmth
status: Done
assignee: []
created_date: '2026-12-01T06:03:00Z'
updated_date: '2026-12-01T11:31:00Z'
labels:
  - kf1
  - lighting
dependencies:
  - TASK-086.03.16
parent_task_id: TASK-086.03
priority: medium
type: feature
ordinal: 330000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
At lake the port sky is close on brightness (upper-region port/native luma 1.08) and far off on color: the original's haze is warm (r-g about +23) where the port is neutral (+2), and inside its clouds the sun's own glow reaches RGB 245,181,107 while the port's brightest sky pixel sits near 147. The sky rows are one camera-pinned dome skinned GUP-MountainSky, multiplied by one flat _Kf1SkyTint, with no fog because Kf1Surface.shader applies zone fog only inside its if (_Kf1Lighting) block and sky materials never set _Kf1Lighting. SkyZoneInfo1 declares DistanceFogColor=(B=83,G=114,R=121), DistanceFogStart=0, DistanceFogEnd=2000, so the pack record already carries skyFogColor/Start/End and Kf1MountainPassPack binds them for sky pieces, but the shader ignores them. Decide between the sky zone's own distance fog, a sun-direction term from the level's Sunlight beam, and an HDR sun-glow term in the dome skin, and fit the choice against the six poses rather than by eye. See docs/kf1-mountain-pass.md, "The horizon veil that rode on the camera", and its remaining TODO.
<!-- SECTION:DESCRIPTION:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Comments

<!-- COMMENTS:BEGIN -->
created: 2026-12-01T11:31:00Z

---

Open number, left documented rather than chased: the elevation band directly above the peak overshoots, +40.7 measured against +18.7 predicted and +15.0 original at exterior, and +49.6 against +20.9 and +16.0 at lake, with luma about twice the original in the same cells. The term itself is excluded (the nine other near-beam cells agree with the model to a mean of 1.5 and a worst of 5.0). Candidates are the port's own post-processing answering the saturated core, or the original's horizon sitting above the followed line in those wedges. docs/kf1-mountain-pass.md records re-measuring after TASK-086.03.18's valley-floor fog settles the horizon line, before touching the amplitude again.

---
<!-- COMMENTS:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The dome now carries a sun-direction glow term in Kf1Surface.shader's sky branch, multiplied into the dome in linear light and weighted by a Gaussian in sine of elevation and by how far the ray faces the key light's azimuth. Sky-zone distance fog was rejected (one dome distance means a uniform term, and its color caps the dome near r-g +7 against the original's +39 peak band) and an HDR glow in the dome skin was rejected (GUP-MountainSky.tga's sky rows peak at r-g +4). Constants fitted per azimuth-wedge and elevation-band cell over the sky both games show, on the four open poses: SUN_GLOW_WARM (2.78,1.62,1.38), SUN_GLOW_SHAPE (32,2.61), SUN_GLOW_BAND (0.03,0.08), direction the key light's azimuth flattened to the horizon. interior and trader are guards, not targets: the dome paints 0.0% and 0.7% of their frames. Over the thirteen near-beam cells the mean gap to the original falls from 10.1 to 6.8 rg-points; whole-shared-sky r-g moves from +2.8 to +13.5 at exterior (original +6.1) and +2.5 to +16.2 at lake (original +6.6). A diagnostic build confirms the GPU reproduces the fitted predictor within 0.02 of the weight in the shader's own coordinates, which also rules out two sky pieces painting one pixel. task check green: 3262 passed, 1 skipped, 1 xfailed; markdownlint, ruff and the site's deno checks clean. Shipped as 2c45fe6.
<!-- SECTION:FINAL_SUMMARY:END -->
