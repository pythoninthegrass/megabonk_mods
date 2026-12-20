---
id: TASK-084.05.11
title: >-
  Explain why the harness Graveyard run spawns zombies and skeletons instead of
  Ghost
status: To Do
assignee: []
created_date: '2026-12-20 02:41'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-095
parent_task_id: TASK-084.05
priority: medium
ordinal: 403000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The recorded StageGraveyard timeline (.tools/evidence/desert-graveyard/stagedata-timelines.json) lists Ghost (EEnemy 16) as its start enemy, and the Vita preview follows it (Ghosts first, Greater Ghosts at minute 8, Purple at 11, Red at 14). On the Linux player box, a harness load of map 8 followed by leaving the first crypt and turning spawns on produced zombie and skeleton models in the first two minutes, with no ghost seen. The enemies read as Enemy1(Clone) in kill-enemies output, which does not name the kind. It is unknown whether the harness custom-level run uses a different pool than a stock Graveyard run, or whether the recorded timeline or the preview's pool assumption is wrong. The preview's enemy pool and the shipped-value work in TASK-094 depend on the answer. Use the pinned build (Steam build 21750826), offline, original DLL, ps checked before and after; evidence in ignored .tools/evidence/. The spawn-enemy verb needs the rebuilt DLL, so prefer reading enemy kinds through query-objects on the live enemies, or a stock (non-harness) Graveyard run.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The enemy kinds (EEnemy or EnemyData names) that spawn in the first minutes of a stock Graveyard Tier 1 run are identified from the live game, not from a harness-only path.
- [ ] #2 The cause of the harness run's zombies and skeletons is identified, or the harness path is shown to match the stock run.
- [ ] #3 docs/vita-offline.md states which pool is correct and the preview's Graveyard pool is confirmed or a fix is recorded, with the caveat on TASK-094 resolved.
- [ ] #4 Any difference between the recorded timeline and the live pool is recorded with its source.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
