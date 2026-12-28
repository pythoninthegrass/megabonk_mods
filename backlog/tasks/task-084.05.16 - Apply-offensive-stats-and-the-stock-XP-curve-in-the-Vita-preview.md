---
id: TASK-084.05.16
title: Apply offensive stats and the stock XP curve in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-27T21:21:53Z'
updated_date: '2026-12-28T06:22:56Z'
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
- [ ] #1 Crit, size, duration, projectile count and knockback apply to every weapon in the preview
- [ ] #2 XP needed per level matches the pinned build's XpUtility in host fixtures
- [ ] #3 Surplus XP carries over and can grant several level-ups in a row
- [ ] #4 The Precision, Knockback and Size tomes change play, and the Golden tome is not offered until gold exists
- [ ] #5 XP is not silently lost when the drop array is full, or the limit is documented
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The preview's Forest Stage 1 and Stage 2 bosses keep graybox health of 8 and 20 starting weapon hits, a maintainer-accepted exception to PC units. Their PC health (9,000 and 8,000) is not reachable with a starting weapon alone, so revisit it once offensive stats apply.
<!-- SECTION:NOTES:END -->
