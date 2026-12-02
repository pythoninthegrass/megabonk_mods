---
id: TASK-086.04.05.01
title: 'Generate Mountain Pass shrine, chest and vendor spots to base-game density'
status: To Do
assignee: []
created_date: '2026-12-02T08:29:00Z'
updated_date: '2026-12-02T08:31:00Z'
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
- [ ] #1 The generated level carries 46 chest placements, all grounded, unburied, not too steep, reachable from the player spawn, and spaced from each other and from shrine and power-up spots
- [ ] #2 A run's total shrine count, extra Charge Shrines plus the guaranteed kinds, reaches 14, and the level supplies at least that many reachable shrine spots
- [ ] #3 Shady Guy is a guaranteed shrine kind, and every one of the vendor coordinates (137, 3, -168), (-157, 18, -9) and (-133, 13, 191) that passes the generator's existing buried, steepness and reachability checks becomes a vendor spot; each that fails is reported in the skipped list with its reason, and no check is loosened or bypassed
- [ ] #4 No chest, shrine, vendor or power-up spot lies on or beyond the dark border, and no placement remains at or near (4, -19, -284)
- [ ] #5 Warehouse and Conker Colors generator output is unchanged
- [ ] #6 Tests are written first and cover the counts, the vendor coordinates and skip reporting, the border exclusion and the unchanged Warehouse and Conker output
- [ ] #7 docs/kf1-mountain-pass.md records the targets, their base-game source, that they are tunable, and which vendor coordinates were skipped and why
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
