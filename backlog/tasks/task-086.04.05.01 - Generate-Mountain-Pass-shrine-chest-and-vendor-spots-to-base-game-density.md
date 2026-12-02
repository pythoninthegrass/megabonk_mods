---
id: TASK-086.04.05.01
title: 'Generate Mountain Pass shrine, chest and vendor spots to base-game density'
status: Done
assignee: []
created_date: '2026-12-02T08:29:00Z'
updated_date: '2026-12-02T19:06:00Z'
labels: []
dependencies: []
references:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
  - scripts/build_thps_level.py
documentation:
  - docs/kf1-mountain-pass.md
  - docs/development.md
parent_task_id: TASK-086.04.05
type: enhancement
ordinal: 356000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The level generator (`scripts/kf1_mountain_pass.py`, tests in `tests/test_kf1_mountain_pass.py`) currently emits 9 chests and 8 shrine spots with 2 to 3 extra Charge Shrines, a Warehouse-sized budget on a much larger map. The base game's `SpawnInteractables` uses 46 chests and 14 shrines per stage, so Mountain Pass feels bare. Vendor coverage is also thin: only one of the four `ShopVolume` actors survives as a spot, and Shady Guy is not among the guaranteed shrine kinds.

This is the generator-only slice of task-086.04.05, meant to be verifiable with pytest alone. The in-game "multiple runs" coverage check and the invisible-floor egg verification stay on task-086.04.05, and the targets below are starting values for the maintainer to tune after playtesting. The Warehouse and Conker Colors generators share the shrine constants from `scripts/build_thps_level.py`; their output must not change.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The generated level carries 46 chest placements, all grounded, unburied, not too steep, reachable from the player spawn, and spaced from each other and from shrine and power-up spots
- [x] #2 A run's total shrine count, extra Charge Shrines plus the guaranteed kinds, reaches 14, and the level supplies at least that many reachable shrine spots
- [x] #3 Shady Guy is a guaranteed shrine kind, and every one of the vendor coordinates (137, 3, -168), (-157, 18, -9) and (-133, 13, 191) that passes the generator's existing buried, steepness and reachability checks becomes a vendor spot; each that fails is reported in the skipped list with its reason, and no check is loosened or bypassed
- [x] #4 No chest, shrine, vendor or power-up spot lies on or beyond the dark border, and no placement remains at or near (4, -19, -284)
- [x] #5 Warehouse and Conker Colors generator output is unchanged
- [x] #6 Tests are written first and cover the counts, the vendor coordinates and skip reporting, the border exclusion and the unchanged Warehouse and Conker output
- [x] #7 docs/kf1-mountain-pass.md records the targets, their base-game source, that they are tunable, and which vendor coordinates were skipped and why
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
1. Border rule (maintainer chose a margin from drawn quads, and asked that the egg not spawn above a chasm): make_level takes the decoded QuadVisibilityBitmap (`visible`, same as unpack_map). A spot more than BORDER_MARGIN (about 10 Megabonk units, tunable) from any drawn quad is beyond the dark border and is skipped and reported. Measured on the export: egg (4,-284) is 44.6 units from drawn ground, vendors (137,-168) and (-157,-9) are 7.4 and 4.9, vendor (-133,191) is on a drawn quad. Spots also keep the existing grounded/steepness checks, so none rests over a drop. prepare passes `visible` through.
2. Vendors: VENDOR_COORDINATES in Megabonk space, snapped to the floor, run through the existing floor, buried, reachable, steepness and border checks; each pass is appended to shrineSpots, each failure goes to skipped with its reason. Shady Guy is prepended to guaranteedShrineKinds for this level only.
3. Shrine budget: SHRINE_TOTAL = 14; extraShrines = extraShrinesMax = 14 - guaranteed kinds; shrine spots fill from ShopVolume, vendors, then farthest-point path nodes up to at least 14 reachable spots.
4. Chests: CHEST_COUNT = 46; KFRandomItemSpawn first, then farthest-point path nodes, each spaced from other chests, shrine and power-up spots; same checks.
5. Warehouse and Conker keep their shared constants untouched; add a test pinning their level output.
6. Tests first in tests/test_kf1_mountain_pass.py, then code, then docs/kf1-mountain-pass.md (targets, base-game source, tunable, skipped vendors and why), `task check`, conventional commit with no attribution.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Border rule was chosen by the maintainer: margin from drawn quads (BORDER_MARGIN 10 units), after a first probe with row and column swapped overstated how many spots an undrawn-quad rule would drop. Measured: egg (4,-284) is 44.6 units from drawn ground, vendors (137,-168) and (-157,-9) 7.4 and 4.9 units. Test fixture note: test_shrine_spots_include_grounded_path_nodes_beyond_the_maximum_shrine_count got more path nodes because the 15-spot budget exceeded its 14 candidates; its assertion is unchanged.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Mountain Pass level generation now targets base-game density: 46 chests (CHEST_COUNT), 14 shrines per run (SHRINE_TOTAL) from 15 spots, Shady Guy guaranteed (5 guaranteed kinds + 9 Charge Shrines). The three trader-building coordinates are floor-snapped and run through the existing buried, border, reachability and steepness checks, then added as shrine spots; failures are reported as `Vendor (x, y, z): <reason>`. All three pass on the current export. A spot more than BORDER_MARGIN (10 units) from any drawn terrain quad is dropped as beyond the dark border; the nearest placement to the egg point (4,-284) is 54.4 units away. Chests keep CHEST_SPACING (8 units) from each other, shrines, power-ups, spawn and boss. Warehouse and Conker output is pinned by hash tests and unchanged. Verification: task check passes (3334 passed); regenerated `.tools/kf1` level via `prepare --csg` holds 46 chests and 15 shrine spots. The regenerated mesh.json changes decoration clearing, so the kf1 pack bundle needs `task kf1:pack` on the Unity box before the in-game check, which stays on TASK-086.04.05."
<!-- SECTION:FINAL_SUMMARY:END -->
