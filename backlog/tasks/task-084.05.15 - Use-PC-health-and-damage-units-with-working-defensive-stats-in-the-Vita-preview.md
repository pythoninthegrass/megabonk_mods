---
id: TASK-084.05.15
title: >-
  Use PC health and damage units with working defensive stats in the Vita
  preview
status: To Do
assignee: []
created_date: '2026-12-27T21:21:48Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.13
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: enhancement
ordinal: 409000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The player has 6 hit points standing for 100, and enemy HP is normalized to the character's starting weapon damage, so every character one-shots a Ghost and percentage or small flat stats cannot be expressed. Several offered tomes do nothing as a result, and passives and items would too. The maintainer approved moving to PC units with unscaled base EnemyData stats. Runtime tier, stage, time and Difficulty scaling is out of scope and stays in TASK-094.02.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Player and enemy health and damage are in PC units, with enemy base stats from the generated tables and no runtime scaling
- [ ] #2 Armor, evasion, max health, regeneration, shield recharge and lifesteal follow host fixtures taken from the pinned build's formulas
- [ ] #3 The Health, Shield, Evasion and Regeneration tomes change play
- [ ] #4 A host fixture reaches and defeats the first boss on each map, or the difficulty change is recorded and accepted by the maintainer
- [ ] #5 docs/vita-offline.md states the units and what is still unscaled
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
