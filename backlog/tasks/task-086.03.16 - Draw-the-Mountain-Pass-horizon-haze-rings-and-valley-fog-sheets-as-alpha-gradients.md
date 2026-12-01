---
id: TASK-086.03.16
title: >-
  Draw the Mountain Pass horizon haze rings and valley fog sheets as alpha
  gradients
status: Done
assignee: []
created_date: '2026-11-30T23:20:00Z'
updated_date: '2026-12-01T06:02:00Z'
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
- [x] #1 The fog ring material's blend mode is derived from the exported skin properties or a documented measurement, with tests written first.
- [x] #2 The haze rings and valley fog sheets draw as gradients in the pack, and OuterHill and OuterTrees visibly sit at the horizon in a captured frame.
- [x] #3 The six poses are re-shot with editor mode off and upper and middle region luma and mean color are re-measured against the guest-native frames.
- [x] #4 docs/kf1-mountain-pass.md updates the per-setting table and per-view differences; no ripped assets, bundles or screenshots are committed.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The gap was two separate things, and only the second was about alpha.

**Blend modes came from the native audit log.** `prepare --csg` reads `.tools/kf1/native-materials.log` (the `KFSurfaceAuditCommandlet` output, columns `TEXTURE name bMasked bAlphaTexture bTwoSided`), so `KF-MountainFogRing2` and `GUP-GravelRocksScattered` became BLEND with depth write off and 66 materials went one-sided. Modes now OPAQUE 161, MASK 49, BLEND 18, ADD 5, MODULATE 3, TRANSLUCENT 1. It was an ordering fault, not a code fault: the log was newer than `mesh.json`, so the flags had never merged and the soft-alpha skins sat on the binary-alpha MASK/0.5 heuristic. `test_the_native_alpha_flags_reach_the_exported_materials` holds the line, red first with 14 offenders. Winding was checked before trusting `bTwoSided=False`: the dome and fog shells face inward, rock and props outward, so back-culling is safe.

**The dark horizon band was four small props riding on the camera.** `SkyZoneInfo1` holds the dome and four 2 to 4 m pieces (two `Hedgehog_fogring2` haze rings, one each of `GUP-OuterTrees` and `GUP-OuterHill` at DrawScale3D 0.005 to 0.05). All of them were flagged sky, so the shader drew the props at the camera position and their opaque grey skin veiled the lower sky; the band did not move when the camera rose 56 m, which is what ruled out world geometry. `unpack_map` now gates the flag on `mesh_radius` reaching `SKY_BACKDROP_RADIUS` (10 m). At `lake` the 40 to 50 per cent strip went RGB 73,69,52 to 90,87,68 against the original's 89,84,73, and the 46 to 56 per cent band from luma 50.1 to 63.5 against the original's 75.5; cyan stayed 0.00%.

Excluded by measurement, so nobody re-walks them: no height fog exists (no `FogHeight` keys in the T3D); the port's zone fog already equals `ZoneInfo7` exactly (RGB 62,65,67, -77 to 385 m); the dome's vertical mapping is right, fitted at `lake` against the dome texture over the sky rows (best fit -1.5 degrees, and the port's color tracks the texture's rows at every elevation); `OuterHill` and `OuterTrees` already sit where the original puts its range. The green wall down the left edge of `lake` is stock content, not pack geometry.

What the six poses still lack is light, not geometry: the sun's warmth in the sky and the fog on the valley floor, both filed as TASK-086.03.17 and TASK-086.03.18.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Two commits. `fix(kf1): keep sky-zone props too small to be backdrops in the world` gates the sky flag on the primitive's own vertex reach (tests first, red on the pebble case), and the earlier `test(kf1)`/`docs(kf1)` pair carries the native blend flags into the exported materials. `task check` green at 3254 tests. Poses re-shot in `.tools/kf1/lighting/kf1shader-sky-pebbles/` with editor mode off, measured in its `measurements.json`: 18 regions, 2 materially closer to native (`lake` middle 0.058 to 0.033, `road` middle 0.041 to 0.024 absolute luma error), 1 further (`exterior` middle 0.003 to 0.017, where the removed veil had been compensating), total absolute luma error 0.739 to 0.715. No ripped assets, bundles or screenshots committed.
<!-- SECTION:FINAL_SUMMARY:END -->
