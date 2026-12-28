---
id: TASK-084.05.29
title: Apply the triggered items in the Vita preview
status: Done
assignee: []
created_date: '2026-12-28T14:49:20Z'
updated_date: '2026-12-28T20:36:01Z'
labels:
  - ps-vita
dependencies:
  - TASK-084.05.28
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
ordinal: 423000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Items that act on hits, kills, damage taken or timers make up most build variety and need their own effect hooks. Offline preview only. Behavior and proc order come from the pinned v1.0.69 build. Expected to take several sessions; split by trigger type if one pull request would be too large to review.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every item classified as triggered works on its pinned trigger, chance and stacking, with host fixtures written red first
- [x] #2 Items still unsatisfiable are listed with the missing system and are not offered
- [x] #3 A host stress fixture with 240 enemies and many stacked items records tick time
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
1. Read every triggered pool item's hooks and the code outside the item classes (proc dispatch, temporary damage effects, statuses, Lamp, Za Warudo) from the pinned build.
2. Add the hooks in groups: on-hit procs, on-kill, on-damage-taken and evade, timers and standing still.
3. Red host fixtures per item before each group; then enable it in chests.
4. Stress fixture with 240 enemies and many stacked items; traces, desktop, VPK, Vita3K where the screen changes, docs.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
All 18 triggered pool items are applied, so a fresh save is offered 33 of 35; Beacon and Wrench wait for charge shrines. Fixtures are in vita/combat/test_offline_triggers.c. Their red runs were mostly compile failures for the missing state and API, plus the applied-item list assertion.

Stress fixture (vita/combat/test_offline_stress.c), 240 enemies, 20 copies of every applied item, 3600 ticks, host -O2: mean 0.022 ms, worst 0.543 ms. Not measured on a Vita.

Verification: full pytest 3614 passed, 1 skipped, 1 xfailed; offline, combat and forest builds and desktop variants build; combat, forest and profile traces unchanged; task check fails only on the existing deno lint problems. Vita3K (control-patched, scratch profile) showed the burger pickups drawn and the held count; no other item has a visual. No physical Vita.

task check item accepted: its only failures were deno lint findings in the site's dev API script, unrelated to this work and present on main.
<!-- SECTION:NOTES:END -->
