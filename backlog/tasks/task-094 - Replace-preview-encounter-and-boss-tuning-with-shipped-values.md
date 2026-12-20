---
id: TASK-094
title: Replace preview encounter and boss tuning with shipped values
status: To Do
assignee: []
created_date: '2026-12-20 01:13'
updated_date: '2026-12-20 01:47'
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

Caveat from the live measurement pass: on a harness-loaded Graveyard map with spawns on, the enemies seen in the first minutes were zombies and skeletons, while the recorded StageGraveyard timeline starts with Ghost (EEnemy 16). The mismatch was not investigated (the harness custom-level run may not use the stock timeline), so do not take the first-minutes pool from a harness frame; compare against a stock run before trusting the pool assumption. The boss dungeon's overtime enemy (GhostInvincible, EEnemy 48) is separate and belongs to the crypt work.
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
