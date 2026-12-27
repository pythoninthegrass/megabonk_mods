---
id: TASK-084.05.17
title: Extend the Vita offline save record for quests, purchases and toggles
status: To Do
assignee: []
created_date: '2026-12-27T21:21:55Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: enhancement
ordinal: 411000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline save is a 36-byte MFR2 record with one 32-bit flag word, 13 bits used. It cannot hold quest counters, quest claims, purchases, shop levels or item toggles, which the quest, unlock and shop work needs. Existing player saves must survive.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The record holds per-stat counters, quest completion and claim sets, purchases, shop levels and toggles for the full catalog
- [ ] #2 MFR1 and MFR2 records load without losing progress, and the Forest-only title still reads its own records
- [ ] #3 A partial or corrupt write falls back to the previous valid slot
- [ ] #4 Host fixtures cover round trip, migration and relaunch
- [ ] #5 docs/vita-offline.md describes the record
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
