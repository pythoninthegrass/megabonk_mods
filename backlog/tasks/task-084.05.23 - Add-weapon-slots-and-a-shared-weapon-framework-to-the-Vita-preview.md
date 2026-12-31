---
id: TASK-084.05.23
title: Add weapon slots and a shared weapon framework to the Vita preview
status: Done
assignee: []
created_date: '2026-12-27T21:22:12Z'
updated_date: '2026-12-31T19:12:03Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.13
  - TASK-084.05.16
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 417000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A run has only the character's starting weapon, and every weapon except the Sword behaves as a homing, bouncing dagger, so the Firestaff has no burst or burn and the Revolver is not a gun. The other 26 weapons, and the characters that start with them, depend on a framework with slots and per-weapon behavior. Behavior is readable from the pinned build and OpenBonk, which is a reconstruction and needs checking against native code.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A run has two weapon slots, or four with the shop upgrade, and level-up offers include unowned weapons while a slot is free
- [x] #2 Sword, Firestaff, Revolver and Wireless Dagger run through the framework with their own behavior, including the Firestaff burst and burn and straight Revolver shots
- [x] #3 Each weapon's behavior fixtures cite the native or OpenBonk source
- [x] #4 A host stress fixture with four weapons and 240 enemies records tick time
- [x] #5 A short patched Vita3K check plays a run with two weapons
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
1. Fixtures first (vita/combat/test_offline_weapons.c, a four-weapon 240-enemy stress run, registered in tests/test_vita_offline_play.py); run them and see them fail.
2. Slots: UpgradeState.weapon_slots, 2 by default, 2 + shop Weapons level (max 4) from main.c (InventoryUtility.GetNumAvailableWeaponSlots). Unowned weapons join level-up candidates only while a slot is free and the weapon is not locked (InventoryUtility.GetRandomUpgrades, CanUnlockWeapons).
3. Framework: weapon definitions for Sword, Firestaff, Revolver and Wireless Dagger plus per-run slot state (cooldown, pending burst, projectile index); per-weapon upgrade flat and addition stats; projectiles tagged by weapon; damage, crit, size, knockback, proc and kill counters come from the weapon that hit, not the character.
4. Behavior from the pinned build (PC units, speed is units per 0.02 s fixed step, offline preview converts at 2.9 units per world unit): Sword hits once in a radius 5.25 zone 2.5 units ahead (ProjectileMelee); Revolver and Firestaff fly straight at the target chosen at launch (ProjectileBasic, ProjectileExploding); Firestaff explodes on first contact, radius 5, full damage to the struck enemy and 0.75 to the rest (ProjectileExploding.Hitscan); Dagger homes and bounces (ProjectileBluetooth); Revolver and Dagger skip a shot with no enemy in range (WeaponAttack.SpawnProjectile); first projectile takes the targeted enemy, later ones pick at random by the stock 0.75 ratio (EnemyTargeting).
5. Update render.c, unlocks, test and build source lists, then docs/vita-offline.md. Record host tick time, run the patched Vita3K two-weapon check, the focused tests, vita:offline:desktop, vita:offline and task check.
Open: (a) the pinned build applies no Burn from the Firestaff (no weapon or projectile code calls Enemy.AddDebuff; Burn comes from items such as Dragonfire), which conflicts with acceptance criterion 2; (b) the Wireless Dagger is quest locked behind a weapon the preview does not have, so a faithful lock makes it unobtainable.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Decisions from the maintainer: the Firestaff follows the pinned build and applies no Burn (the Burn wording in acceptance criterion 2 is contradicted by the build); the preview offers the Wireless Dagger even though the PC locks it behind a quest the preview cannot complete.

Validation (2026-12-31):
- Focused: pytest tests/test_vita_offline_play.py, test_vita_offline_save.py, test_vita_forest.py and test_vita_combat.py, 35 passed.
- task vita:offline:desktop passed; task vita:offline built the VPK with 0 errors and 0 warnings; task check: 3494 passed, 157 skipped, 1 xfailed, lint clean.
- Host stress (Apple M4 Max, -O2, 4 weapons, 240 enemies, 3600 ticks, 3 runs): mean tick 0.004 to 0.005 ms, worst 0.090 ms, at most 7 shots in flight. Enemies are packed around the player, so this does not load the shot array.
- Patched Vita3K, scratch portable profile, COMBAT_HARNESS build, graybox: Sir Oofie started from the character screen, took Wireless Dagger from a level-up with controller input, both weapons listed, Sword ring and Dagger shots captured. Assisted (invulnerable and teleport). Frames are under .tools/evidence/vita-weapons/ in the main checkout.
- AC #2: the Burn clause is not implemented, by maintainer decision to match the pinned build, which applies no Burn from the Firestaff (static analysis, cited in the fixture and docs/vita-offline.md). The rest of the criterion is covered by test_offline_weapons.c.
- test_desktop --sprite fails intermittently at the lose_run defeat check in test_forest_play.c: 11 of 120 runs on main at 2e6a1d4 and 6 of 60 on this branch. It predates this task and was not changed.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added a shared weapon framework to the Vita preview: two weapon slots (four with the shop Weapons upgrade), unowned weapons offered on level-up while a slot is free, and distinct Sword, Firestaff, Revolver and Wireless Dagger behavior from the pinned build, with per-weapon upgrades, cooldowns and kill counters. Differences from the PC, including no Firestaff Burn and the Dagger being offered while the PC locks it, are listed in docs/vita-offline.md.
<!-- SECTION:FINAL_SUMMARY:END -->
