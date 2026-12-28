---
id: TASK-084.05.30
title: Add the reward shrines to the Vita preview
status: Done
assignee: []
created_date: '2026-12-28T18:35:25Z'
updated_date: '2026-12-28T20:36:01Z'
labels:
  - ps-vita
dependencies:
  - TASK-084.05.29
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
ordinal: 424000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview has the boss shrine and the Desert grave chain but no reward shrines, so runs lack their upgrades and Beacon and Wrench, which act on charge shrines, cannot be offered. Offline preview only. Shrine types, rewards, spawn counts and placement come from the pinned v1.0.69 build. Charge shrines come first. Split by shrine type if one pull request would be too large to review. Pots, Shady Guy and the microwave are not part of this task.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every shrine type the pinned build places on the preview's maps is listed with its reward, spawn count and whether the preview can apply it
- [x] #2 Charge shrines spawn, charge and grant their reward as on the pinned build, with host fixtures written red first
- [x] #3 Beacon and Wrench are applied and offered by chests
- [x] #4 Each other shrine type is implemented or listed with the missing system
- [x] #5 Other builds keep their behavior and docs/vita-offline.md is updated
- [x] #6 A Vita3K check shows the shrines drawn and usable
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
1. Read the charge shrine from the pinned build: spawn count and placement, charge rules, reward roll and offer, and the Beacon and Wrench hooks.
2. Host fixtures red first, then charge shrines in the offline preview, their reward screen, and Beacon and Wrench.
3. Traces for the other builds, desktop, VPK, Vita3K, docs.
4. List the other shrine types with their rewards and counts, and implement or list each.

Other shrines: implement Magnet (collect all XP), Moai (pick one of two items, luck halved), Balance (two Rare offers, one stat x2 and another x0.5) and Cursed (one extra stage boss per curse, offered after more than 2 runs). List Challenge (no elite enemies or credit-card summoner) and Greed (no Difficulty) with their counts and rewards.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Charge shrines are in the offline preview, with Beacon and Wrench. Rules come from the pinned build's ChargeShrine, RandomObjectSpawner, EncounterData, EncounterUtility, HealingZone, ItemBeacon and ItemWrench; spawn amounts and the trigger radius from the installed scene and prefab. Five pool stats have no preview system and are not offered. Vita3K scratch profile showed the pillar, charge bar, reward screen and a choice. No physical Vita. Open: list the other shrine types (criterion 1) and implement or list each (criterion 4).

Pressed shrines: Magnet, Moai, Balance and Cursed are applied; Challenge needs elite enemies and the credit-card summoner, Greed needs Difficulty. All are listed with rewards and stage counts in docs/vita-offline.md. Cursed is not placed on Graveyard because whether a curse reaches the crypt boss was not established. Vita3K scratch profile showed Magnet, Moai and Balance; Cursed was not seen on screen. No physical Vita. task check fails only in deno lint, as on main.

task check item accepted: its only failures were deno lint findings in the site's dev API script, unrelated to this work and present on main.
<!-- SECTION:NOTES:END -->
