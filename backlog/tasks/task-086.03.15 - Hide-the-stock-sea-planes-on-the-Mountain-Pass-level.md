---
id: TASK-086.03.15
title: Hide the stock horizon skirt on the Mountain Pass level
status: Done
assignee: []
created_date: '2026-11-30T23:20:00Z'
updated_date: '2026-12-01T04:45:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.14
parent_task_id: TASK-086.03
priority: medium
ordinal: 319000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A flat cyan band crosses the Mountain Pass horizon in the outdoor poses. It is not the game's sea planes: disabling Water, Water (1), both Underwater quads and FloorIsLava left all six frames unchanged. It is the stock arena skirt, WorldEdgeTop (and its pair WorldEdgeBot, m_TerrainForestEdge on Toon/Lit Tri Planar Normal), which sits far enough out to saturate in the game's built-in exponential-squared fog, whose color is RGB 0,123,157 and matches a sampled band pixel of RGB 3,121,154. The skybox and the camera background are also ruled out: clearFlags is Skybox so the background color never reaches the screen, and a solid magenta clear left the band untouched. The fix is scoped by a pack manifest field so stock maps keep their horizon by construction. See docs/kf1-mountain-pass.md, "The cyan horizon band".
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The stock horizon skirt is hidden on the Mountain Pass level only, with a failing test written first for the scoping rule: name matching and the roll-up across a level's referenced pack manifests.
- [x] #2 A stock map keeps its horizon skirt and water unchanged, shown by renderer state and a captured frame.
- [x] #3 The six poses are re-shot with editor mode off with no cyan band at the horizon, and the upper and middle region luma and mean color are re-measured against the guest-native frames.
- [x] #4 docs/kf1-mountain-pass.md records the real mechanism and drops the sea-plane gap; no ripped assets, bundles or screenshots are committed.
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
Hidden via a pack manifest rule. unity/pack-authoring/packs/kf1/manifest.json sets hideStockHorizon; PackManifest parses it and stock_horizon.cs holds the name match (WorldEdgeTop/WorldEdgeBot, clone suffix stripped, case-insensitive) and the roll-up; LiveEditPatch.ApplyStockHorizon switches the renderers off at generation-complete and restores their prior state on the next generation, leaving colliders so the arena still bounds play.

Measured with the cyan classifier (g > 90 and b > 90 and g - r > 45 and b - r > 45, stride 2) over the six poses with editor mode off, in .tools/kf1/lighting/kf1shader-no-horizon/: cyan pixel share goes lake 7.81% -> 0.00%, exterior 6.63% -> 0.00%, road 5.24% -> 0.00%, interior 2.17% -> 0.00%, spawn 0.58% -> 0.00%, trader 0.40% -> 0.00%. At lake row 340 the band pixel RGB 2,122,155 becomes RGB 121,120,91, the dome's haze. Upper-region luma ratios against the guest-native frames are unchanged by the hide (lake upper 0.442 against 0.444, spawn upper 1.40), so the lighting fit needs no refit.

Stock evidence: loading levels/example-forest.mblevel.json in the same session restores WorldEdgeTop and WorldEdgeBot to enabled along with Water, Water (1), both Underwater quads, FloorIsLava and the four Lava quads, and that frame paints 15.88% cyan, the vanilla look. material_dump reports 0 renderers for this level, so the evidence is query_objects renderer state plus the captured frame.

The task premise was wrong and is corrected in the docs: the sea planes are not involved, and the earlier note blaming the sky's cyan on the camera background was also wrong. What remains at the horizon is TASK-086.03.16: under the dome the band now reads as a dark olive sheet with a green wall at the left of lake, not the original's valley haze.

Tests: tests/MegabonkLevels.Tests/stock_horizon_tests.cs (14 cases) and four hideStockHorizon parse cases in pack_manifest_tests.cs, written before the implementation; tests/test_kf1_pack.py pins the manifest field. task check green (2898 xUnit, 3252 pytest). Committed as 10f998f.
<!-- SECTION:FINAL_SUMMARY:END -->
