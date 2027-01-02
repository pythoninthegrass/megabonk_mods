---
id: TASK-084.05.48
title: Add Shady Guy and the microwave to the Vita preview's Forest
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:47Z'
updated_date: '2027-01-02T02:03:52Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.44
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 9000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Two Forest interactables that change an item build are missing: Shady Guy, a merchant, and the microwave, which cooks an item into another.

**Already known**
- Shady Guy is a prefab in the same pool as the pressed shrines and takes an equal share of the 14 draws a stage. That draw already happens and leaves nothing (docs/vita-offline.md, "Pressed shrines").
- He has one rarity, a list of items and a price for each, and leaves after a purchase. Native: `InteractableShadyGuy` `FindItems` 0x4CD230, `UpdatePrices` 0x4CD980, `Interact` 0x4CD400, `OnShadyGuyDone` 0x4CD5F0.
- The microwave has a rarity, a number of uses left, a cooking time and an explosion. See the `InteractableMicrowave` class in the il2cpp dump, including its `CookItem` coroutine.
- `SpawnInteractables.SpawnOther` (0x49D4F0) is the place to look for the microwave's count.

**Still to establish**: how many items he offers, rarity odds, price formula, whether leaving without buying ends him, microwave count, which items it takes and gives, its uses, cooking time and what the explosion means.

**Decided, do not reopen**
- Forest only for now.
- Show both in the existing reward panel with the usual choose and confirm buttons. Use graybox stand-ins with a sprite slot, as chests do.
- Offer only items the preview gives an effect, as chests do, and use the existing rarity and item code in `loot.c`.
- The quests that need the microwave stay as they are unless their condition works with no extra code.

Establish unknown PC values from the pinned build's native code or a measured PC run, and record the source. If sources disagree or a value cannot be found, stop and ask instead of guessing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Offers, rarity, prices, counts, uses, cooking time and the explosion are recorded with their source from the pinned build
- [ ] #2 Host fixtures are written red first and stay green under ASan and UBSan
- [ ] #3 Shady Guy fixtures cover the offers, a purchase, too little gold, leaving, and unchanged counts for the shrines that share his draw
- [ ] #4 Microwave fixtures cover valid and invalid items, the cooking time, the result's rarity and running out of uses
- [ ] #5 Harness interact accepts shady-guy and microwave as types, and dismiss-offers can choose or close both panels
- [ ] #6 The Forest-only, combat, profile and benchmark builds are unchanged
- [ ] #7 A patched Vita3K run on a scratch profile shows it working, with harness-assisted steps labeled
- [ ] #8 docs/vita-offline.md describes the new behavior and lists any remaining difference from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
