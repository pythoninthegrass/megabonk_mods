---
id: TASK-086.04.05.02
title: >-
  Reserve vendor spots for Shady Guy so no shrine pokes through a trader
  building roof
status: To Do
assignee: []
created_date: '2026-12-02T20:58:00Z'
labels:
  - kf1
dependencies: []
references:
  - scripts/kf1_mountain_pass.py
  - src/MegabonkLevels.Mod/extra_shrines_patch.cs
  - src/MegabonkLevels.Mod/extra_shrines.cs
  - src/MegabonkLevels.Mod/level_file.cs
  - src/MegabonkLevels.Mod/level_settings.cs
documentation:
  - docs/level-format.md
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04.05
type: enhancement
ordinal: 357000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Mountain Pass level lists its three trader-building coordinates (137, 3, -168), (-157, 18, -9) and (-133, 13, 191) in `shrineSpots`, which the mod reads as one flat list with no per-spot kind. Any shrine kind can therefore land there, and a tall one pokes through the building roof (seen near (138, 3, -174) in a playtest). A Shady Guy (the vendor) belongs in these buildings and fits inside; other shrine kinds do not. The mod needs a way to reserve a spot for Shady Guy only, and every run should fill all three vendor spots, each with a randomly chosen Shady Guy type (rarity, such as legendary or epic) rather than a fixed one.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A level can list vendor-only spots, in the same position format as `shrineSpots`, that only the Shady Guy kind may use; every other shrine kind skips them, and the field is documented in docs/level-format.md and accepted by level validation.
- [ ] #2 Every run places a Shady Guy on each vendor spot that is available, without relying on the random extras or kind ranges to supply them.
- [ ] #3 Each placed Shady Guy's type (rarity) is drawn at random per run; the set of possible types and how it is drawn is documented, and a test shows more than one type occurs across seeds.
- [ ] #4 The Mountain Pass generator writes its three trader coordinates as vendor-only spots, still under the existing floor, buried, border, reachability and steepness checks, and no shrine kind other than Shady Guy is placed at any of them in the regenerated level.
- [ ] #5 Levels that do not use the new field, including Warehouse, Conker Colors and the starter level, behave and generate exactly as before.
- [ ] #6 Tests are written first and cover the vendor-only restriction, the all-spots-filled guarantee, the random type draw and the unchanged output of the other levels.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Level field `vendorSpots` added to the level file, equality, validation, `LevelSettings.CopyTo`, and the live-edit copy. `ExtraShrines.Enabled` is true for a non-empty list; `VendorRarities` and `PickVendorRarity` are pure and unit-tested (every rarity occurs across 100 seeds; a seed is deterministic). The Mountain Pass generator writes its trader coordinates to `vendorSpots` through the same `place_vendors()` checks and keeps them out of `shrineSpots`.

Proven here: field round trip, equality, copy, validation, the pure rarity draw, generator output (vendor coordinates in `vendorSpots` only, rejected ones in `skipped` only), Conker Colors output unchanged. Counts: C# 2973 passed, 0 failed; `tests/test_kf1_mountain_pass.py` and `tests/test_conker_colors.py` 192 passed, 16 skipped. Full `uv run pytest`: 3006 passed, 346 skipped, 1 xfailed, 7 failed, 4 errors; all 11 are unrelated to this change: 5 in `test_kf1_lighting.py` read the gitignored `.tools/kf1/export/KF-MountainPass.t3d`, and 6 in `test_pcode_lift_*` run x86-64 binaries that fail with "Bad CPU type in executable" on this arm64 host.

Not proven: the patch behaviour. AC1 "every other kind skips them" holds by construction (generic placement reads only `shrineSpots`) but has no test. AC2 and the in-game half of AC3 and AC4 need the game. `task check` was not run. AC1, AC2, AC3, AC4 and AC6 stay unchecked for that reason.

In-game checks for the reviewer: whether `InteractableShadyGuy.rarity` set right after instantiation makes Start pick the matching material and item list is UNVERIFIED; the namespace of `EItemRarity` is also unverified.

### Uncompiled changes
All in `src/MegabonkLevels.Mod/extra_shrines_patch.cs`; `live_edit_patch.cs` gets one added named argument `VendorSpots: _randomizationSettings.VendorSpots,`.
- `Spawn`: the skip-pass early return also requires `settings.VendorSpots is not { Count: > 0 }`; new `vendorKinds` array added to `poolKinds`; two calls to `SpawnVendors(...)`, one after `SpawnAtAuthoredSpots` and one before the final tile-path log.
- New method `SpawnVendors`.
- `TryPlaceAtSpot`: new optional parameter `string vendorRarity = null`, a call to `SetVendorRarity` and the rarity in the log line.
- New method `SetVendorRarity` using `EItemRarity` and `InteractableShadyGuy.rarity`.
<!-- SECTION:NOTES:END -->
