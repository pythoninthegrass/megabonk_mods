---
id: TASK-084.05.12
title: Draw the Vita preview's Graveyard ordinary spawns from the measured pool
status: Done
assignee: []
created_date: '2026-12-21T04:58:00Z'
updated_date: '2026-12-21T06:29:26Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.11
parent_task_id: TASK-084.05
priority: medium
ordinal: 404000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview's Graveyard ordinary spawns are Ghost only, with Greater Ghost, Purple and Red joining at minutes 8, 11 and 14. Those minutes are the swarm events, not the ordinary pool. The measured PC behavior (see "Graveyard enemy pool" in docs/vita-offline.md) is: Ghost is the start card, then a card is drawn every 60 s at random from the map-flagged enemies whose `creditCost` fits the budget and whose `canSpawnAfterTime` has passed. Pool: Zombie, Head, Skeleton and Ghoul from 0 s, SkeletonArmored from 90 s, GhostGreater from 180 s, GhostPurple from 420 s and GhostRed from 720 s, with the shipped hp and speed in that table. The four 30 s swarms (Ghost at minute 4, GreaterGhost at 8, GhostPurple at 11, GhostRed at 14) are separate and stay. Unread inputs that bound the work: the credit budget formula behind `creditCost` (cost 1 entries were always eligible in the samples), whether Tier 2 and 3 change the pool, and the path that spawns SkeletonGold and SkeletonXp. The preview has no Zombie, Head, Skeleton, Ghoul or SkeletonArmored kinds, so this adds enemy kinds, art and actor-scale entries as well as the draw logic; hp must go through the conversion planned in TASK-094. Related: TASK-094 depends on the same table for the grave chain and miniboss events.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Graveyard ordinary spawns draw one card every 60 s from the measured pool, with each entry's cost and time gate, written as fixtures red first.
- [x] #2 The Ghost start card, the four swarms at minutes 4, 8, 11 and 14 and the miniboss events are unchanged by the pool change.
- [x] #3 Zombie, Head, Skeleton, Ghoul and SkeletonArmored exist as preview enemy kinds with shipped hp and speed converted through the documented conversion, and their actor-scale entries are added.
- [x] #4 The credit budget formula is read from the pinned build or the preview's eligibility rule is documented as an approximation with the cases it covers.
- [x] #5 docs/vita-offline.md describes the preview's pool as implemented and lists the remaining differences from the PC.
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
1. Write failing host fixtures for Ghost opening, 60-second card changes, cost/time gates, and the measured swarm windows.
2. Add the measured Graveyard roster, seed-based ordinary draws and a documented fixed budget approximation. Preserve coffin minibosses and final swarm behavior. Give the four measured timed swarms their own schedule since the preview previously represented them as ordinary pool joins.
3. Wire enemy stats, actor sizes and local art slots into the normal renderer, update the Vita guide, and run the pinned checks.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The new one-minute spawn fixture reproduced the Ghost-only behavior before the implementation. Host fixtures now cover the opening roster, RNG advancement at the 60-second boundary, per-kind cost and time eligibility, spawned HP and chase speed, all four 30-second swarm windows, and the existing coffin keys and boss clear. Desktop rendering fixtures exercised sprite mappings and the graybox fallback. The VitaSDK VPK built and passed package validation. No device playthrough was performed.

The previous preview represented the later swarm times as ordinary joins. The four timed swarms now run alongside ordinary spawns under the shared cap. Coffin minibosses and the final swarm keep their existing behavior. Scripted PC miniboss events were already absent and remain open. The preview uses a fixed 1.5-credit budget, Ghost-relative HP conversion, and provisional display sizes for Head, Ghoul, and SkeletonArmored. The five new kinds have distinct grayboxes and local sprite override slots. No game art was added to the repository. The stock credit algorithm, higher-tier pool behavior, and special skeleton spawns remain unresolved.

Vita3K verification on the gameplay code from `1504bf4`, using an assisted debug build in an isolated portable profile. Sir Oofie started Graveyard Tier 1 at seed 1 with ordinary spawns enabled. Live counts were 20 Ghosts at tick 28, 3 Ghosts and no other kinds at tick 3489 (0:58.15), and 2 Ghosts plus 1 Zombie at tick 3625 (1:00.42). The first ordinary card draw produced a Zombie. The emulator shut down cleanly. Screenshots and JSON state samples are kept locally under `.tools/evidence/graveyard-vita3k-1504bf4/`.

The debug harness now reports live `enemyKinds` counts and recognizes the five new Graveyard names in kill results. The focused AddressSanitizer and UndefinedBehaviorSanitizer harness fixture passed.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Graveyard now starts with Ghost and draws one eligible ordinary card every 60 seconds. Five new enemy kinds use measured HP and speeds with documented conversions, actor scales, distinct grayboxes, and optional local sprite overrides. The four measured swarm windows run independently of ordinary draws, while existing coffin and final-swarm behavior is preserved. The fixed 1.5-credit budget and remaining PC differences are documented. The pinned task check passed (3,090 .NET tests and 3,582 Python tests passed, one Python skip and one expected failure), the desktop renderer fixtures passed, and the Vita VPK passed package validation.

Vita3K also verified the first ordinary draw in an assisted Graveyard Tier 1 run. Seed 1 showed only Ghosts at 0:58.15 and a Zombie alongside Ghosts at 1:00.42.
<!-- SECTION:FINAL_SUMMARY:END -->
