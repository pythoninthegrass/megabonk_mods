---
id: TASK-084.05.13
title: Generate the Vita preview's gameplay tables from the content catalog
status: To Do
assignee: []
created_date: '2026-12-27T21:21:41Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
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
- [ ] #1 Weapon base stats and upgrade modifiers, tomes, character modifiers and passives, enemies, items, shop entries and quest rows are generated from the catalog
- [ ] #2 Hand-copied gameplay values that the catalog provides are removed from the C sources
- [ ] #3 An unknown stat or modifier type fails the build unless it is named in an explicit ignore list, and a test covers both cases
- [ ] #4 The generated tables contain all six Revolver upgrade modifiers and Sir Oofie's Armor
- [ ] #5 Generated files stay under ignored .tools/ paths and docs/vita-offline.md describes what is generated
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
