---
id: TASK-094.02
title: >-
  Match the PC combat numbers in the Vita preview after the rest of the game is
  at parity
status: To Do
assignee: []
created_date: '2026-12-26T22:04:47Z'
updated_date: '2027-01-02T01:55:36Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-094
priority: low
ordinal: 406000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Decided by the owner: the Vita preview will follow the pinned PC build's implementation numbers, and this work waits until the rest of the game is at parity. Do not start it while the port's content and systems under TASK-084.05 (characters, weapons, tomes, items, passives, shop, quests, maps and encounters) are still incomplete, because stock enemy scaling assumes stock player power and would likely make the current preview unwinnable.

The preview converts base EnemyData stats, applies none of the runtime scaling, and uses its own values for parts of combat and player progression, so later stages are far easier than stock.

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
- [ ] #1 The rest of the port is at parity before this work starts, with the evidence for that recorded here
- [ ] #2 Enemy HP, damage and speed scaling are measured in the running PC game at each stage index for ordinary enemies and bosses, including the time-based terms, without writing to a real save
- [ ] #3 Enemy scaling and player combat numbers in the preview match the pinned PC build, with host fixtures written red first
- [ ] #4 Each preview value that still differs from the PC is listed in docs/vita-offline.md with its reason
- [ ] #5 A played run shows the matched difficulty can be completed, with harness-assisted checks labeled
- [ ] #6 docs/vita-offline.md states the stock formulas the preview follows
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The owner split the Forest Tier 1 part into TASK-094.03 and lifted the parity gate for that part only. This task keeps Forest Tiers 2 and 3, Desert and Graveyard, and its gate still applies to them.
<!-- SECTION:NOTES:END -->
