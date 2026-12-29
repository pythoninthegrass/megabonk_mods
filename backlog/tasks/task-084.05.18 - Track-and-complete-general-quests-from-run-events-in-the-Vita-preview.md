---
id: TASK-084.05.18
title: Track and complete general quests from run events in the Vita preview
status: In Progress
assignee: []
created_date: '2026-12-27T21:21:58Z'
updated_date: '2026-12-29T02:43:33Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.13
  - TASK-084.05.17
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 412000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The pinned reference has 117 general quests that gate characters, weapons, tomes, items, shop entries and maps. The preview models three as flags and counts nothing. Many catalog quest rows have no reward link, and triggers live in game logic. Quests that need content the preview does not have yet cannot be satisfied and must be listed rather than faked. Expected to take about three sessions.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Stat counters update from run events and persist
- [ ] #2 Every quest the current content can satisfy completes on its stock condition, with positive and negative host fixtures
- [ ] #3 Each quest not yet satisfiable is listed with the missing system
- [ ] #4 The CL4NK, Desert and Graveyard unlocks run through the quest engine and existing saves keep them
- [ ] #5 Rewards with no catalog link are confirmed from the pinned build or marked unknown
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Approved plan. 117 general quests in the pinned catalog: 61 satisfiable with current preview content, 56 blocked by a missing system.

Decisions:
- Triggers come from the pinned build. MapController.index is the stage index, so tier-completion quests fire on the stage boss of stage index 0/1/2 of their map.
- The Desert unlock follows the stock game: CL4NK reaching Forest stage 2 on any tier that has one.
- No credit is seeded from old saves. Flag bits for CL4NK (2, 3, 4), Desert (5) and Graveyard (11) are converted to record entries on load and never written again, so entries are the one source of truth.
- questsCompleted counts general quests only (skins and hats are out of scope), so it can run lower than stock, never higher.
- Save rule follows the PC: completions and counters are held in memory and written when a level-up, chest or shrine menu opens, at run end and on Start. The Vita has no app-close hook, so closing the app loses what happened since the last write.
- Harness-assisted runs count, as unlocks do today. No per-kill or per-frame record lookups.

Slices, each passing task check:
1. Quest engine (vita/combat/quests.c), record migration, and the three existing unlocks through it (3 quests).
2. Stage, boss and run-condition events (18 quests).
3. Counters that need no damage source, tome and HP levels, completed-quest count (34 quests).
4. Kills by damage source, and docs with the blocked and unknown lists (6 quests).

To confirm in the build before implementing: projectile counting for melee, element and damage source of item procs, miniboss timer, which pickups count as powerups. Any that cannot be confirmed is listed as unknown.

Verification: positive and negative host fixtures per condition written first, focused pytest, task vita:offline:desktop, task vita:offline, task check, binary comparison of the Forest-only, combat and profile builds with main, and patched Vita3K with a scratch profile.
<!-- SECTION:PLAN:END -->
