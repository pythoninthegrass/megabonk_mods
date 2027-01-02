---
id: TASK-084.05.40
title: Add the gated tomes and pots to the Vita preview
status: Done
assignee: []
created_date: '2027-01-02T00:07:58Z'
updated_date: '2027-01-02T01:48:55Z'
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
- [x] #1 Each gated tome's quest condition, price, upgrade values and stat effect are recorded with their source from the pinned build
- [x] #2 The unlock screen lists each gated tome the preview implements, and a run offers it only once it is owned
- [x] #3 Each implemented tome changes the stats the PC changes, at every rarity, with host fixtures written first
- [x] #4 Pots appear in the preview as the pinned build places them, break, and count toward the XP Tome quest
- [x] #5 The Duration and Luck tome quests can be completed in the preview as the pinned build defines them
- [x] #6 Tomes the preview cannot follow are handled as the maintainer decides and documented
- [x] #7 A short patched Vita3K check on a scratch profile shows a gated tome bought, offered and taken, and a pot broken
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

Gated tomes on Steam build 21750826 (catalog TomeData and quest data; shop price = serialized price x 1.75, half to even). Format: quest; serialized/shop price; modifier.
- Armor: a_armorTome, 5000 sirOofieKills; 5/9; Armor Flat 0.12
- Attraction: a_attractionTome, 8 shrineSucc; 5/9; PickupRange Addition 0.75
- Blood: a_bloodTome, 12500 kills; 5/9; Lifesteal Flat 0.1
- Chaos: a_chaosTome, perfect third-stage charge shrines; 20/35; serialized MaxHealth Addition 0, random in code
- Cursed: a_cursedTome, stage boss in 5 min or less; price 12; Difficulty Flat 0.035
- Duration: a_durationTome, Axe level 10 (OnWeaponAddedOrUpgraded 0x3FD6A0); 5/9; DurationMultiplier Addition 0.15
- Luck: a_luckTome, OnEnemyDied 0x3F82C0 to EffectManager.TrySpawnLuckQuest 0x502020; 6/10; Luck Flat 0.08
- Quantity: a_quantityTome, 5000 projectilesFired; 5/9; Projectiles Flat 1
- Thorns: a_thornsTome, 250 aegisBlocks; 5/9; Thorns Flat 15
- XP: a_xpTome, 20 potsBroken (OnPotBroken 0x3FA280); 7/12

Remaining findings: a pot is broken by pressing interact. GetPotMoney 0x469BA0 is 30% of GetChestPrice(0), clamped 0 to 1000. The health pickup heals 33% of maximum (PlayerHealth.OnPickup 0x4295D0). Permanent luck per non-silver pot is (stageIndex x 0.5 + 0.5) x 0.005, x1.5 when big (ctor 0x473440). Chaos: one offer from upgradableStatsChaosAndGamble (shrine list minus JumpHeight), x1.4, then the level rarity multiplier (StatUtility.GetRarityValue 0x44DDD0).

Maintainer decisions: Thorns is added and stays locked until the Aegis exists; there is no Cursed Tome until Difficulty exists, and its quest still records.

Verification: task check, the offline, Forest, combat and combat-profile desktop builds and the offline VPK pass. A patched Vita3K run on a scratch profile (harness build, graybox, invulnerable) bought the Quantity Tome, broke 53 pots through harness teleports, completing a_xpTome, and was offered and took the Quantity Tome. Not run on a physical console.

Pot XP and health are dropped, as the maintainer asked. XP: up to 10 orbs that start at -20 PC units a second, ease to 50 toward the player and collect within 0.5 units, whatever the pickup range (Pickup.StartFollowingPlayer 0x4D7680, Update 0x4D7800, FixedUpdate 0x4D70B0). Health: a thrown orb (PickupOrb: mass 1, impulse 15, gravity 19.62, about 1.57 s) leaves a pickup ready 0.2 s later, taken within 4 PC units, even at full health (Pickup.OnTriggerStay 0x4D7240), healing int(max x 0.33). Gold stays immediate (MoneyUtility.SpawnMoney). A patched Vita3K run showed an XP orb and a health pickup that was taken on walking up.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Add eight gated tomes (Armor, Attraction, Blood, Chaos, Duration, Luck, Quantity, Thorns) with unlock rows, stat effects and the Duration, Luck and XP Tome quests, and add breakable pots on Forest and Desert with XP, gold, health and luck payouts. Page the unlock list, which no longer fit on one screen. Evasion tome cards now show a percent. The save format is unchanged.
<!-- SECTION:FINAL_SUMMARY:END -->
