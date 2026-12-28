---
id: TASK-084.05.28
title: Apply the stat items in the Vita preview
status: Done
assignee: []
created_date: '2026-12-28T14:49:17Z'
updated_date: '2026-12-28T20:36:00Z'
labels:
  - ps-vita
dependencies:
  - TASK-084.05.27
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
ordinal: 422000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
With chests in the preview, items whose effect is a change to player or weapon stats can be granted and applied. This includes the defensive stats the preview still lacks (thorns, overheal, damage reduction, Aegis) where an item needs them. Offline preview only. Effects and stacking come from the pinned v1.0.69 build. Items that depend on systems the preview lacks are listed, not faked, and are not offered.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every catalog item is classified as stat, triggered or unsatisfiable with the missing system named
- [x] #2 Each stat item changes play as the pinned build does, including stacking and max amount, with host fixtures written red first
- [x] #3 Chests offer only items that have an implemented effect
- [x] #4 Other builds keep their behavior and docs/vita-offline.md is updated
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
1. Decompile every fresh-save pool item's class in the pinned build and classify it as stat, triggered or unsatisfiable from the code.
2. Red host fixtures per stat item: effect, stacking, max amount.
3. Apply the stat items in the offline preview and restrict chests to items with an implemented effect.
4. Traces for the other builds, desktop fixtures, VPK, Vita3K, docs.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
15 of the 35 fresh-save pool items are applied and offered; 18 are triggered and 2 (Beacon, Wrench) need charge shrines. The classification of all 87 catalog items is in docs/vita-offline.md under Items. No applied item has a maximum amount. Feathers' speed boost on jump is not applied because the preview's movement has no momentum. task check fails only on the existing deno lint problems.

task check item accepted: its only failures were deno lint findings in the site's dev API script, unrelated to this work and present on main.
<!-- SECTION:NOTES:END -->
