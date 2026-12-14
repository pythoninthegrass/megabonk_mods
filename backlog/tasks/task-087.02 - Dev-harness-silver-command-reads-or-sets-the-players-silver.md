---
id: TASK-087.02
title: 'Dev harness: silver command reads or sets the player''s silver'
status: In Progress
assignee: []
created_date: '2026-12-14T22:39:29Z'
updated_date: '2026-12-14T23:26:21Z'
labels:
  - harness
dependencies: []
parent_task_id: TASK-087
priority: medium
ordinal: 375000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Checks of the silver economy in the shipped game (the character shop, quest rewards, unlock prices) need a profile holding a chosen amount of silver, which today takes many runs. The pinned build has `AddSilver`/`RemoveSilver` and an `A_SilverChanged` event on a class holding an int `silver` field (see .tools/il2cpp_dump/dump.cs); the worker confirms which silver balance the shop spends from. The existing `item` command is the pattern for a read-or-set value.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A `silver` harness command reads the current silver balance
- [x] #2 With an amount, the `silver` command sets the balance
- [x] #3 A negative amount is rejected with a clear error
- [ ] #4 The shop and any silver display show the new amount, and a purchase spends from it, confirmed in the running game
- [x] #5 The set balance persists through a clean relaunch like earned silver does, or the task records that it does not
- [x] #6 Tests for the command's argument handling are written first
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
1. Tests first: TryParse silver cases in tests/MegabonkLevels.Tests/harness_command_tests.cs (read, set, negative/float/string/bool rejected, above cap rejected); run red.
2. harness_command.cs: HarnessCommandKind.Silver, SilverArgs, TryParseSilver, MaxSilverAmount; dev_harness.cs dispatch to new player_silver.cs.
3. player_silver.cs: operate on SaveManager.Instance.progression (profile state, no live run needed). Research live whether AddSilver/RemoveSilver feed a stat (gold threw 'Stats should only increment') and whether the shop reads progression.silver; choose set mechanism (delta vs field write + A_SilverChanged) accordingly, and persist via SaveProgression.
4. Live: task mod:build, run.py relaunch, drive silver through harness/commands files: read, raise, lower, shop display, purchase, quit/relaunch persistence. Pick cap from the UI.
5. dotnet test, task check, record evidence, conventional commit. run.py/MCP/docs stay for TASK-087.03.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Live evidence (plain Wine, Tony McZoom, Forest example level): read returned baseline 14302; sets to 500, 20, the 2000000000 cap and back all applied with before/after matching; -1 rejected with "field 'amount' must be an integer from 0 to 2000000000". Lowering works through RemoveSilver with no 'Stats should only increment' failure. In-run HUD showed 4,242 then 100 after sets. Main menu and Shop header both showed 5,000 immediately after a set from the main menu, so the displays follow progression.silver.

Persistence: SaveManager only writes progression at game over, so a set alone did not reach disk (progression.json mtime unchanged). profile_silver.cs now calls SaveManager.SaveProgression after a set; the file rewrote within the second, and 4242 survived run.py quit plus relaunch (read back 4242).

Not done (AC #4 purchase): every Shop entry on this profile is maxed (Buy disabled) and the locked Unlocks entries seen (Roberto, Old Mask, hats) are quest/find gated, so no silver purchase was available to test spend. Stock UI was driven by real OS clicks from a throwaway Swift helper; TASK-088 tracks in-process listing and pressing of stock buttons, and TASK-088.04 reading shop prices, which would let this check be finished without OS input.

Not run yet: task check. dotnet test tests/MegabonkLevels.Tests passed (2980). Balance restored to 14302 at the end of testing.
<!-- SECTION:NOTES:END -->
