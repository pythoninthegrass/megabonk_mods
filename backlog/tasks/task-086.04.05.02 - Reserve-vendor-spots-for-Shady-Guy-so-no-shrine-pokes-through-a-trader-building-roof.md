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
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
