---
id: TASK-084.05.15
title: >-
  Use PC health and damage units with working defensive stats in the Vita
  preview
status: Done
assignee: []
created_date: '2026-12-27T21:21:48Z'
updated_date: '2026-12-28T06:30:56Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.13
documentation:
  - docs/vita-offline.md
modified_files:
  - scripts/vita_content_tables.py
  - tests/test_vita_offline_content.py
  - tests/test_vita_offline_play.py
  - vita/combat/character.c
  - vita/combat/character.h
  - vita/combat/combat.c
  - vita/combat/combat.h
  - vita/combat/harness.c
  - vita/combat/render.c
  - vita/combat/test_forest_play.c
  - vita/combat/test_offline_content.c
  - vita/combat/test_offline_defense.c
  - vita/combat/test_offline_desert.c
  - vita/combat/test_offline_fall.c
  - vita/combat/test_offline_final_boss.c
  - vita/combat/test_offline_grave.c
  - vita/combat/test_offline_graveyard.c
  - vita/combat/test_offline_heightfield.c
  - vita/combat/test_offline_sword.c
  - vita/combat/test_offline_util.h
  - vita/combat/upgrades.c
  - vita/combat/upgrades.h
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
- [x] #1 Player and enemy health and damage are in PC units, with enemy base stats from the generated tables and no runtime scaling
- [x] #2 Armor, evasion, max health, regeneration, shield recharge and lifesteal follow host fixtures taken from the pinned build's formulas
- [x] #3 The Health, Shield, Evasion and Regeneration tomes change play
- [x] #4 A host fixture reaches and defeats the first boss on each map, or the difficulty change is recorded and accepted by the maintainer
- [x] #5 docs/vita-offline.md states the units and what is still unscaled
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Branch feat/vita-offline-pc-units. Offline preview only (COMBAT_OFFLINE); Forest-only, combat, profile and benchmark keep behavior, proven by before/after simulation traces.

1. Take defensive formulas from GameAssembly.dll (SHA-256 4350A7AE...3D9E) in headless Ghidra; use OpenBonk only to locate methods.
2. Red host fixtures for health/damage units, armor, evasion, max health, regeneration, shield recharge, lifesteal and the four tomes, each with values traced to native code.
3. Record first-boss time-to-kill before the change. Stop and ask the maintainer about bosses that cannot be defeated or take much longer, and about graybox actors with no single PC EnemyData.
4. Implement; verify with pytest, desktop fixtures, VPK, task check and a Vita3K HUD check; update docs/vita-offline.md.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Maintainer decisions: Forest Stage 1 and 2 bosses keep graybox health (8 and 20 starting weapon hits) as an exception to AC #1; Forest normals are Goblin with every fourth GoblinStrong; the final swarm uses base ghost stats; the 1 s contact cadence stays, with the PC cadence filed as TASK-084.05.25.

Formulas were read from the pinned GameAssembly.dll in headless Ghidra 12.1.4. The save format stores no health or damage values, so it needs no migration.

Time to kill per first boss, host fixture, starting weapon, boss held, player invulnerable, before -> after, in the order Sir Oofie / Fox / CL4NK: Forest Stage 1 8.8/10.6/2.7 s unchanged; Desert Pharaoh1 999/1199/333 -> 909/1199/666 s; Ghost King 62499/74999/20833 -> 56818/74999/41666 s.

Difficulty effects: CL4NK (40 HP, shield starts empty) dies to one Forest stage boss hit before the shield charges; the overtime ghost kills an unshielded, unevaded player on touch; fall damage is reduced by armor and can be evaded.

Verification: focused pytest 39 passed; offline, forest and combat desktop fixtures and VPK builds passed; before/after whole-state traces for combat, profile and forest are identical. Vita3K check was harness-assisted in a copied isolated profile (HUD in PC units); no hardware or unassisted play test. task check fails only in deno lint on site/scripts/dev-api.mjs, as on main; its pytest step passed (3607 passed, 1 skipped, 1 xfailed).

Closed with the Definition of Done item 'task check passes' unchecked, by maintainer decision: task check fails in deno lint (no-node-globals in site/scripts/dev-api.mjs), a failure that predates this work and is unrelated to it.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The offline preview now counts health, shield and damage in PC units with base EnemyData stats, and applies armor, evasion, max health, regeneration, shield recharge and lifesteal from the pinned build's formulas. Forest Stage 1 and 2 bosses keep graybox health. Offensive stats and the XP curve remain for TASK-084.05.16, and the PC contact cadence for TASK-084.05.25. Focused pytest, desktop fixtures and VPK builds passed; task check fails only on the pre-existing deno lint error.
<!-- SECTION:FINAL_SUMMARY:END -->
