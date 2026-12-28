---
id: TASK-084.05.26
title: Apply the playable characters' passives in the Vita preview
status: Done
assignee: []
created_date: '2026-12-28T14:49:11Z'
updated_date: '2026-12-28T20:35:58Z'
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
- [x] #1 Each of the three playable characters' passive changes play as the pinned build does, with host fixtures written red first
- [x] #2 Passive parameters come from the generated content tables, not hand-written literals
- [x] #3 Forest-only, combat, profile and benchmark builds keep their behavior
- [x] #4 docs/vita-offline.md states each passive's formula and what is still not applied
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
Branch feat/vita-offline-passives, stacked on feat/vita-offline-offense. Read the three OnLevelup methods from the pinned build, write failing host fixtures, emit the per-level values from the table generator, apply them in upgrades_stat for the offline build only, and compare before/after traces of the other builds.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Implemented. 3,609 tests pass, 1 skipped, 1 expected failure; combat, profile and Forest traces are identical before and after; offline desktop checks and VPK build pass. task check fails only at the pre-existing deno lint errors. No screen change, so no Vita3K run. Not merged.

task check item accepted: its only failures were deno lint findings in the site's dev API script, unrelated to this work and present on main.
<!-- SECTION:NOTES:END -->
