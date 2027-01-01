---
id: TASK-084.05.21
title: Add reroll, skip and banish to the Vita level-up screen
status: In Progress
assignee: []
created_date: '2026-12-27T21:22:05Z'
updated_date: '2027-01-01T02:08:39Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.20
documentation:
  - docs/vita-offline.md
modified_files:
  - vita/combat/combat.c
  - vita/combat/combat.h
  - vita/combat/main.c
  - vita/combat/render.c
  - vita/combat/render.h
  - vita/combat/shop.c
  - vita/combat/test_offline_levelup.c
  - vita/combat/test_forest_play.c
  - vita/combat/test_shop.c
  - tests/test_vita_offline_play.py
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 415000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The level-up screen only allows picking one of the offers. The stock game grants reroll, skip and banish counts through the silver shop.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Reroll, skip and banish work on controller input with shop-granted counts per run
- [x] #2 A banished entry does not return in that run
- [x] #3 Host fixtures cover exhausted counts and an emptied pool
- [x] #4 A short patched Vita3K check uses all three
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
Research first, then implement; stop and ask if the pinned build contradicts an acceptance criterion or a value cannot be established.

1. Read docs/vita-offline.md (Shop, XP and levels, Items, Weapons) and the level-up code in vita/combat.
2. Establish from the pinned build (il2cpp dump, native code, serialized assets), per action: consumption, reroll draw and repeats, skip grant, banish targets and pool removal, screens offering the actions, emptied pool behaviour, stock controller bindings. Record a value/source table.
3. Write failing host fixtures: consumption, exhausted counts, banished entry never returns in the run, banishes reset next run, emptied pool, deterministic reroll under fixture seed.
4. Implement using the existing game.refreshes / game.skips / game.banishes; no save format change.
5. Verify: focused tests, task vita:offline:desktop, task vita:forest:desktop, task vita:offline, patched Vita3K check on a scratch profile, task check. PCH-2000 deferred.
6. Update docs (pending items for missing systems), record results, commit on feat/vita-levelup-actions. No merge or push.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Research from pinned build (GameAssembly SHA-256 4350A7AE...3D9E). Price per use: 0, then 5*2^(n-1)+15(n-1) gold (0,5,25,50,85,140), counted separately per action per run (LevelupScreen.GetShopToolPrice, Skip, Refresh, StartBanish, Banish). Each needs count > 0 and gold >= price; charges gold, decrements count, increments used. Refresh keeps the screen and redraws offers, rarity and modifiers independently, so repeats are possible (UpgradePicker.ShuffleUpgrades, InventoryUtility.GetRandomUpgrades). Skip closes the screen and grants nothing; the level is already gained. Banish: press Banish, then pick an unowned offer; it leaves the pool for the run and the screen closes with nothing granted; an owned offer shows CANT_BANISH and spends nothing; Cancel leaves banish mode (UpgradePicker.SelectUpgrade, UnlockUtility.GetAvailableWeapons/Tomes). Screens: level-up shows all three; Moai shows refresh and skip only; Shady Guy none; chest has banish only (ChestWindowUi.BanishButton, banishes the offered item and leaves it); charge/balance/greed shrine and microwave none (LevelupScreen.ShowLevelupScreen branches, EncounterUi). Button hidden while the run never had a charge of that kind (RefreshUtilityButtons). Pool: fewer than 3 candidates shows fewer offers, no filler; zero closes the screen with nothing; maxed player gets no screen (EncounterWindows.OnLevelUp, IsPlayerMaxed). Controller: no dedicated Rewired action for the three (MyInputManager); they are UI buttons pressed with UISubmit, banish mode leaves on UICancel. Physical button mapping and on-screen button order are serialized assets and not established.

Scope: level-up screen only. Moai reroll/skip and chest item banish are listed as pending in docs/vita-offline.md.

Verification: host fixtures (test_offline_levelup.c for the rules, test_forest_play.c for the controller path; the rule fixtures were run failing before the implementation, the controller fixture was written first but not run failing on its own), task vita:offline:desktop, task vita:forest:desktop, task vita:combat:desktop, task vita:offline, task vita:forest, harness VPK build, task check (3496 passed, 157 skipped, 1 xfailed).

Patched Vita3K check, scratch profile with a written save (Refresh, Skip and Banish level 2), harness build, invulnerable: free reroll, refusal to banish the held Sword, banish of the Agility Tome, skip, 5 gold reroll, and no effect at zero charges. Later offers were too few to show the banished tome stays away; the host fixtures cover that. Captures are in .tools/evidence/vita-levelup-actions in the main checkout. PCH-2000 not run.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Vita level-up screen now has reroll, skip and banish, spending the run's shop charges and gold as the pinned build does. Banishes last for the run. No save format change. Physical button mapping and PC button order are not established; the preview uses Cross, Circle and the order Reroll, Skip, Banish. Moai and chest actions are pending. Awaiting review; not merged or pushed.
<!-- SECTION:FINAL_SUMMARY:END -->
