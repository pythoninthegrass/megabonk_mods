---
id: TASK-084.05.03
title: Match the PC third-person camera across Vita levels
status: To Do
assignee: []
created_date: '2026-12-16T15:48:15Z'
updated_date: '2026-12-16T15:50:22Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/vita-runtime.md#combat-with-focus-free-emulator-controls
parent_task_id: TASK-084.05
type: feature
ordinal: 383000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
MBVK00009 uses a steep, fixed orthographic graybox view centered on the player. Match the third-person gameplay camera of the pinned shipped PC build across Forest, Desert, Graveyard, and the final level. The final level is reached through the Tier 3 route of maps with three tiers (Forest and Desert); Graveyard has a single tier. Forest is available for early validation, and the task stays open until all levels are verified. Preserve movement, aiming and simulation behavior. Use Vita3K for verification and keep captures in ignored .tools/.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Matched PC captures document camera angle, follow distance, field of view and player framing for Forest, Desert, Graveyard, and the final level, with the route and capture conditions recorded.
- [ ] #2 At the same aspect ratio, the Vita camera matches PC framing within documented tolerances across all four levels at rest, during turns and movement, and on representative terrain.
- [ ] #3 Controller-driven Vita3K runs verify camera follow and controls across all four levels, including arrival at the final level through both eligible Tier 3 routes; paired captures and remaining discrepancies are recorded.
- [ ] #4 The offline guide documents the reference and verification procedure, and the offline desktop fixtures and task check pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
