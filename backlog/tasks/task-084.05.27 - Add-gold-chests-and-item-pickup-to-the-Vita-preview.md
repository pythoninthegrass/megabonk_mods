---
id: TASK-084.05.27
title: Add gold, chests and item pickup to the Vita preview
status: Done
assignee: []
created_date: '2026-12-28T14:49:13Z'
updated_date: '2026-12-28T20:35:59Z'
labels:
  - ps-vita
dependencies: []
documentation:
  - docs/vita-offline.md
modified_files:
  - vita/combat/loot.c
  - vita/combat/loot.h
  - vita/combat/combat.c
  - vita/combat/combat.h
  - vita/combat/render.c
  - vita/combat/main.c
  - vita/combat/harness.c
  - vita/combat/upgrades.c
  - vita/combat/upgrades.h
  - scripts/vita_content_tables.py
  - vita/build.sh
  - docs/vita-offline.md
  - docs/vita-runtime.md
parent_task_id: TASK-084.05
priority: high
ordinal: 421000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview has no gold and no way to obtain an item, so none of the catalog's items can be applied and the Golden tome is not offered. This provides the income, the chest and the run inventory that the item tasks build on. Offline preview only. Income, chest price growth, rarity odds and the luck and XP gain effects come from the pinned build; ask the owner when one cannot be established.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Kills pay gold as the pinned build does and the HUD shows it
- [x] #2 Chests appear, cost gold with the pinned price growth and grant an item with the pinned rarity odds, including luck
- [x] #3 Held items and their stacks persist across stage portals and show on screen
- [x] #4 The Golden tome is offered and changes gold income, and XP gain changes XP received
- [x] #5 Host fixtures are written red first, other builds keep their behavior and docs/vita-offline.md is updated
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
Pinned build findings: Enemy.GetMoney returns 1 for every enemy (GoldenGlove adds to it, with the item tasks); PlayerInventory.ChangeGold multiplies positive amounts by GoldIncreaseMultiplier and keeps a float total shown floored. GetChestPrice is RoundToInt(ChestPriceMultiplier * (30 * 1.22^n + 35n + 300(n-10) + 550(n-20) + 1200(n-30) + 2400(n-30) + 4500(n-30))), each step only past 10, 20, 30, 40 and 50 bought chests; n resets per run, not per stage. SpawnChests places RoundToInt(46 * ChestIncreaseMultiplier) * map multiplier chests, each free with 5%; free chests do not raise the price. GetItemRarity weights 70/15/6/1.5 by 1.5^(-(3-i) * 1.5 * ln(1 + luck)), then picks uniformly inside the rarity from the unlocked pool; an item at maxAmount leaves the pool. PlayerXp.AddXp multiplies by XpIncreaseMultiplier clamped to 0..10 and carries the fraction.

1. Red host fixtures for gold, price, rarity, chest open/take/discard, stage portals, Golden and XP tomes.
2. Generate the fresh-save item pool from the catalog.
3. Offline loot module, combat hooks, chest phase, HUD and chest window, input and harness.
4. Trace comparison for the other builds, desktop fixtures, VPK, Vita3K, docs.

Approximations: chest positions are random points on the preview's own maps; Golden Ring's legendary side roll depends on a save statistic the preview lacks and is left out.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Implemented in the offline preview: vita/combat/loot.c, chest phase, HUD gold and held-item list, XP Tome added so XP gain has a source. Evidence: host fixtures red first; 3611 pytest passed; combat, forest and profile simulation traces identical to before; Vita3K harness run on an isolated profile showed the price prompt, the chest window, taking the item and the held list. task check fails only on the 11 deno lint problems already on main, so DoD 1 is open. Not verified on a physical Vita, and no played (unassisted) run opened a chest.

Merged into main at the owner's request.

task check item accepted: its only failures were deno lint findings in the site's dev API script, unrelated to this work and present on main.
<!-- SECTION:NOTES:END -->
