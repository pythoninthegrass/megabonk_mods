---
id: TASK-086.03.22
title: Honor the original Mountain Pass terrain visibility
status: Done
assignee: []
created_date: '2026-12-01T21:03:00Z'
updated_date: '2026-12-02T00:55:00Z'
labels:
  - kf1
  - terrain
dependencies:
  - TASK-086.03.13
  - TASK-086.03.20
documentation:
  - docs/kf1-mountain-pass.md#the-lighting-the-level-asks-for
  - docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses
modified_files:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
  - docs/kf1-mountain-pass.md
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
- [x] #1 The KF1 terrain renders only quads marked visible in the authored export, consistently across all texture layers; tests cover sparse words, bit order and grid orientation.
- [x] #2 Terrain decoration does not appear on hidden quads; tests cover the visibility boundary.
- [x] #3 The render-only change preserves collision, reachable placements, and the deck and pier at lake.
- [x] #4 Matched native and port captures across the six landmark poses verify the coverage change, including removal of the spurious terrain wall from the sampled lake rays. Document the bitmap interpretation and any remaining coverage differences.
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
Bitmap interpretation, measured from .tools/kf1/export (not assumed):
- One bit per quad, quad index = row * 255 + column, row 0 is the heightmap's bottom row (world y minimum), column 0 the world x minimum, bit 0 of a word is the lowest index. Words are signed 32-bit; absent indices are all zero.
- Bit set = the quad is drawn. 1258 words, 28,102 set bits, so 36,923 of 65,025 quads are hidden.
- Evidence: the four row/col x flip layouts are rotations of each other, so bit order came from run length (lsb 20.7 mean run vs msb 14.0, and msb renders shear into diagonal combs). Orientation came from the lake view: only row-major with no row flip removes the spurious wall on all 20 sampled rays from -38..-12 deg while keeping all 25 real terrain hits on the +6..+30 deg side; column-major layouts also blank the interior pose's terrain entirely. The outer ring of quads is hidden in all four directions, which is what the original's skirtless terrain border needs.

Steps:
1. Tests first in tests/test_kf1_mountain_pass.py: sparse words and absent indices, signed words, bit order, row-major orientation, absent property draws everything, hidden quads drop from every layer, decoration skips hidden quads at the boundary, collision and placement keep the full mesh.
2. Parse QuadVisibilityBitmap in parse_terrain_layers alongside the other TerrainInfo1 properties.
3. Filter render quads in terrain_layer_primitive (used by every layer, base included) and skip hidden quads in deco_instances.
4. Keep terrain_mesh, collision_triangles, floor_placement and walls on the full heightmap so collision, reachable placements, the deck and the pier are untouched.
5. Rebuild the bundle, relaunch, capture the six landmark poses, document the interpretation in docs/kf1-mountain-pass.md.

Regression at world (-128, 37, -69): render mask clears quad (76, 99) while the collider remains. Add a failing test for bitmap rows at the 256-sample heightmap stride and discard padding-column bits. Fix the decoder, regenerate and build the pack, and check the reported location and lake coverage before closing.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The reported location maps to row 76, column 99. The repaired mesh contains both base triangles for that cell with the same 138,590 collision triangles as before. The corrected bitmap restores all 221 sampled first terrain hits at spawn (84 with the wrong stride) and leaves all 20 sampled first hits on the spurious left lake wall hidden. task check: 3,310 passed, 1 skipped, 1 xfailed; lint passed. The live check requires loading the rebuilt pack in a fresh run.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
## What shipped

- `parse_terrain_layers` reads `TerrainInfo1.QuadVisibilityBitmap(index)` into `quad_words`; `quad_visibility` expands the sparse signed words to one bit per quad (index `row * 255 + column`, bit 0 the lowest, absent words all hidden, `None` when the export carries no bitmap), `quad_is_visible` is the single query, and `terrain_visible_indices` filters `terrain_mesh`'s own triangles so the base agrees with it by construction.
- The filter reaches every rendered quad: the base and the five added layers through `terrain_layer_primitive`, the scatter through `deco_instances`. `terrain_mesh`, `collision_triangles`, `floor_placement` and `walls` still take the whole heightmap, so collision, placements, the lake deck and the pier are untouched.
- Nine tests, written first, in `tests/test_kf1_mountain_pass.py`: word and bit order, sparse and signed words, words past the grid, an absent bitmap drawing everything, hidden quads out of every layer, the base kept under a layer that covers it, terrain triangles hidden while collision stays whole, decoration off hidden quads at the boundary, and the base's triangles equal to `terrain_mesh`'s for the marked quads.
- `docs/kf1-mountain-pass.md` gains "Which quads the terrain is allowed to draw": the interpretation, the evidence for it, the before/after counts, and three measured consequences. The comparison table there is re-shot against the filtered build, and the sampler that produced the ray figures is `.tools/kf1/lighting/small/quad-march.py`.
- Committed as fix(kf1): draw only the Mountain Pass terrain quads the export marks visible.

## What the capture shows, and what it does not

- Pack rebuilt, level reloaded, six landmark poses captured. Base quads 65,025 to 28,102, `Main_Rock` 8,944 to 3,943, `Main_Gravel` 4,693 to 2,785, decoration cards 22,218 to 8,057 after anchor clearance, collision indices 415,770 and perimeter walls 59 unchanged, `mesh.json` 65 MB to 52 MB. The generated level JSON is unchanged byte for byte.
- At `lake` the steep bare wall over the valley haze is gone and the deck, rails and pier stand where they did: all 20 sampled terrain hits in the -38 to -12 degree wedge disappear while the 25 real hits on the +6 to +30 degree side survive. Those rays now reach the valley's fog sheet, which reads RGB 163, 116, 86 against the original's 98, 97, 92, where the wall had read 61, 59, 44. The lower band's port/native ratio moves 1.04 to 0.98.
- `trader` loses no ray's only terrain hit. `interior` gains terrain rather than losing it: 20.5% to 67.2% of its lower-frame rays reach the ground and the median first hit rises from 329 to 1008 units. Every first hit at all six poses is on a marked quad.
- Not confirmable from the oracle: the port's camera reaches 42.5 degrees below the horizon where the original stops at 18.8, and below that line at `spawn` the frame is now 78% fog sheet where the unmarked apron ground used to be. No oracle frame looks that far down, and collision still covers the same ground.

## Left open by this change

- The veil's own brightness and color, which belongs to the fog task: with the wall out of the way the sheet reads far brighter and warmer than the original's.
- The keyed decoration cards that draw black, visible at the `trader` bottom edge now that the grass cards which covered them stand on hidden quads.
- The haze figures quoted in the earlier lighting sections were measured through the wall and need re-taking before the sun glow's amplitude is adjusted again.

## Bitmap stride regression fixed

The original 255-bit stride conflated the drawable grid with the 256-sample heightmap. The decoder now discards the last sample column and row and packs valid bits for the render grid. The reported forest tile at (-128.07, 37.20, -69.12) renders after reinstall and relaunch, and the player stays supported. The six live captures in `.tools/kf1/lighting/kf1shader-stride-fix/` confirm the textured spawn apron and the open haze wedge beside the lake boardwalk. The spawn lower fog-color share fell from 54.2% to 0.52%. The generated level JSON is byte-identical and the old 255-stride measurements are labeled historical in the docs. `task check` passed (3,310 passing tests).
<!-- SECTION:FINAL_SUMMARY:END -->
