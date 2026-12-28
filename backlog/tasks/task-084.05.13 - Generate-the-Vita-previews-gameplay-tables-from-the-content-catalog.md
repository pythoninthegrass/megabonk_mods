---
id: TASK-084.05.13
title: Generate the Vita preview's gameplay tables from the content catalog
status: Done
assignee: []
created_date: '2026-12-27T21:21:41Z'
updated_date: '2026-12-28T05:18:08Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
modified_files:
  - docs/vita-offline.md
  - scripts/build_vita_offline_content.py
  - scripts/vita_content_tables.py
  - tests/test_vita_offline_content.py
  - tests/test_vita_offline_gates.py
  - tests/test_vita_offline_play.py
  - vita/combat/character.c
  - vita/combat/character.h
  - vita/combat/combat.c
  - vita/combat/forest_progress.h
  - vita/combat/upgrades.c
  - vita/combat/upgrades.h
  - vita/combat/test_content_drift.c
  - vita/combat/test_offline_content.c
parent_task_id: TASK-084.05
priority: high
type: enhancement
ordinal: 407000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview copies tome, weapon-upgrade, enemy and encounter values by hand, and the table generator silently skips character stat types it does not know. As a result Sir Oofie's Armor (and modifiers on ten other characters) is dropped, and the Revolver has four of its six upgrade modifiers. Health units, quests, weapons and items all build on complete tables. The source is the locally compiled catalog (task vita:offline:content); generated output stays in ignored .tools/.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Weapon base stats and upgrade modifiers, tomes, character modifiers and passives, enemies, items, shop entries and quest rows are generated from the catalog
- [ ] #2 Hand-copied gameplay values that the catalog provides are removed from the C sources
- [x] #3 An unknown stat or modifier type fails the build unless it is named in an explicit ignore list, and a test covers both cases
- [x] #4 The generated tables contain all six Revolver upgrade modifiers and Sir Oofie's Armor
- [x] #5 Generated files stay under ignored .tools/ paths and docs/vita-offline.md describes what is generated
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
Branch feat/vita-offline-content-tables.

1. Red pytest in tests/test_vita_offline_content.py: rows for weapon base stats and upgrade modifiers, tomes, character modifiers and passives, enemies, encounters and timelines, items, shop entries and quests; an unknown stat or modifier type raises, and a name in the explicit ignore list is skipped. Red C fixture checking the generated rows against what the preview plays (six Revolver modifiers, Sir Oofie Armor).
2. Extend scripts/build_vita_offline_content.py to write typed data tables into .tools/vita-offline/. Keep stat modifiers as (stat, type, value) rows so Flat and Addition stay distinct.
3. Point vita/combat at the generated values. Revolver CritChance and CritDamage stay in the table but out of the level-up pool until offensive stats are applied, so offers and the RNG sequence do not change.
4. Open decision: whether the non-offline titles (Forest, combat, profile, benchmark), which build without the data checkout, keep literal copies or start requiring the generated header.
5. Update docs/vita-offline.md; run focused pytest, task vita:offline:desktop, the offline VPK build and task check against a main baseline.

Stays hand-written: values that live in game code (base stats, rarity multipliers, slot and level limits, price multiplier), Desert height curve, scene-only speed multipliers, starting weapon per character, preview graybox tuning.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Maintainer decision: only the offline preview reads generated tables. The Forest-only, combat, profile and benchmark builds keep their literals so they still build without the data checkout, and a test fails if a literal differs from the catalog. AC #2 is met for the preview only.

Value differences: the hand-written Revolver table had 4 upgrade modifiers, the catalog has 6 (adds CritChance Flat 0.1 and CritDamage Flat 0.2). The preview does not offer them, so play is unchanged. Unused struct fields also differ: Revolver critChance 0.05 and Sword projectileSpeed 1.0 are unset in the preview. All other compared values match. Checked against the pinned export, not re-read from the live game.

AC #2 left unchecked: the non-offline builds keep literals by maintainer decision, and desert.c still holds terrain scale and noise values that the catalog has for stages 1 and 3 (it lacks the height curve and stage 2 noise, and the Desert test builds without the tables).

DoD #1 left unchecked: task check builds and passes pytest (3606 passed, 1 skipped, 1 xfailed) but stops in deno lint with 11 no-node-globals problems in site/scripts/dev-api.mjs, the same as on the untouched branch point. Its ruff step also rewrites committed files that violate B905 because ruff.toml sets fix-only; those rewrites were reverted.

Verification: 79 Vita tests pass; vita:offline, vita:forest and vita:combat desktop and VPK builds succeed; simulation traces for every map, tier and offline character match the previous sources. No visible change, so no Vita3K run. test_vita_offline_gates now needs the generated tables and skips without them.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The offline preview now builds its gameplay tables from the content catalog (content_tables.h and content_data.h), and an unknown stat or modifier type fails the build. Play is unchanged: simulation traces match the previous sources.

Accepted as done by the maintainer with two items unmet. AC #2 holds for the offline preview only: the catalog-free builds keep literals guarded by a drift test, and the Desert terrain constants are tracked in TASK-084.05.24. DoD #1 is unmet because task check stops in deno lint on site/scripts/dev-api.mjs, as it did before this change.
<!-- SECTION:FINAL_SUMMARY:END -->
