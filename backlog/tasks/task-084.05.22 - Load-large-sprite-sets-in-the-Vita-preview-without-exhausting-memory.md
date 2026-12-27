---
id: TASK-084.05.22
title: Load large sprite sets in the Vita preview without exhausting memory
status: To Do
assignee: []
created_date: '2026-12-27T21:22:08Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
  - .agents/skills/vita-port/SKILL.md
parent_task_id: TASK-084.05
priority: high
type: enhancement
ordinal: 416000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The loader decodes every PNG and holds all of them before uploading, inside an 8 MiB newlib heap, and the manifest is capped at 32 slots. 32 sprites at 256 by 256 RGBA is exactly 8 MiB, while weapons, tomes and items alone need 139 icons. A failed load falls back to graybox with only a log line. This has to be fixed before weapon and item art grows. Hardware measurement is deferred, so memory budgets are checked statically and in Vita3K.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each sprite is decoded, uploaded and freed before the next one
- [ ] #2 Manifest capacity covers the full planned sprite set
- [ ] #3 Only the current map's and loadout's sprites stay resident
- [ ] #4 A host fixture checks the heap and texture budgets and fails when a set exceeds them
- [ ] #5 A patched Vita3K check loads a full-size set with no graybox fallback
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
