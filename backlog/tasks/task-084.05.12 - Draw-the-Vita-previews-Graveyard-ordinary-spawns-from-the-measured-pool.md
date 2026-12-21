---
id: TASK-084.05.12
title: Draw the Vita preview's Graveyard ordinary spawns from the measured pool
status: To Do
assignee: []
created_date: '2026-12-21 04:58'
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
- [ ] #1 Graveyard ordinary spawns draw one card every 60 s from the measured pool, with each entry's cost and time gate, written as fixtures red first.
- [ ] #2 The Ghost start card, the four swarms at minutes 4, 8, 11 and 14 and the miniboss events are unchanged by the pool change.
- [ ] #3 Zombie, Head, Skeleton, Ghoul and SkeletonArmored exist as preview enemy kinds with shipped hp and speed converted through the documented conversion, and their actor-scale entries are added.
- [ ] #4 The credit budget formula is read from the pinned build or the preview's eligibility rule is documented as an approximation with the cases it covers.
- [ ] #5 docs/vita-offline.md describes the preview's pool as implemented and lists the remaining differences from the PC.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
