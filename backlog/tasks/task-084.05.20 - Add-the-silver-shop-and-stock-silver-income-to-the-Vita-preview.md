---
id: TASK-084.05.20
title: Add the silver shop and stock silver income to the Vita preview
status: To Do
assignee: []
created_date: '2026-12-27T21:22:03Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.19
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 414000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The eight shop upgrades (silver gain, refresh, skip, banish, weapon slots, tome slots, boombox, toggler) are absent, and silver is a stand-in of one per minute on a kill instead of the stock pickup.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 All eight entries show catalog price growth, maximum level, quest gate and refund rule
- [ ] #2 Purchases and refunds persist across relaunch
- [ ] #3 Entries whose effect depends on missing systems are listed as pending
- [ ] #4 Silver income follows the pinned build's rule
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
