---
id: TASK-094
title: Replace preview encounter and boss tuning with shipped values
status: In Progress
assignee: []
created_date: '2026-12-20T01:13:00Z'
updated_date: '2026-12-26T20:21:20Z'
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
- [ ] #2 The grave chain, statue, coffin minibosses and stage bosses use converted shipped values, with fixtures written red first.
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
<!-- SECTION:NOTES:END -->
