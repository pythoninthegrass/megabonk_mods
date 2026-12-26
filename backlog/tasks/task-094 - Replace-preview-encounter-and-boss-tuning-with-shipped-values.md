---
id: TASK-094
title: Replace preview encounter and boss tuning with shipped values
status: Done
assignee: []
created_date: '2026-12-20T01:13:00Z'
updated_date: '2026-12-26T21:49:32Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.05
parent_task_id: TASK-084.05
priority: medium
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Bring the Vita offline preview’s Desert and Graveyard encounters in line with the pinned PC build 21750826. Convert the Desert grave chain and statue, Graveyard coffin fighters, and stage bosses into preview combat units. Add the shipped stage miniboss schedules and compare encounter positions with PC captures. The current preview already includes the Graveyard ordinary card pool, timed swarms, calibrated actors, and crypt route. Preserve those systems and their rewards. The timed crypt’s GhostInvincible is a separate encounter. Desert heightfield work belongs to TASK-092.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A documented conversion between shipped hp and damage and the preview's health units exists, with fixtures.
- [x] #2 The grave chain, statue, coffin minibosses and stage bosses use converted shipped values, with fixtures written red first.
- [x] #3 Desert and Graveyard miniboss timeline events fire at the shipped minutes with the shipped pools.
- [x] #4 Encounter placement rules are compared against a PC capture and differences are recorded.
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
1. Cross-check pinned build 21750826 and its pinned catalog (093dac234d15b3c7d937a6d33ed4810ea2cc4bc2), native encounter paths and captured placements. The ordinary Graveyard card pool, swarms, actor sizes and crypt route already exist. Distinguish serialized miniboss event lists from the stage miniboss pool by checking the native selector.
2. Write and run failing host fixtures for converted encounter HP, incoming damage and armor in combat, then for stage-local miniboss boundaries, one spawn per event, pool membership and reward isolation.
3. Reuse the existing Ghost-based enemy HP scale and six-per-100 player damage scale. Store encounter combat stats separately from actor presentation, preserve the lamp accumulator and four-key/clear-save flow, and apply placement evidence within the reachable tile layout. Keep terrain replacement with TASK-092.
4. Run focused fixtures, pinned task check, and shipping/harness VPK builds. Use an isolated Vita3K profile for representative Desert and Graveyard encounters and check the saved Graveyard flag after relaunch. Record controller and assistance evidence separately.
5. Document measured base values, runtime scaling and placement limits, then record evidence for every criterion here and keep unresolved criteria open. Commit the implementation and Backlog handoff locally.

Pinned Windows InteractableCoffin.GetEnemyData selects GhostGrave1–4 by fight order. SummonerController.EventMiniboss reads and removes from its own stage pool, refilling from StageTimeline.minibosses when empty. Use these paths in place of the old coffin alternation and the serialized Desert per-event placeholder lists. Preserve the single-player event count.

Pharaoh3 gap (recorded before code edits). Static read of pinned GameAssembly (SHA-256 4350a7ae...): the last stage of a map places the final spawner instead of the stage-boss spawner (MapGenerationController.GenerateMap for ProceduralMesh maps, GenerateTileObjects.Generate for tile maps, both on MapController.IsLastStage); InteractableBossSpawnerFinal.DoLoadNextStage calls LoadFinalStage, which keeps currentStage; FinalFightController.SpawnBoss spawns currentStage.stageTimeline.boss with StageBoss|FinalBoss. So Pharaoh3 is expected to be the Desert Tier 3 final-arena boss.

Steps: (1) Confirm on the PC in a throwaway APFS clone of the Wine prefix with the steamstub (fresh steamId 0 save), MEGABONK_DEV_STAGE_OVERRIDE=true, map 2 stage 2: check currentStage, which spawner exists, interact, read the boss kind. Real saves are not touched. (2) Red host fixtures: Desert Tier 3 trigger, Pharaoh3 converted HP, damage and speed, victory exit and Tier 3 clear flag. (3) Use DESERT_BOSSES[2] for the Desert final-arena boss; leave Forest's arena, rewards and save behavior unchanged. (4) Focused fixtures, pinned task check, VPK build, Vita3K route check (assisted checks labeled; a played-route claim needs assisted=false). (5) Update docs/vita-offline.md and record evidence. Runtime stat scaling and special attacks stay out of scope.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Before changing production code, the focused Desert, Graveyard and grave-chain fixtures failed on the first missing timeline spawn and mismatched Ghost HP. The first PC launch exited during startup under Wine.

AC 1: docs/vita-offline.md documents the existing Ghost-based enemy HP scale and 6/100 player damage scale. Host combat fixtures exercise fractional HP rounding, the 25-point contact tie, shield spillover, hit cooldown, and Ghost King’s fractional armor remainder.

AC 2 (open): PC EnemyData and native coffin selection verified the base values. The emulator exercised every grave-chain step and coffin variant, Pharaoh1 at 8,800 preview HP and Ghost King at 550,000 HP. Host combat also covers the Stage 2 Pharaoh HP and route. Pharaoh3’s StageData is verified at 8,000 HP, 40 damage and speed 3, but the current Vita Stage 3 route leads directly into the final arena. The effective PC encounter scaling and special attacks remain unverified. The preimplementation fixture failures are recorded in .tools/task094/red.log.

AC 3: StageTimeline catalog values and the PC EventMiniboss selector establish Desert 3:00/8:00, 2:00/7:00, 1:30/5:00 and Graveyard 3:00/7:00/10:00/13:00. Host fixtures check both Desert pool members, both Graveyard members, clock edges, one-shot spawns and no coffin reward from a timeline kill. Existing ordinary card and swarm fixtures pass.

AC 4: .tools/task094/pc-desert-transforms.txt and the live grave asset reads show the row and statue offset. .tools/task094/pc-graveyard-transforms.txt and pc-graveyard-coffin.png show four distinct cloned coffin-tile centers and the centered coffin. The preview uses the measured Desert row gaps on a flat connected tile and puts the statue on its connected neighbor. The guide records the grid and spawn-search approximations. The reachability fixture failed before the placement change and passes over 64 seeds.

Vita3K controller steps: menu selection and Normal crypt exit with assistance off. On the assisted route, pad input checked the gate at three and four keys, crossed the start trigger and took both later exits. The harness positioned the player, froze and killed encounter enemies, and disabled incoming damage and ambient spawns. One overtime Ghost appeared at the 69 s limit and the shields went from four to zero. The Ghost King kill saved GRAVEYARD_CLEAR before exit; after relaunch the checksummed slots matched byte for byte (sequence 2, one run, one clear, flags 4096). Desert Stage 1 fights used a harness load, teleports and kills with pad interactions, and the statue saved the Graveyard quest flag.

Verification: 11 focused fixtures passed, desktop lifecycle and sprite fixtures passed, and pinned task check passed with .NET 10.0.108, Task 3.47.0 and Ruff 0.15.20 (3,582 Python tests passed, one skipped, one expected failure). Shipping and harness VPKs validated with VitaSDK GCC 15.2.0. Captures, logs and scratch saves are ignored under .tools/task094/. Implementation commit fff9477.

Pharaoh3 gap resolved. Stock Desert Tier 3 fights Pharaoh3 as the final-arena boss, not as a Stage 3 shrine boss. Static (pinned GameAssembly): both generators place the final spawner on the last stage; InteractableBossSpawner is the only caller of SpawnStageBoss; LoadFinalStage keeps currentStage; FinalFightController.SpawnBoss spawns currentStage.stageTimeline.boss. Runtime (assisted, throwaway Wine prefix clone with the Steam stub, tier capped to 1): the development stage override gave currentStage StageDesert3 and a BossSpawnerFinal(Clone); interacting spawned Pharaoh3, flags 36, maxHp 4672675. The earlier --stage 2 load lacked MEGABONK_DEV_STAGE_OVERRIDE. The first arena load crashed the game (page fault) before any query; the second succeeded. Real save files hashed identical before and after. Evidence: .tools/task094/pharaoh3/.

Red first: the new fixture failed on the arena boss HP (.tools/task094/pharaoh3/red.log); the speed and damage assertions follow it in the same test, and the miniboss and clear-flag tests guard behavior that already held. Vita3K (assisted: harness load at stage 3, kills, teleports, invulnerable; pad Square at both interactions): the final spawner entered the arena, the CL4NK boss read 3980 of 4000 HP after early revolver hits, the victory exit completed, and flags 512 (Desert Tier 3 clear) survived relaunch. No played route: a played Desert Tier 3 is still unverified.

Effect on play: the Desert arena boss now has ten times the earlier preview HP (4,000 for CL4NK, 8,800 for Sir Oofie), deals 2 hits instead of 1 and walks at 3 PC units/s. Stock additionally scales boss HP by 5 at stage index 2; not applied (runtime scaling is out of scope). Forest's final arena still uses graybox HP, though the stock mechanism would give it the Forest Stage 3 timeline boss.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Desert and Graveyard preview encounters use converted shipped stats. Pharaoh3 is fought in stock as the Desert Tier 3 final-arena boss, and the preview now does the same; the arena flow, rewards and clear saves are unchanged. Verified by host fixtures, pinned task check (3,582 passed, 1 skipped, 1 expected failure), both VPK builds, an assisted PC harness load and an assisted Vita3K run. Unverified: a played Desert Tier 3, hardware, PC runtime stat scaling and boss special attacks.
<!-- SECTION:FINAL_SUMMARY:END -->
