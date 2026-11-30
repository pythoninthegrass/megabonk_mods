---
id: TASK-086.03.04
title: Blend and align Mountain Pass terrain layers
status: Done
assignee: []
created_date: '2026-11-27 21:46'
updated_date: '2026-11-30T07:59:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.03
references:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
documentation:
  - docs/kf1-mountain-pass.md
  - docs/asset-bundles.md
parent_task_id: TASK-086.03
priority: high
ordinal: 307000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Consume the preceding layer inventory. terrain_primitive currently emits solid vertex color and no UVs. Use the layer masks in source order and the UE2 texture transforms, not a height or slope classifier. Preserve the existing 256×256 height samples, indexing, collision and 0.0385 scale. Extend the KF1 preview import as needed; do not wait on the release packaging task. Keep maps, baked textures and screenshots local.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A small asymmetric fixture verifies row/column orientation, a 50% blend, overlapping masks in slot order and different U/V repeat rates.
- [x] #2 prepare produces terrain material data loadable by the Unity preview; terrain vertices, collision indices and grounded anchors match the pre-texture baseline.
- [x] #3 Matched original KF1 and Megabonk views of the road shoulder and hillside show corresponding grass, dirt, rock and gravel boundaries and tiling; record poses and local evidence paths.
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
1. [x] Weight and UV math with the AC#1 fixture (commit 2c45da2).
2. [x] Confirm the mask row orientation against `heights`: correlate each exported mask with the heightmap's slope under all eight dihedral transforms. Rock peaks at identity (2.57x the mean slope; no other transform exceeds 1.45x) and Gravel is lowest there (0.23x), so masks map to samples unchanged. Pinned by a real-data test.
3. [x] Feed `prepare` the layer sources: `unpack_map` requires the parsed layers, every paintable layer's mask must be exported, and a layer whose diffuse is another layer's mask (slot 7) is decoration and is not painted.
4. [x] Emit the blend as one submesh per paintable layer: the base keeps the full 65536-vertex table byte-identical for the AC#2 baseline, later layers weld only the cells any corner of which they paint.
5. [x] Composite in the shader that is already there: each layer's weight goes into its own vertices as `rgba = [w,w,w,255]`, the base pass is OPAQUE and later passes blend One/One, so passes are order independent, no layer atlas and no new shader.
6. [x] Preview import: honor the additive layer mode and mipmap the tiled layer textures.
7. [x] Re-ran `prepare`, built the bundle (`task kf1:pack` at Unity 2023.2.22f1, `kf1` 78 MB up from 63), installed it, relaunched and captured all six poses. `road` shows rock on the cliff and gravel at the shoulder, `trader` shows dirt on the path, gravel lower right, grass on the shoulders and rock up the boulder. Evidence in `.tools/kf1/oracle/replay-terrain/`.
8. [x] Documented the mask orientation, the mask-as-diffuse rule, the additive layer blend, the per-layer tiling and the new capture directory in `docs/kf1-mountain-pass.md`.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The weight and UV math came first, tested before any shader exists: `terrain_layer_weights` composites the mask alphas in slot order, later slots painted over earlier ones, renormalized per vertex, with an uncovered vertex falling to the lowest occupied slot. `terrain_layer_uv` derives a layer's UVs from its `TerrainMatrix`, so the two axes tile at `UScale` and `VScale` instead of following the heightmap grid. `terrain_mesh`, collision and indices are untouched, so AC#2's comparison is still against the pre-texture baseline. Still open: the mask rows' orientation relative to `heights` is held only by the fixture, not yet by the six captured poses; slot 7's flat 127 gray diffuse needs a decision; and the per-layer submeshes plus the `Kf1TerrainSplat` shader are what carry any of this into the frame.

Pose comparison from the accepted capture (2026-11-30), against AC#3's matched-view requirement. Four of the six poses show the ground as a flat untextured mid-green plane where the original has distinct surfaces: the dirt-and-grass apron at `spawn`, the dirt path between cabin and boulder at `trader`, the bare dirt apron around the shed at `exterior`, and the marsh grass strip beyond the boardwalk at `lake`. At `road` the layer leaks rather than merely missing: large flat-green polygons with hard jagged outlines sit on top of the road surface and against the timber structure, and a green band runs up the rock face, so there are no shoulder boundaries to compare yet. At `trader` the same plane cuts the cabin's base at a hard horizontal line, which is a height problem at that anchor as well as a texture one. The poses and local evidence paths AC#3 asks to record are written down; the corresponding grass, dirt, rock and gravel boundaries themselves are not there yet. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.

Blend representation: per-layer submeshes, not per-vertex weight channels. The base (lowest occupied slot) keeps the whole 256x256 vertex table so the AC#2 geometry baseline holds byte for byte; each later layer welds only the grid cells any corner of which it paints, which is why Rock ships 8944 quads of the 65025. The importer's per-material texture cache stays unchanged.

Compositing without a splat shader: a layer's material is its exported diffuse and its weight is the vertex color `rgba = [w,w,w,255]`, so the existing `MegabonkLevels/Colors Vertex Tint` fragment (`tex2D(_MainTex, uv) * i.color`) scales each layer by its weight. The base pass is OPAQUE and writes depth; later passes set `alphaMode: ADD`, which the pack importer maps to `Blend One One` with ZWrite left on. Because the renormalized weights sum to 1, the summed passes reproduce UE2's `lerp(base, layer, alpha)` sequence, and addition being commutative makes the draw order of the layer passes irrelevant. Equal-depth LEqual lets them pass the base's depth.

Mask orientation is identity: mask cell (x, y) is heightmap sample (x, y). Decided by correlating each exported mask with the heightmap's slope under all eight dihedral transforms rather than by inspecting a bake. Rock's weighted mean slope is 2.57x the map mean at identity and never above 1.45x under any transform; Gravel is lowest at 0.23x; Grass, Forest and DecoGrass are flattest at identity. `test_the_exported_masks_share_the_heightmaps_row_and_column_order` keeps it pinned.

Slot 7 (`KF-MountainPass.Main_DecoGrass` used as its own diffuse) exports as a flat 127 gray and is the layer's mask, not a surface: `paintable_layers` drops any layer whose diffuse names another layer's mask, so it is not painted. Slots 5 and 9 are empty in this level.

Occupancy of the real masks over the 65536 samples: earth_1051 covers everything (constant alpha), grass_2589 paints 20 percent, GUP-MountainRock 11 percent, GUP-GravelRocks 5.5 percent, MudGround 21 percent, GUP-MountainGrass half the map with 49 percent fully painted. After renormalization the mean shares are 0.32, 0.01, 0.08, 0.04, 0.02 and 0.53.

AC#2 parity against the pre-texture baseline: regenerated the untextured document from `git show HEAD:scripts/kf1_mountain_pass.py` into `.tools/kf1-baseline/` and compared. Collision positions and indices equal, perimeter equal, the base terrain primitive's positions and indices equal (65536 verts over 65025 quads), and all 2155 brush meshes identical when compared by material name, which is the only stable key once the six terrain materials are appended first and shift every brush material index by 5. Terrain went from 1 primitive to 6 and materials from 214 to 220. `prepare` also had to be re-run to put canonical `.tga` texture paths back into `.tools/kf1/mesh.json` after an ad-hoc probe had written `.png` ones.

AC#3 matched views: `.tools/kf1/oracle/replay-terrain/` holds `port/<id>.png` for all six verified poses (same positions and rotations as the accepted capture, oracle frames copied into `shots/`, composites in `pairs/`, enlarged bands in `crops/`, poses in `verified-poses.json`, and `CAPTURE.md` with the build and the harness calls). At `road` the cliff carries `GUP-MountainRock`, the shoulder gravel and dirt, tarmac right, matching the original's boundaries. At `trader` dirt runs under the path, gravel sits lower right, grass on both shoulders and rock up the boulder, at tiling scales that correspond. The accepted capture's flat mid-green ground is gone at `spawn`, `trader`, `exterior`, `lake` and `interior`, and the `road` frame's flat-green polygons over the tarmac are now the rock and gravel surface they always were geometrically.

Two things the captures leave open, both recorded in `docs/kf1-mountain-pass.md`: the port's ground reads darker and cooler than the original at matched poses, which cannot be called a defect until one native-guest frame at `trader` replaces the Wine frame (Wine reads 2.05 to 2.30x the guest's mean luma); and whether slot 7's flat 127 gray really tints the 19% of the grid `Main_DecoFoliage` covers needs one native frame at such a spot.

`task kf1:pack` could not find Unity 2023.2.22f1 in `/Applications/Unity/Hub/Editor/2023.2.22f1` because the resolver's `probe()` never tried the Mac app-bundle layout; it looked for `<root>/Contents/MacOS/Unity`, `<root>/Unity` and `<root>/Unity.exe`, not `<root>/Unity.app/Contents/MacOS/Unity`. Fixed in the root Taskfile with a `<root>/*.app/Contents/MacOS/Unity` candidate, which keeps `tests/test_kf1_pack.py::test_no_taskfile_bakes_a_host_or_versioned_unity_path` honest because no literal host path appears.

Open terrain parity question from the textured pass: slot 7 uses KF-MountainPass.Main_DecoGrass as diffuse, with Main_DecoFoliage as its weight. The port omits this mask-as-diffuse layer (~19% grid coverage, flat 127 gray where weighted). A native guest close-up in a weighted region is needed to determine whether KF1 actually applies that tint.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Mountain Pass terrain renders its painted layers instead of one flat vertex color. `prepare` emits one submesh per paintable slot, lowest first: the base keeps the whole 256x256 vertex table (so samples, collision and grounded anchors are untouched) and each later layer welds only the cells any corner of which it paints. A layer's renormalized weight rides in its own vertices as `rgba = [w,w,w,255]` so the existing `MegabonkLevels/Colors Vertex Tint` fragment scales its diffuse; the base pass is OPAQUE and the layers are `alphaMode: ADD`, which the pack importer maps to `Blend One One` with depth write left on. Order independent, no splat shader, no atlas.

Mask orientation is identity, settled by correlating each mask with the heightmap's slope under all eight dihedral transforms (rock reads 2.57x the mean slope at identity, never above 1.45x elsewhere) and pinned by `test_the_exported_masks_share_the_heightmaps_row_and_column_order`. A layer whose diffuse names another layer's mask is decoration, which drops the flat 127 gray slot 7. `unpack_map` takes the parsed layers as a required keyword argument; `terrain_primitive` and `TERRAIN_RGBA` are gone.

AC#2 parity held: collision positions and indices, the perimeter, and the base primitive's positions and indices are equal to a baseline regenerated from `git show HEAD:scripts/kf1_mountain_pass.py`, and all 2155 brush meshes are identical compared by material name. Terrain went 1 to 6 primitives, materials 214 to 220. AC#3 matched views are in `.tools/kf1/oracle/replay-terrain/` (`CAPTURE.md`, `verified-poses.json`, `port/`, `pairs/`, `crops/`): rock on the cliff with gravel and dirt at the `road` shoulder, and dirt path, gravel band, grass shoulders and rock boulder at `trader`, with the flat mid-green ground gone at all six poses.

3142 Python tests pass (11 new), `task check` is green, and `docs/kf1-mountain-pass.md` gained the blend, the orientation, the mask-as-diffuse rule and the new capture directory. Two follow-ups are left open and documented: whether the port's darker, cooler ground is a defect needs one native-guest frame at `trader` (Wine reads 2.05 to 2.30x the guest's mean luma), and whether slot 7 really tints the 19% `Main_DecoFoliage` covers needs one native frame at such a spot. `task kf1:pack` also needed the Taskfile fix in 9cfa57f: the Unity resolver never probed the Mac `Unity.app` bundle layout.
<!-- SECTION:FINAL_SUMMARY:END -->
