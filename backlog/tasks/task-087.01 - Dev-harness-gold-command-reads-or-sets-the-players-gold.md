---
id: TASK-087.01
title: 'Dev harness: gold command reads or sets the player''s gold'
status: In Progress
assignee: []
created_date: '2026-12-14T22:39:24Z'
updated_date: '2026-12-14T22:41:48Z'
labels:
  - harness
dependencies: []
parent_task_id: TASK-087
priority: medium
ordinal: 374000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Route and shop checks against the shipped game need a player with enough gold, which today takes a long play session. The pinned build's PlayerInventory has a `gold` float property, a `goldInt` int property and `ChangeGold(int amount)` (see .tools/il2cpp_dump/dump.cs). The existing `item` command (`harness_command.cs`, `player_items.cs`) is the pattern for a read-or-set player value.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A `gold` harness command reads the live player's gold
- [ ] #2 With an amount, the `gold` command sets the live player's gold
- [ ] #3 `gold max` sets the largest value the HUD and shop accept
- [ ] #4 Setting gold with no live player is rejected with a clear error
- [ ] #5 The HUD and the shop show the new amount, and a purchase spends from it, confirmed in the running game
- [ ] #6 Tests for the command's argument handling are written first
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
1. Tests first in tests/MegabonkLevels.Tests/harness_command_tests.cs, mirroring the item tests: gold with no amount parses as a read; an integer amount parses exactly; "max" parses as the max request; bad fields (negative, fractional, string other than "max", over the cap) fail naming 'amount'. Run them red.
2. Add HarnessCommandKind.Gold, a GoldArgs type (Amount, Max) and TryParseGold in src/MegabonkLevels.Mod/harness_command.cs, following TryParseItem.
3. Add src/MegabonkLevels.Mod/player_gold.cs following player_items.cs: reads MyPlayer.Instance.inventory (PlayerInventory), throws 'no player: start a run first' when absent, returns before/after of goldInt, and sets by ChangeGold(target - goldInt). Dispatch it from dev_harness.cs.
4. Open question for the live check: what cap the HUD and shop accept (PlayerInventory has hasHitGoldCap and static maxGoldPerFrame, and ChangeGold may clamp or throttle). Determine the 'max' value from the running game, not a guess, and record it.
5. Verify in the running game (relaunch, HUD and shop show the amount, a purchase spends from it), then docs are left to TASK-087.03 which owns the command table.
Checkpoint: task check and focused dotnet tests before finalizing.
<!-- SECTION:PLAN:END -->
