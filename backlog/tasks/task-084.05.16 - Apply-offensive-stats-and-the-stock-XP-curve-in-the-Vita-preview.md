---
id: TASK-084.05.16
title: Apply offensive stats and the stock XP curve in the Vita preview
status: Done
assignee: []
created_date: '2026-12-27T21:21:53Z'
updated_date: '2026-12-28T20:35:58Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.15
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: enhancement
ordinal: 410000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Crit, knockback and most size, duration and projectile modifiers have no effect, so level-up offers are partly empty. Every level costs 4 XP and choosing an upgrade resets XP to 0, which discards surplus XP including most of the boss-death collect-all. The stock curve is in XpUtility (the data checkout's wiki gives 5 + 5.325 * L^1.065, to be confirmed against native code). Gold has no effect until the gold and chest work exists.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Crit, size, duration, projectile count and knockback apply to every weapon in the preview
- [x] #2 XP needed per level matches the pinned build's XpUtility in host fixtures
- [x] #3 Surplus XP carries over and can grant several level-ups in a row
- [x] #4 The Precision, Knockback and Size tomes change play, and the Golden tome is not offered until gold exists
- [x] #5 XP is not silently lost when the drop array is full, or the limit is documented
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
Branch feat/vita-offline-offense. Offline preview only.

1. Read XpUtility and the crit, size, duration, projectile count and knockback formulas from the pinned GameAssembly.dll in headless Ghidra.
2. Red host fixtures with values traced to native code, then implement.
3. Measure first-boss time-to-kill before and after; ask the maintainer about Forest bosses and any boss or character that gets much worse.
4. Verify: focused pytest, desktop fixtures, VPK, task check, Vita3K if the screen changes; before/after traces for the other builds; update docs/vita-offline.md.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The preview's Forest Stage 1 and Stage 2 bosses keep graybox health of 8 and 20 starting weapon hits, a maintainer-accepted exception to PC units. Their PC health (9,000 and 8,000) is not reachable with a starting weapon alone, so revisit it once offensive stats apply.

Implemented on branch feat/vita-offline-offense. Formulas and sources are in docs/vita-offline.md (Offensive stats, XP and levels). Combat, profile and Forest whole-state traces are identical before and after. 3608 tests pass; task check fails only at the pre-existing deno lint errors.

Open for the owner before merge: (1) full stages now reach about level 13 instead of about 155, so a Desert Pharaoh 1 fight after a full-collection stage goes from about 8 s to about 90-126 s; (2) whether to move the Forest Stage 1 and 2 bosses to PC health (9,000 and 8,000); measured 63-417 s at 9,000 with the upgrades of that run. The bot that measured both stands still, cannot die and receives every drop, so it is an upper bound.

Choices to confirm: the preview keeps showing level 1 for PC level 0 (no save format change), and damage stays rounded to whole health points.

The owner accepted the weaker full-stage characters and approved PC health for the Forest Stage 1 and 2 bosses (9,000 and 8,000), now applied. Their walk speed is still the graybox speed.

task check item accepted: its only failures were deno lint findings in the site's dev API script, unrelated to this work and present on main.
<!-- SECTION:NOTES:END -->
