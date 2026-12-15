---
id: TASK-087.02
title: 'Dev harness: silver command reads or sets the player''s silver'
status: Done
assignee: []
created_date: '2026-12-14T22:39:29Z'
updated_date: '2026-12-15T03:42:25Z'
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
- [x] #4 The shop and any silver display show the new amount, and a purchase spends from it, confirmed in the running game
- [x] #5 The set balance persists through a clean relaunch like earned silver does, or the task records that it does not
- [x] #6 Tests for the command's argument handling are written first
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Tests first: TryParse silver cases in tests/MegabonkLevels.Tests/harness_command_tests.cs (read, set, negative/float/string/bool rejected, above cap rejected); run red.
2. harness_command.cs: HarnessCommandKind.Silver, SilverArgs, TryParseSilver, MaxSilverAmount; dev_harness.cs dispatch to new player_silver.cs.
3. player_silver.cs: operate on SaveManager.Instance.progression (profile state, no live run needed). Research live whether AddSilver/RemoveSilver feed a stat (gold threw 'Stats should only increment') and whether the shop reads progression.silver; choose set mechanism (delta vs field write + A_SilverChanged) accordingly, and persist via SaveProgression.
4. Live: task mod:build, run.py relaunch, drive silver through harness/commands files: read, raise, lower, shop display, purchase, quit/relaunch persistence. Pick cap from the UI.
5. dotnet test, task check, record evidence, conventional commit. run.py/MCP/docs stay for TASK-087.03.

Remaining AC #4: use the documented cold-start Wine setup with a dedicated offline prefix and copied game install, pin both path overrides, and check the actual save and harness locations. Inspect the stock Shop and get maintainer approval for the disposable profile and exact upgrade before any silver write or purchase. Record initial balance and price, set and reread silver, capture the Shop, press its stock Buy control once, then capture and reread the resulting upgrade and balance. Verify the difference against the displayed price. Run the required checks and record baseline failures.

Maintainer approved relaunching and playing a stock run on the isolated cold profile to make the Shop available. Inspect the Shop afterward and pause for separate approval of the exact purchase and harness funding.

Maintainer approved five additional short stock runs on the same disposable profile to reach the Shop’s six-run gate. Use stock character and map controls, normal death and summary screens, and inspect the Shop before requesting the separate purchase approval.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Live evidence (plain Wine, Tony McZoom, Forest example level): read returned baseline 14302; sets to 500, 20, the 2000000000 cap and back all applied with before/after matching; -1 rejected with "field 'amount' must be an integer from 0 to 2000000000". Lowering works through RemoveSilver with no 'Stats should only increment' failure. In-run HUD showed 4,242 then 100 after sets. Main menu and Shop header both showed 5,000 immediately after a set from the main menu, so the displays follow progression.silver.

Persistence: SaveManager only writes progression at game over, so a set alone did not reach disk (progression.json mtime unchanged). profile_silver.cs now calls SaveManager.SaveProgression after a set; the file rewrote within the second, and 4242 survived run.py quit plus relaunch (read back 4242).

Not done (AC #4 purchase): every Shop entry on this profile is maxed (Buy disabled) and the locked Unlocks entries seen (Roberto, Old Mask, hats) are quest/find gated, so no silver purchase was available to test spend. Stock UI was driven by real OS clicks from a throwaway Swift helper; TASK-088 tracks in-process listing and pressing of stock buttons, and TASK-088.04 reading shop prices, which would let this check be finished without OS input.

Not run yet: task check. dotnet test tests/MegabonkLevels.Tests passed (2980). Balance restored to 14302 at the end of testing.

AC #4 blocked at the approval checkpoint. The default checkout targets the maintainer’s Wine profile. A separate cold offline install under `.tools/task-087.02/wine` was verified with both `MEGABONK_WINE_PREFIX` and `MEGABONK_GAME_DIR` pinned, relative Doorstop paths, its own working harness, Steam API initialization unavailable, and the only created progression file under the disposable prefix’s `drive_c/users/crossover/AppData/LocalLow/Ved/Megabonk/Saves/CloudDir/0/`. The stock menu and `run.py silver` both showed 0 (`{"before":0,"after":0}`), but the fresh profile exposes only Play and utility controls, with no Shop button. Evidence: `.tools/task-087.02/cold-main-menu.png` (local). No silver set, refund, or purchase was attempted. Exited through the disposable instance’s stock menu and confirmed the maintainer’s progression file still matched its checksum. To proceed, use a maintainer-approved Shop-ready disposable profile or get approval to progress this cold profile until Shop opens, then separately confirm the exact purchase before any harness funding or buy.

Verification on main at 9dd68d9: `dotnet test tests/MegabonkLevels.Tests` passed all 3,070 tests. `task check` stopped during Python tests at the pre-existing `tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws` (authored spot `(31.724, 18.4848, 88.704)` unreachable; 3,421 passed, one skipped, one xfailed). The lint stage was not reached. Separate `dotnet format --verify-no-changes --no-restore` runs for the mod and test projects both exited 2 with baseline findings in untouched sources, including `placement_probe.cs`, `editor_editing_support.cs`, `console_command_tokenizer_tests.cs`, and `WarehouseKit.cs`. Local logs are in `.tools/task-087.02/`.

With maintainer approval, ran one stock Forest Tier 1 session as Sir Oofie on the disposable profile, ended it with the harness kill command and confirmed both stock result screens. The normal run reward took the profile from 0 to 1 silver and Unlocks appeared, but Shop was still absent (`.tools/task-087.02/first-run-summary.png` and `after-first-run-menu.png`). In shipped 1.0.69, `MainMenu.RefreshButtons` uses `MenuMeta.HasMenuShop`; the latter checks a stat against `numRunsForShop`, initialized to six. The maintainer profile progression checksum still matched. No direct silver set or purchase attempted; AC #4 remains open.

Ran `task lint` separately because `task check` stops before lint; markdownlint, Ruff, and the site’s Deno formatting and lint checks passed.

After the five additional approved stock runs, the Shop appeared on the isolated profile following run six. `run.py silver` and the open Shop both showed 1. The selected Silver upgrade (Increase Silver earned) had zero ranks filled, no Refund control, and a displayed first-rank Buy price of 5 silver. Evidence: `.tools/task-087.02/shop-initial.png` (local). Awaiting separate approval to set the isolated balance to 500 and buy that rank once through the stock Buy button.

AC #4 verified live on Megabonk 1.0.69, using the maintainer-approved offline copy under `.tools/task-087.02/wine` with the isolated `CloudDir/0` profile and no Steam API session. Initial bare `run.py silver` returned `{"before":1,"after":1}`; the Shop showed 1 silver, Silver (Increase Silver earned) at rank 0, and Buy priced at 5. `run.py silver 500` returned `{"before":1,"after":500}` and a bare reread returned `{"before":500,"after":500}`. The open Shop showed 500 and the same rank-0 upgrade and 5-silver price. Pressed `UI/Tabs/W_Shop/Footer/Footer/Content/BuyContainer/B_Buy` exactly once via the stock control’s click handler. The Shop then showed 495, exactly one filled rank marker, and 11 silver for the next rank. A bare reread returned `{"before":495,"after":495}`; 500 − 495 = 5, exactly the displayed price. The maintainer Steam profile’s progression checksum was unchanged.

Local screenshots: `.tools/task-087.02/shop-approved-initial.png` (1, rank 0, price 5), `.tools/task-087.02/shop-before-buy.png` (500, rank 0, price 5), and `.tools/task-087.02/shop-after-buy.png` (495, rank 1, next price 11). The same directory holds the CLI read/set/readback and single Buy result transcripts (`silver-initial.jsonl`, `silver-set.jsonl`, `silver-before-buy.jsonl`, `shop-buy.jsonl`, `silver-after-buy.jsonl`). No code changes were needed. The in-run gold purchase is still open in parent TASK-087.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Verified that the stock Shop spends from the profile balance set by the silver harness. On the approved isolated offline profile, the initial 1 silver became 500 in both the CLI and the Shop. One purchase of the first Silver upgrade rank at its advertised price of 5 advanced the upgrade from rank 0 to 1 and left 495 in both displays. Before/after screenshots and CLI results are recorded in the notes. The maintainer’s Steam profile was untouched. The existing command, tests, and docs shipped in 7bc0186 and d211b93; this verification needed no code changes. All 3,070 .NET tests and separate `task lint` passed. `task check` remains blocked by the baseline KF1 ground-reachability test, and independent format checks still report existing findings in untouched files.
<!-- SECTION:FINAL_SUMMARY:END -->
