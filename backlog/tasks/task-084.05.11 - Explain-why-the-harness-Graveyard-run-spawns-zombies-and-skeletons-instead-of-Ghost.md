---
id: TASK-084.05.11
title: >-
  Explain why the harness Graveyard run spawns zombies and skeletons instead of
  Ghost
status: Done
assignee: []
created_date: '2026-12-20T02:41:00Z'
updated_date: '2026-12-21T05:58:37Z'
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
- [x] #1 The enemy kinds (EEnemy or EnemyData names) that spawn in the first minutes of a stock Graveyard Tier 1 run are identified from the live game, not from a harness-only path.
- [x] #2 The cause of the harness run's zombies and skeletons is identified, or the harness path is shown to match the stock run.
- [x] #3 docs/vita-offline.md states which pool is correct and the preview's Graveyard pool is confirmed or a fix is recorded, with the caveat on TASK-094 resolved.
- [x] #4 Any difference between the recorded timeline and the live pool is recorded with its source.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Audit the recorded stock and harness Tier 1 runs and trace each acceptance criterion to the measurements and documentation.
2. Run the repository check with the pinned toolchain.
3. Record the findings and limits in Backlog, close the investigation, and commit the task record locally.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
2026-12-19 progress (pinned build 21750826, GameAssembly SHA-256 4350a7ae...3d9e verified on the authoring box and the Linux player box; evidence in ignored .tools/evidence/graveyard-pool/). MEASURED live in the harness map 8 run (stage 0, tier 1, spawns left at the default): MapController.currentStage is StageGraveyard with startEnemies [16] and checkNewEnemyInterval 60, inside the crypt and after leaving it, so the harness does not replace the timeline. Live Enemy.enemyData names: Ghost only in the first samples (10 to 13 Ghost), then Head, then Zombie, plus one SkeletonGold, as 60 s card draws accumulate; kill-enemies' Enemy1(Clone) name hides this, enemyData.enemyName does not. MEASURED statically (StageSummoner ctor 0x486830, AddEnemyToPoolAndPickNewCard 0x485DB0, TryAddNewEnemyCard 0x488A60): the summoner's pool is every EnemyData whose maps flag includes the current map and whose minStage is at most the stage index, plus startEnemies; each card draw keeps entries with creditCost within the budget and canSpawnAfterTime below the run clock, then picks one at random. Live EnemyData for Graveyard (maps 8, or 9 Forest|Graveyard): Ghost, Zombie, Head, Skeleton, Ghoul (cost 1, time 0), SkeletonArmored (1.5, 90 s), GhostGreater (1.5, 180 s), GhostPurple (1.5, 420 s), GhostRed (1.5, 720 s), minibosses cost 40. Not yet done: a stock menu-driven run.

2026-12-19 result. A stock Graveyard Tier 1 run was reachable: the game's own character and map screens on a profile that already had Graveyard unlocked (press-button on the stock buttons, no custom level loaded, state reports levelLoaded false), then the first crypt left with interact. MEASURED live in both the harness map 8 run and the stock run: currentStage StageGraveyard, startEnemies [16], card interval 60 s, so the harness does not replace the timeline or pool (LevelLoader only selects mapData.stages[stageIndex]). Stock-run kinds via Enemy.enemyData: Ghost only to about 1:20 on the run clock, Zombie from about 1:30, SkeletonArmored from about 2:20 (its canSpawnAfterTime is 90 s), 3:18 live set Ghost 18, SkeletonArmored 13, Zombie 8, one SkeletonXp; the harness run drew Head instead of Zombie first. Clock times between HUD anchors are interpolated (estimated). The pool is the map-flagged EnemyData list read from the live game (Zombie, Head, Skeleton, Ghoul from 0 s; SkeletonArmored 90 s; GhostGreater 180 s; GhostPurple 420 s; GhostRed 720 s) and the rule is read from StageSummoner native code. The recorded timeline is correct; the preview's Ghost-only ordinary pool with tier joins at minutes 8, 11 and 14 mixes up the swarm events with the ordinary pool and is not yet fixed. UNREAD: the credit budget formula behind creditCost, the path that spawns SkeletonGold and SkeletonXp (maps 0), and whether Tier 2 and 3 change the pool. Handling: separate tree copy on the player box, original DLL and mod untouched (GameAssembly hash verified), harness queue cleared, game quit and ps confirmed empty, menu service stopped. Docs updated in docs/vita-offline.md (Graveyard enemy pool); the TASK-094 caveat is resolved with the measured pool.

Closure audit on local main at `16a18de` (TASK-095 Done). Reused the checked-in live capture notes and the documented native-code reads for pinned Steam build 21750826. The ignored raw capture directory was absent from this checkout and the player box was unreachable over SSH. The recorded measurements cover all four criteria, so no new game session or footage was needed.

1. Stock spawn kinds came from `Enemy.enemyData.enemyName` in a menu-started Tier 1 run with `levelLoaded: false`. Ghost was the sole early kind, Zombie joined around 1:30, and SkeletonArmored appeared around 2:20. The 3:18 sample also contained one SkeletonXp. Times between HUD anchors are estimates.
2. Both routes reported `StageGraveyard`, Ghost (`EEnemy` 16) as the starting card, and a 60 s interval. Stock first drew Zombie and the harness first drew Head. The recorded `StageSummoner` reads explain the random draw from map- and stage-eligible entries filtered by credit cost and elapsed time. The earlier observation of no Ghosts was not reproduced.
3. `docs/vita-offline.md` documents the measured PC pool and identifies the Vita preview's Ghost-only ordinary pool as the discrepancy. The preview uses swarm timings for its Ghost variants. TASK-094 incorporates the measured pool and TASK-084.05.12 covers the implementation.
4. Live `MapController.currentStage` confirmed the recorded timeline's Ghost start and 60 s interval. Live `EnemyData` and the recorded `StageSummoner` reads establish the wider ordinary pool. The timeline's scripted swarms and miniboss events are separate. `SkeletonGold` and `SkeletonXp` have `maps` 0 and `minStage` -1, which excludes them from the ordinary Graveyard pool.

The credit budget formula, potential Tier 2 and Tier 3 pool differences, and the special spawn path for `SkeletonGold` and `SkeletonXp` remain open. This audit introduced no testable logic.

Pinned `task check` passed with .NET SDK 10.0.108 selected explicitly from mise. The build, Go installer checks, 3,090 .NET tests, and Markdown lint passed. Python reported 3,582 passed, 1 skipped, and 1 xfailed.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The recorded Tier 1 runs share the same `StageGraveyard` pool, Ghost starting card, and 60-second ordinary card interval. Stock first drew Zombie and the harness first drew Head from the same eligible pool. `docs/vita-offline.md` records the live observations and identifies the Vita preview's Ghost-only ordinary pool as the discrepancy. All four acceptance criteria are supported by the recorded measurements. Pinned `task check` passed. TASK-084.05.12 remains open for implementation, with credit budgeting, higher-tier pool behavior, and special skeleton spawns still unresolved.
<!-- SECTION:FINAL_SUMMARY:END -->
