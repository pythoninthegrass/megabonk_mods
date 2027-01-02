---
id: TASK-084.05.41
title: Spawn the real Forest enemies from the PC credit economy in the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-02T00:37:40Z'
updated_date: '2027-01-02T05:09:36Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.12
  - TASK-084.05.44
references:
  - >-
    https://github.com/martin2844/OpenBonk/tree/5f0d282efdc7d44021d9d50dfb74871a8b8345fd/unity/OpenBonk/Assets/Scripts/Assembly-CSharp/Assets/Scripts/Game/Spawning/New
  - TASK-084.05.12
  - TASK-094.02
documentation:
  - docs/vita-offline.md
  - docs/vita-combat.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 2000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview spawns ordinary enemies by rotating through the active kinds at a fixed pace, with a flat 1.5 credit budget on Graveyard. The PC game earns credits over time and spends them on random enemy cards at each summon interval; elites and a per-cycle cap shape the crowd. Forest is furthest off: it spawns only Goblins, with every fourth a GoblinStrong, and has no minibosses or timed swarms. Second task of the Forest Tier 1 slice, after the harness commands in TASK-084.05.44.

**Forest pool, already known.** From the pinned catalog (`CONTENT_ENEMIES` in the generated `.tools/vita-offline/content_data.h`). The rule is in "Graveyard enemy pool" in `docs/vita-offline.md`: the kind's `maps` flags include the map (Forest is 1, so 1 and 9 match) and `minStage` is at most the stage index. All of these have `minStage` 0. Goblin is the start card.

| Enemy | Cost | From (s) | HP | Damage | Speed | In the preview |
| --- | --- | --- | --- | --- | --- | --- |
| Goblin | 1 | 0 | 7 | 15 | 5 | yes |
| GoblinStrong | 1.25 | 0 | 15 | 25 | 5.5 | yes |
| Slime | 0.75 | 0 | 6 | 8 | 6.5 | no |
| Bee | 1 | 0 | 10 | 15 | 6.5 | no |
| BoomerSpider | 1.5 | 0 | 18 | 30 | 6 | no |
| Ghoul | 1 | 0 | 9 | 12 | 9 | yes |
| Skeleton | 1 | 0 | 20 | 20 | 5.5 | yes |
| ArmoredSkeleton | 1.5 | 90 | 30 | 25 | 4 | yes |
| Golem | 1.5 | 90 | 20 | 20 | 5 | no |
| GoblinTank | 2 | 180 | 40 | 30 | 5 | no |
| MinibossGolem | 40 | 0 | 250 | 40 | 6 | no |
| MinibossPig | 40 | 0 | 250 | 40 | 6 | no |

Use the generated constants, not copies of these numbers.

**Forest Stage 1 timeline, already known** (`CONTENT_STAGE_Forest_1_*`): 600 s stage; a miniboss at 180 s and 480 s drawn from MinibossGolem and MinibossPig; 30 s swarms of Goblin at 240 s and GoblinStrong at 420 s. `tick_miniboss_timeline` and `spawn_graveyard_swarm` in `combat.c` do this for the other maps; extend them instead of adding a second system. Stages 2 and 3 use the same code with their own generated constants.

**Still to establish from the pinned build**: credit rate and how it grows, map and enemy-amount multipliers, summon interval, per-cycle and per-second caps, the target count that reduces the rate, how an affordable card is picked, and elite cost and weight. Start from the `StageSummoner` and `SummonerController` RVAs in `docs/vita-offline.md`. OpenBonk (referenced) is a lead to read, not a source: it is a reconstruction. If native code and a live run disagree, stop and ask.

**Decided, do not reopen**
- New kinds use the existing graybox and sprite-slot approach. No 3D models, and no special attacks (BoomerSpider and the like move and deal contact damage only); list that gap in the docs.
- Runtime stat scaling, including what being elite does to stats, is TASK-094.03. Here an elite only needs to be marked as one and cost the right credits.
- The Forest stage boss (Ent1) already uses its table HP and damage. Boss summoning and the final swarm stay as they are.
- The live enemy limit stays at 240. An earlier PC capture of Forest Tier 1 peaked at 134.
- The Challenge shrine is not part of this, though it needs the elites added here.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Credit rate, multipliers, summon interval, card choice, elite rule, spawn caps and target-count reduction are each confirmed from the pinned build's native code or a measured PC run, with the source recorded in docs/vita-offline.md
- [x] #2 Values that cannot be confirmed are listed in docs/vita-offline.md as approximations with the reason, and the flat 1.5 credit budget is removed
- [x] #3 Host fixtures written red first cover credit accrual, spending on a random affordable card, elite cost and weight, the spawn caps, and the reduced rate at the target count
- [x] #4 Forest draws from the twelve-kind pool above with each kind's cost, time gate and base stats, and the seven missing kinds exist with a graybox look and a sprite slot
- [x] #5 Forest minibosses and timed swarms follow the shipped timeline, with fixtures for Stage 1 at 180, 240, 420 and 480 seconds
- [x] #6 Desert and Graveyard ordinary spawns use the same economy; their timelines, the stage bosses, the final swarm and the crypt keep their current behavior
- [x] #7 The Forest-only, combat, profile and benchmark builds keep their current spawning
- [x] #8 Spawning is deterministic for a seed, and the existing offline fixtures stay green under ASan and UBSan
- [x] #9 A patched Vita3K run on a scratch profile plays Forest Tier 1 Stage 1 to the 600 second mark without a spawn burst or stall, with enemy counts and kinds over time recorded beside a PC capture of the same stage
- [x] #10 docs/vita-offline.md describes the spawn model and the Forest pool, and lists the special attacks the new kinds lack
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Native code of the pinned build answered every open value, with no contradiction between functions. Live counts are compared at the end.

1. New `vita/combat/spawning.c` (offline builds only) holds the credit economy: a summoner state per stage (credits, give and spend timers), enemy cards with cost and time gate, normal and elite cards, the card draw, wave mode, slowmode and the timed swarm's own summoner. `combat.c` keeps enemy slots, placement, minibosses, the final swarm and the crypt.
2. Seven new kinds at the end of `CombatEnemyKind`, with base stats, graybox color and size, sprite slot, asset-manifest reason and harness name.
3. Forest joins `tick_miniboss_timeline`. Its timed swarms use the same economy at the native swarm rate.
4. Ordinary spawns on every map use the economy, so offline stages start with no opening enemies (the PC starts with 0 credits). Base movement speed applies to the Forest pool.
5. Fixtures first: new `test_offline_spawning.c` for accrual, card choice, elites, caps, reduced rate, draws, timeline and determinism. Fixtures that assumed 20 openers or one spawn a second change to the new model.

Readings of the criteria:
- The Normal crypt keeps its 20 opening Ghosts and one spawn a second. The PC earns no credits there.
- Graveyard swarms keep one enemy a second beside ordinary spawns. Their 60-enemy gate goes, because ordinary spawns now pass 60 and would silence them.
- The 20 s slowdown after a miniboss belongs to the ordinary economy, so it applies on all maps.
- Desert draws only from the kinds the preview has. Its movement speed stays as it was.
- Elites are marked and priced only. The swarm's health and speed multipliers are scaling and stay out.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Ordinary enemies in the offline preview are bought with credits by the pinned build's rules, all read from native code (RVAs in docs/vita-offline.md, "Ordinary enemy spawning"). Seven new kinds complete the Forest pool, and Forest has its minibosses and timed swarms on all three stages.

PC comparison (assisted, Forest Tier 1 Stage 1, 0:00 to 10:00): the same events and draw times on both. Replaying the PC run's draws, alive counts and 550 limit through the preview's code gives total spawns within 4% of the PC (845 against 823 at 6:30, 1,479 against 1,513 at 9:58). The PC alive count comes from the mod's performance log, because query-objects Enemy also returns pooled dead enemies.

Patched Vita3K (scratch profile, harness build, timescale 4): reached 600 s with 150 samples, no burst outside the swarms and no stall, peak 57 alive.

Checks: task check 3503 passed, 157 skipped, 1 xfailed; desktop offline, forest, combat and profile builds; offline, offline harness and forest VPKs.

For review:
- With a player who kills slowly the PC reached 544 alive, and the preview's 240 limit would be hit in the first swarm. An earlier capture peaked at 134; why it was lower was not checked.
- The Desert pool lacks eight PC kinds and its timed swarms, so Scorpion always arrives at 1:00.
- The PC's special skeleton summoner (one GoldenSkeleton or XpSkeleton every 100 s, every map) is not in the preview.
- The Normal crypt keeps its 20 openers and one spawn a second, and Graveyard swarms keep one enemy a second.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Replace the fixed spawn pace of the offline Vita preview with the PC credit economy on every map: income, target count, cards, elites, new-kind draws, waves, miniboss slowdown and Forest swarms. Add the seven missing Forest kinds with base stats, graybox look, measured size and sprite slot. Document the rules, sources, gaps and a comparison with a PC run.
<!-- SECTION:FINAL_SUMMARY:END -->
