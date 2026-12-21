---
id: TASK-084.05.11
title: >-
  Explain why the harness Graveyard run spawns zombies and skeletons instead of
  Ghost
status: To Do
assignee: []
created_date: '2026-12-20 02:41'
updated_date: '2026-12-20 03:02'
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

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
2026-12-19 progress (pinned build 21750826, GameAssembly SHA-256 4350a7ae...3d9e verified on the authoring box and the Linux player box; evidence in ignored .tools/evidence/graveyard-pool/). MEASURED live in the harness map 8 run (stage 0, tier 1, spawns left at the default): MapController.currentStage is StageGraveyard with startEnemies [16] and checkNewEnemyInterval 60, inside the crypt and after leaving it, so the harness does not replace the timeline. Live Enemy.enemyData names: Ghost only in the first samples (10 to 13 Ghost), then Head, then Zombie, plus one SkeletonGold, as 60 s card draws accumulate; kill-enemies' Enemy1(Clone) name hides this, enemyData.enemyName does not. MEASURED statically (StageSummoner ctor 0x486830, AddEnemyToPoolAndPickNewCard 0x485DB0, TryAddNewEnemyCard 0x488A60): the summoner's pool is every EnemyData whose maps flag includes the current map and whose minStage is at most the stage index, plus startEnemies; each card draw keeps entries with creditCost within the budget and canSpawnAfterTime below the run clock, then picks one at random. Live EnemyData for Graveyard (maps 8, or 9 Forest|Graveyard): Ghost, Zombie, Head, Skeleton, Ghoul (cost 1, time 0), SkeletonArmored (1.5, 90 s), GhostGreater (1.5, 180 s), GhostPurple (1.5, 420 s), GhostRed (1.5, 720 s), minibosses cost 40. Not yet done: a stock menu-driven run.

2026-12-19 result. A stock Graveyard Tier 1 run was reachable: the game's own character and map screens on a profile that already had Graveyard unlocked (press-button on the stock buttons, no custom level loaded, state reports levelLoaded false), then the first crypt left with interact. MEASURED live in both the harness map 8 run and the stock run: currentStage StageGraveyard, startEnemies [16], card interval 60 s, so the harness does not replace the timeline or pool (LevelLoader only selects mapData.stages[stageIndex]). Stock-run kinds via Enemy.enemyData: Ghost only to about 1:20 on the run clock, Zombie from about 1:30, SkeletonArmored from about 2:20 (its canSpawnAfterTime is 90 s), 3:18 live set Ghost 18, SkeletonArmored 13, Zombie 8, one SkeletonXp; the harness run drew Head instead of Zombie first. Clock times between HUD anchors are interpolated (estimated). The pool is the map-flagged EnemyData list read from the live game (Zombie, Head, Skeleton, Ghoul from 0 s; SkeletonArmored 90 s; GhostGreater 180 s; GhostPurple 420 s; GhostRed 720 s) and the rule is read from StageSummoner native code. The recorded timeline is correct; the preview's Ghost-only ordinary pool with tier joins at minutes 8, 11 and 14 mixes up the swarm events with the ordinary pool and is not yet fixed. UNREAD: the credit budget formula behind creditCost, the path that spawns SkeletonGold and SkeletonXp (maps 0), and whether Tier 2 and 3 change the pool. Handling: separate tree copy on the player box, original DLL and mod untouched (GameAssembly hash verified), harness queue cleared, game quit and ps confirmed empty, menu service stopped. Docs updated in docs/vita-offline.md (Graveyard enemy pool); the TASK-094 caveat is resolved with the measured pool.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
