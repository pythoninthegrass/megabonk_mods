---
id: TASK-094
title: Replace preview encounter and boss tuning with shipped values
status: To Do
assignee: []
created_date: '2026-12-20 01:13'
updated_date: '2026-12-20 03:02'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.05
parent_task_id: TASK-084.05
priority: medium
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Several Desert and Graveyard numbers are preview tuning, not shipped values: grave chain health 2/3/4/6/8, coffin miniboss health 3, boss health scale 2.5, encounter placement, coffin miniboss alternation, and the Desert and Graveyard miniboss timeline events, which are not modeled. Shipped data to use: grave ghosts Ghost, GhostGreater, GhostPurple and GhostRed (EEnemy 16, 17, 40, 39) with hp 10, 20, 40, 100 and speed multipliers 1.5, 1.3, 1.15, 1.0 at size 2.5; the statue enemy (EEnemy 50, hp 320, damage 40, scale 4); Desert stage bosses Pharaoh1 to 3 (hp 8000, speed 7/7/3) and the Golem and Scorpion miniboss pool; Graveyard miniboss events at minutes 3, 7, 10 and 13. The preview's health units differ from native units, so a documented conversion is part of the work.

Graveyard ordinary pool (measured, see "Graveyard enemy pool" in docs/vita-offline.md): a harness map 8 run and a stock menu-started Graveyard Tier 1 run share one pool and the recorded StageGraveyard timeline is correct (start Ghost, a card draw every 60 s). The earlier zombies and skeletons were ordinary draws, not a harness difference. The ordinary pool is Ghost (start), Zombie, Head, Skeleton and Ghoul from 0 s, SkeletonArmored from 90 s, GhostGreater from 180 s, GhostPurple from 420 s and GhostRed from 720 s; the swarm events (Ghost at minute 4, GreaterGhost at 8, GhostPurple at 11, GhostRed at 14, 30 s each) are separate. The preview's Ghost-only ordinary spawns with tier joins at minutes 8, 11 and 14 differ from this and should draw from the table, with the swarms kept. The boss dungeon's overtime enemy (GhostInvincible, EEnemy 48) is separate and belongs to the crypt work.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A documented conversion between shipped hp and damage and the preview's health units exists, with fixtures.
- [ ] #2 The grave chain, statue, coffin minibosses and stage bosses use converted shipped values, with fixtures written red first.
- [ ] #3 Desert and Graveyard miniboss timeline events fire at the shipped minutes with the shipped pools.
- [ ] #4 Encounter placement rules are compared against a PC capture and differences are recorded.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
