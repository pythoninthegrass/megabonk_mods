---
id: TASK-084.05.20
title: Add the silver shop and stock silver income to the Vita preview
status: In Progress
assignee: []
created_date: '2026-12-27T21:22:03Z'
updated_date: '2026-12-31T21:04:03Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.19
documentation:
  - docs/vita-offline.md
modified_files:
  - vita/combat/shop.c
  - vita/combat/shop.h
  - vita/combat/test_shop.c
  - vita/combat/combat.c
  - vita/combat/combat.h
  - vita/combat/main.c
  - vita/combat/render.c
  - vita/combat/render.h
  - vita/combat/unlocks.c
  - vita/combat/unlocks.h
  - vita/combat/upgrades.c
  - vita/combat/upgrades.h
  - vita/combat/test_forest_play.c
  - tests/test_vita_offline_play.py
  - vita/build.sh
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 414000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The eight shop upgrades (silver gain, refresh, skip, banish, weapon slots, tome slots, boombox, toggler) are absent, and silver is a stand-in of one per minute on a kill instead of the stock pickup.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 All eight entries show catalog price growth, maximum level, quest gate and refund rule
- [x] #2 Purchases and refunds persist across relaunch
- [x] #3 Entries whose effect depends on missing systems are listed as pending
- [x] #4 Silver income follows the pinned build's rule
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
Branch feat/vita-silver-shop, in a dedicated worktree from main at 4bcc3b9.
1. Research on the pinned build (Steam build 21750826): silver award rule, and each of the eight shop entries' price growth, maximum level, quest gate and refund rule, from the content catalog, .tools/il2cpp_dump, native code and serialized assets. OpenBonk only as a pointer. Review the value/source table with the maintainer before implementing; stop on any contradiction with an acceptance criterion or any value that cannot be established.
2. Red host fixtures: price growth, maximum level, quest gates, refunds, silver income, persistence across relaunch, loading a save written before this change.
3. Implement shop state on the existing MFR3 kind 7 entries, the shop screen, stock silver income, and grant/persist reroll, skip and banish counts (no level-up actions).
4. Verify: focused tests, task vita:offline:desktop, task vita:forest:desktop, task vita:offline, a patched Vita3K purchase/refund/relaunch check on a scratch profile, task check. No PCH-2000 work.
5. Update docs/vita-offline.md, record results here, commit on the branch. Merge and push left for review.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pinned build findings (GameAssembly SHA-256 4350a7ae...; native code plus serialized ShopItemData):
- Price: first level is `price`, then round_half_even(price * mult^L) + L * linearIncrease (GetLevelPrice, RVA 0x38E850). No 1.75 multiplier.
- Refund returns the last price paid (RefundShopItem 0x410A30). Gate is quest completed, not claimed. Weapons and Tomes allow one level per completed slot quest (GetMaxLevel 0x38E9B0).
- Charges: level plus one free skip, refresh and banish after 3, 6 and 9 deaths (InitSkipRefreshBanish 0x4E0380).
- Silver: CheckSilver 0x469230 / SpawnSilver 0x46B070: a kill pays 1 when the timer has passed, next = now + 60 / stat 49. Tier 1.0/1.1/1.2 (Graveyard 1.2); final swarm 1 + 7 * min(t/240, 1) rounded to 2 decimals. The clock is unpaused time and is not reset per run.
No acceptance criterion was contradicted and no value was left unestablished.

Verification: host fixtures and vita:offline:desktop written red first; vita:offline:desktop, vita:forest:desktop, vita:offline and task check (3495 passed, 157 skipped, 1 xfailed) pass. Patched Vita3K, scratch profile, COMBAT_HARNESS=ON build, seeded save: bought Silver Gain, Refresh, Weapon and Tome Slots, refunded Refresh and rebought it; after relaunch the levels and silver matched, a weapon slot refunded and rebought, and a run started. The silver rate and save compatibility are covered by host fixtures only.

Pending effects: refresh, skip and banish actions (counts are saved and set on the run), Boombox, Toggler. a_boombox and a_toggler are not recorded by the preview, so those two stay locked.
Known differences: silver is counted at the kill, not at pickup about a second later; pots, tumbleweeds and challenge bonuses are absent.
PCH-2000 not tested. Merge and push left for review.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Adds a Shop tab to the Vita preview's unlock screen with all eight upgrades (buy, refund, prices, gates, caps, pending marks), replaces the silver stand-in with the pinned build's timer, tier and final swarm rule, raises tome slots from the Tomes upgrade, and persists refresh, skip and banish levels for the level-up actions. Existing MFR2 and MFR3 saves load unchanged.
<!-- SECTION:FINAL_SUMMARY:END -->
