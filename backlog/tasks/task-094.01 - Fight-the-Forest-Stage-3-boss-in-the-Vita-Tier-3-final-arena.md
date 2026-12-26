---
id: TASK-094.01
title: Fight the Forest Stage 3 boss in the Vita Tier 3 final arena
status: To Do
assignee: []
created_date: '2026-12-26T22:04:39Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/development.md
parent_task_id: TASK-094
priority: medium
ordinal: 405000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview's Forest final arena fights a graybox boss with ten times the preview boss HP. In the pinned PC build 21750826 (Windows GameAssembly SHA-256 4350a7ae25ba7aec35677c213fdceabbb638676bb00ab59131d7d9c37b6e3d9e) the last stage of a map has no stage-boss shrine: the final spawner loads the arena without changing the current stage, and FinalFightController.SpawnBoss spawns currentStage.stageTimeline.boss with the StageBoss and FinalBoss flags. The same path serves Forest, so stock Forest Tier 3 is expected to fight the StageForest3 timeline boss. That is a static reading for Forest; only Desert has been confirmed in the running game (see "The Tier 3 last stage" in docs/vita-offline.md). The Desert arena already uses its stage boss's converted base stats. Runtime stat scaling is tracked separately.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The boss stock Forest Tier 3 spawns in the final arena is confirmed in the running PC game, with its HP, damage and speed read from live EnemyData, without writing to a real save
- [ ] #2 The Vita Forest final arena fights that boss with stats converted by the documented health and damage conversion, with host fixtures written red first
- [ ] #3 The Forest arena flow, rewards and clear-save behavior are unchanged
- [ ] #4 A Forest Tier 3 run is checked in Vita3K, with harness-assisted checks labeled and a played-route claim made only when the run ends with assisted false
- [ ] #5 docs/vita-offline.md describes the result
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
