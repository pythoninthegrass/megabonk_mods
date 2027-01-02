---
id: TASK-084.05.40
title: Add the gated tomes and pots to the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-02T00:07:58Z'
updated_date: '2027-01-02T00:11:54Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.39
  - TASK-084.05.30
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
type: feature
ordinal: 431000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview offers 13 tomes that have no PC gate, plus the XP Tome, which no run can unlock. Ten enabled tomes are gated on the pinned build: Armor, Attraction, Blood, Chaos, Cursed, Duration, Luck, Quantity, Thorns and XP. Add them with their unlock quests, purchase rows and stat effects, and add breakable pots so the XP Tome quest can be completed.

Gating quests from the catalog: Armor 5000 kills as Sir Oofie; Attraction 8 magnet shrines; Blood 12500 kills; Chaos every charge shrine on a Tier 3 run without leaving a zone; Cursed a stage boss within 5 minutes; Duration the Axe upgraded to a given level; Luck a percent drop chance on kill; Quantity 5000 projectiles; Thorns 250 Aegis blocks; XP 20 pots in one run. Confirm each against the build.

Establish stat formulas, the Chaos tome's random stat choice, the Cursed tome's difficulty effect, pot placement, health, drops and the quest counts from the pinned build before implementing. Runtime enemy scaling is tracked in TASK-094.02. Ask before deciding what the preview does for a tome whose quest or effect it cannot follow, such as Thorns without the Aegis.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each gated tome's quest condition, price, upgrade values and stat effect are recorded with their source from the pinned build
- [ ] #2 The unlock screen lists each gated tome the preview implements, and a run offers it only once it is owned
- [ ] #3 Each implemented tome changes the stats the PC changes, at every rarity, with host fixtures written first
- [ ] #4 Pots appear in the preview as the pinned build places them, break, and count toward the XP Tome quest
- [ ] #5 The Duration and Luck tome quests can be completed in the preview as the pinned build defines them
- [ ] #6 Tomes the preview cannot follow are handled as the maintainer decides and documented
- [ ] #7 A short patched Vita3K check on a scratch profile shows a gated tome bought, offered and taken, and a pot broken
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Establish each gated tome and the pot from the pinned build: quest handler, price, upgrade values, stat effect, Chaos stat choice, Cursed difficulty effect, pot placement, health and drops. Record sources.
2. Ask the maintainer about tomes the preview cannot follow (Thorns needs the Aegis; Cursed needs enemy scaling).
3. Write failing host fixtures for tome effects, unlock rows, quests and pots, then implement.
4. Update docs/vita-offline.md, run the desktop builds, the VPK, a Vita3K check and task check.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Findings so far from the pinned build (evidence under .tools/evidence/vita-gated-tomes-084.05.40 in the main checkout):
- Pots: RandomObjectPlacer.randomObjects spawns 40 small and 15 big per stage on maps without randomObjectsOverride (Forest, Desert). Graveyard overrides the list and has silver pots and pumpkins instead (GenerateInteractables 0x49C020).
- Breaking a pot (InteractablePot.Interact 0x472340): 45% XP of round(7.5% of the level total) + 3 (doubled when big, split into 10 orbs or fewer), 45% gold of 30% of the chest price (doubled when big), 10% health. A non-silver pot also adds permanent luck scaled by stage index.
- XP Tome quest: 20 pots broken in one run (OnPotBroken 0x3FA280).
- Chaos Tome: one random stat from the Chaos and Gambler list, its value times 1.4, scaled by rarity (CheckSpecialTomes 0x4304C0).
- Luck Tome quest: 0.01% per kill spawns a quest object (targetValueFloat 0.01, OnEnemyDied).
- Duration Tome quest: Axe upgraded to the target level, 10 (OnWeaponAddedOrUpgraded 0x3FD6A0).
- Still to establish: how the player breaks a pot, the health orb value, the luck per pot, the Chaos stat values and the Luck quest pickup.
<!-- SECTION:NOTES:END -->
