---
id: TASK-086.04.05.02
title: >-
  Reserve vendor spots for Shady Guy so no shrine pokes through a trader
  building roof
status: In Progress
assignee: []
created_date: '2026-12-02T20:58:00Z'
updated_date: '2026-12-12 06:34'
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
- [x] #1 A level can list vendor-only spots, in the same position format as `shrineSpots`, that only the Shady Guy kind may use; every other shrine kind skips them, and the field is documented in docs/level-format.md and accepted by level validation.
- [x] #2 Every run places a Shady Guy on each vendor spot that is available, without relying on the random extras or kind ranges to supply them.
- [x] #3 Each placed Shady Guy's type (rarity) is drawn at random per run; the set of possible types and how it is drawn is documented, and a test shows more than one type occurs across seeds.
- [x] #4 The Mountain Pass generator writes its three trader coordinates as vendor-only spots, still under the existing floor, buried, border, reachability and steepness checks, and no shrine kind other than Shady Guy is placed at any of them in the regenerated level.
- [x] #5 Levels that do not use the new field, including Warehouse, Conker Colors and the starter level, behave and generate exactly as before.
- [x] #6 Tests are written first and cover the vendor-only restriction, the all-spots-filled guarantee, the random type draw and the unchanged output of the other levels.
<!-- AC:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Write, run, and commit failing tests for the vendor placement path and the attempt for every vendor spot. Extract the decisions into ExtraShrines and wire the runtime patch to use them. Verify unchanged generator output for Warehouse, Conker Colors, and the starter level, plus C# serialization without vendorSpots. Run task check on the authoring Mac, record exact results and any remaining gaps, and leave the task open.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Level field `vendorSpots` added to the level file, equality, validation, `LevelSettings.CopyTo` and the live-edit copy. `ExtraShrines.Enabled` is true for a non-empty list; `VendorRarities` and `PickVendorRarity` are pure and unit-tested. The Mountain Pass generator writes its trader coordinates to `vendorSpots` through the same `place_vendors()` checks and keeps them out of `shrineSpots`.

The game's `InteractableShadyGuy.Start` rolls its own rarity, so setting `rarity` at instantiation was overwritten. A Harmony postfix on `Start` now applies the queued draw (`VendorRarityQueue`, keyed by instance id), then sets the material and rebuilds `items` and `prices` through `FindItems()` and `UpdatePrices()`.

Verified in the game (Windows build, authoring Mac, regenerated level, editor mode): the three vendor spots each got a Shady Guy with a drawn rarity (Rare, Legendary, Legendary in the last run); `query-objects` showed `rarity` 3, 3, 1 on them, with 3 items and 3 prices each, not doubled; no other shrine kind stood at a vendor coordinate; `vendors spawned=3 spots=3` and the plan still placed 14 of 14. The regenerated level has 3 `vendorSpots` and 15 `shrineSpots`.

Placement coverage was committed before implementation (`daba185`); the red run failed to compile at the two missing placement methods. The runtime uses the tested path decision and placement loop (`ac22c94`). A vendor-only level can try its authored vendor spots even without generic shrine spots or tile ground. The pure loop attempts all three configured vendor spots in order with an empty shrine plan, continues past a failed placement, and draws once per attempt from the shrine plan stream. Generic authored placement reads `ShrineSpots` directly and the tile path generates its own points; neither reads `VendorSpots`. The vendor pass selects only Shady Guy prefabs. The existing rarity test still covers all three rarities across seeds.

Regenerated the Warehouse and Conker Colors test fixtures from the verified local inputs. The Warehouse and Conker Colors generated JSON matched their pinned digests; the starter builder matched the checked-in level. Explicit checks found no `vendorSpots` key in any of the three generated levels, and the C# serializer test confirmed that a missing key stays absent after serialization. Levels without vendor spots keep the existing authored or tile path and make no vendor draws. None of the three levels was replayed in game for this pass.

The mod compiled against the game assemblies with 0 warnings and 0 errors, and the installer checks passed. C#: 2981 passed, 0 failed, 0 skipped. Focused Python (Warehouse, Conker Colors, starter, Mountain Pass): 307 passed, 9 skipped; all nine skips were missing Mountain Pass artifacts. The full Python run within `task check`: 3065 passed, 7 failed, 287 skipped, 1 xfailed, 4 errors. Five failures in `tests/test_kf1_lighting.py` required the missing `.tools/kf1/export/KF-MountainPass.t3d`; two failures in `tests/test_pcode_lift_differential.py` and four setup errors in `tests/test_pcode_lift_x87.py` were caused by x86-64 executables failing to launch with “Bad CPU type in executable.” No other failures were reported. The check stopped before lint, so DoD #1 stays unchecked.

The vendor's displayed material remains unverified. No game process was running for the optional screenshot, and the placement-path change was not replayed in game.

Follow-up on the authoring Mac with the Mountain Pass, Warehouse, and Conker Colors exports present: the mod compiled against game assemblies and the installer checks passed. C#: 2981 passed, 0 failed, 0 skipped. Focused Python: 315 passed, 1 failed. Full Python within `task check`: 3317 passed, 5 failed, 1 skipped, 1 xfailed, 40 errors. The focused failure also occurred in the full run: `tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws` reported the generic `shrineSpots` coordinate `(31.724, 18.4848, 88.704)` as unreachable. The test and its Python inputs were unchanged by the C# placement fix. The four other failures were two in `test_pcode_lift_differential.py` (linker rejected `-fuse-ld=lld`), one in `test_native_call_probe.py` (Ghidra rejected the configured JDK), and `test_native_runtime_probe.py::test_missing_export_is_fatal_before_initialization` (`host_timeout` instead of `exports_missing`). The 40 errors were in `test_lift_*`. Lint was not reached; DoD #1 remains unchecked.

The already-running Mountain Pass session logged three reserved vendors (Rare, Legendary, Legendary). The `megabonk` MCP screenshot `.tools/evidence/vendor-rare-front-mbp.png` shows the Rare vendor at `(137, 0.669, -168)` wearing the blue Rare hat; the material dump also reported the `ShadyGuyRare` material and its Rare texture. The Legendary screenshots were obstructed. This verifies the Rare appearance on that running build; the game was not relaunched on the newly compiled DLL.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
