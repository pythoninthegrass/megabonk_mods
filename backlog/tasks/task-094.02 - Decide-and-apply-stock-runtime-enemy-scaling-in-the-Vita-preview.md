---
id: TASK-094.02
title: Decide and apply stock runtime enemy scaling in the Vita preview
status: To Do
assignee: []
created_date: '2026-12-26T22:04:47Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-094
priority: medium
ordinal: 406000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview converts base EnemyData stats and applies none of the pinned build's runtime scaling, so later stages are far easier than stock. Stock also scales the player's weapons and HP through a run, which the preview only partly does, so copying enemy multipliers alone would likely make the preview unwinnable. The work starts with a decision from the owner on how far to follow stock.

Static reading of the pinned Windows GameAssembly (SHA-256 4350a7ae25ba7aec35677c213fdceabbb638676bb00ab59131d7d9c37b6e3d9e), stage index zero-based:
- EnemyStats.GetHp (RVA 0x41B5E0): base HP x RunConfig tier factor (0.8 / 0.95 / 1.05; Graveyard 1.05) x (1 + additions + 1.1 x Difficulty) x EnemyHpMultiplier; elite, challenge and boss factors also apply. Bosses get x2.5 at stage index 1 and x5 at index 2.
- CombatScaling.GetHpMultiplierAddition (RVA 0x46F6B0): the stage addition is 0 / 27 / 145 x (1 + 0.45 x Difficulty) at stage index 0 / 1 / 2, plus time-based terms.
- EnemyStats.GetDamage (RVA 0x41B290): base damage x tier factor (0.75 / 0.95 / 1.1) x (1 + additions + Difficulty) x EnemyDamageMultiplier, elite x1.5. The stage addition (RVA 0x46F320) is 0 / 2 / 4.
- EnemyStats.GetSpeed (RVA 0x41BC50): base speed x tier factor (0.85 / 0.98 / 1.065) x (1 + additions + 0.5 x Difficulty) x EnemySpeedMultiplier, capped. The stage addition (RVA 0x46FAB0) is 0 / 0.18 / 0.46.

One live check: Pharaoh3 (8,000 base HP) loaded at stage index 2 with the tier capped to 0 had 4,672,675 maximum HP; 8000 x 0.8 x 5 x 146 is 4,672,000. Damage and speed have no live check. The time-based terms, the speed cap and stages other than the one checked are not confirmed live.

At Tier 3, stage index 2, zero Difficulty and before time terms, this gives Pharaoh3 about 6,132,000 HP and 220 damage (13 preview hits), against 8,800 HP for Sir Oofie and 2 hits in the preview.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 HP, damage and speed scaling are measured in the running PC game at each stage index for ordinary enemies and bosses, including the time-based terms, without writing to a real save
- [ ] #2 The owner's choice of which stock factors the preview follows, and how player power keeps pace, is recorded before preview code changes
- [ ] #3 The preview applies the chosen scaling, with host fixtures written red first
- [ ] #4 A played run shows the chosen difficulty can be completed, with harness-assisted checks labeled
- [ ] #5 docs/vita-offline.md states the stock formulas and where the preview differs
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
