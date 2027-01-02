---
id: TASK-084.05.41
title: Drive Vita preview enemy spawning from the PC credit economy
status: To Do
assignee: []
created_date: '2027-01-02T00:37:40Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.12
references:
  - >-
    https://github.com/martin2844/OpenBonk/tree/5f0d282efdc7d44021d9d50dfb74871a8b8345fd/unity/OpenBonk/Assets/Scripts/Assembly-CSharp/Assets/Scripts/Game/Spawning/New
  - TASK-084.05.12
  - TASK-094.02
documentation:
  - docs/vita-offline.md
  - docs/vita-combat.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 431000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview spawns ordinary enemies by rotating through the active kinds at a fixed pace, and approximates the card-draw budget as a flat 1.5 credits (see "Graveyard enemy pool" and the list of values not measured in docs/vita-offline.md). The PC game spawns from a credit economy instead: credits accrue over time, are spent on weighted random enemy cards at each summon interval, and elite variants and a per-cycle cap shape the crowd. Until the preview uses that economy, enemy counts, mix and pacing over a stage differ from the PC, which undermines the feel and the performance measurements the port is judged on. The same gap blocks the unfiled Forest enemy pool and stock spawning work and leaves the Challenge shrine's elite enemies and credit-card summoner missing.

Unverified lead: OpenBonk's reconstructed C# (BaseSummoner, StageSummoner, EnemyCard under Assets/Scripts/Game/Spawning/New) models the economy. Read as a starting point only. The reconstruction is not a byte-for-byte decompilation, so every constant and formula must be confirmed against the pinned build's native code (the StageSummoner RVAs are already recorded in docs/vita-offline.md) or a played Windows run before it is used. Leads to confirm: credits per second grows with stage time and is scaled by enemy-amount and map multipliers, and is reduced once a target enemy count is reached; a difficulty- and stage-index-based multiplier; a summon interval that shrinks with difficulty; enemy cards in normal and elite form, where elite costs more and has a small weight; a per-cycle and per-second spawn cap; and affordable-card selection that is weighted when weights are on and most-expensive-first when they are off. Out of scope: runtime enemy stat scaling (TASK-094.02) and the boss and swarm timelines, which stay separate.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each credit-economy input used by the preview (credit rate, multiplier, summon interval, card cost and weight, elite rule, spawn caps, target-count reduction) is confirmed from the pinned build's native code or a measured PC run, and the source of each value is recorded in docs/vita-offline.md
- [ ] #2 Values that cannot be confirmed are listed in docs/vita-offline.md as approximations with the reason, and the flat 1.5 credit budget is removed
- [ ] #3 Host fixtures written red first cover credit accrual over time, spending on a weighted random affordable card, elite card cost and weight, the per-cycle and per-second caps, and the reduced rate once the target count is reached
- [ ] #4 Forest, Desert and Graveyard ordinary spawns in the offline preview draw from the credit economy; the timed swarms, stage bosses and crypt encounters keep their existing behavior
- [ ] #5 Spawn behavior is deterministic for a given seed in the desktop fixtures, and the existing offline desktop fixtures stay green under ASan/UBSan
- [ ] #6 A short patched Vita3K run on a fresh profile shows ordinary enemy counts rising over a stage without a spawn burst or stall, with enemy counts over time recorded next to a PC capture of the same stage where one exists
- [ ] #7 task check passes and docs/vita-offline.md describes the spawn model, replacing the text that calls the budget unknown
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
