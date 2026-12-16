---
id: TASK-084.05.04
title: Match PC on-screen actor scale across Vita levels
status: To Do
assignee: []
created_date: '2026-12-16T15:48:22Z'
updated_date: '2026-12-16T15:50:22Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.03
documentation:
  - docs/vita-offline.md
  - docs/vita-runtime.md#combat-with-focus-free-emulator-controls
parent_task_id: TASK-084.05
type: feature
ordinal: 384000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview draws user art at graybox actor sizes, so actors can appear much smaller than in the shipped PC game. Use the matched third-person camera and pinned PC reference to calibrate visible actor sizes across Forest, Desert, Graveyard, and the final level. The final level is reached only through Tier 3 routes on maps with three tiers. Forest is available for early validation, and the task stays open until all levels are verified. Keep visual calibration independent of movement, hitboxes, combat ranges and spawning; keep reference art and evidence in ignored .tools/.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Matched-aspect-ratio PC and Vita captures measure visible player height as a fraction of viewport height and compare player-to-enemy and player-to-boss size ratios at documented distances across all four levels.
- [ ] #2 With the matched camera, the player, representative enemies and bosses meet documented PC visual-scale tolerances in normal controller-driven Vita3K play, including Lil Bark in Forest and the boss in the final level.
- [ ] #3 On representative terrain in all four levels, sprites remain grounded and uncropped. The same build still draws graybox actors with the art directory absent.
- [ ] #4 The offline guide documents the comparisons and remaining visual differences; the offline desktop fixtures and task check pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
