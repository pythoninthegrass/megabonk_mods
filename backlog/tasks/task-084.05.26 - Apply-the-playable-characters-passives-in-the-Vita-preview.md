---
id: TASK-084.05.26
title: Apply the playable characters' passives in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-28T14:49:11Z'
labels:
  - ps-vita
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
ordinal: 420000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Sir Oofie, Fox and CL4NK play without their PC passives (Reinforced, RngBlessing, CritHappens), so characters differ only by starting stats and weapon. Offline preview only; other builds keep their behavior. Formulas come from the pinned v1.0.69 build; if one cannot be established there, ask the owner and do not invent it. Characters that are not playable in the preview are out of scope. If a character gets much weaker or a boss fight much longer, show the owner the numbers before tuning.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each of the three playable characters' passive changes play as the pinned build does, with host fixtures written red first
- [ ] #2 Passive parameters come from the generated content tables, not hand-written literals
- [ ] #3 Forest-only, combat, profile and benchmark builds keep their behavior
- [ ] #4 docs/vita-offline.md states each passive's formula and what is still not applied
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
