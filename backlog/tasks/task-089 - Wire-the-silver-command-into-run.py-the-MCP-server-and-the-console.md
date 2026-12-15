---
id: TASK-089
title: Wire the silver command into run.py, the MCP server and the console
status: Done
assignee: []
created_date: '2026-12-15T00:30:49Z'
updated_date: '2026-12-15T02:16:36Z'
labels:
  - harness
dependencies:
  - TASK-087.02
references:
  - src/MegabonkLevels.Mod/harness_command.cs
  - src/MegabonkLevels.Mod/profile_silver.cs
  - src/megabonk_harness/run.py
  - src/megabonk_harness/mcp_server.py
  - src/MegabonkLevels.Mod/console_command_registry.cs
priority: low
type: enhancement
ordinal: 382000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The mod already has a silver harness command (commit 7bc0186, TASK-087.02): {"command":"silver"} reads the profile balance and {"command":"silver","amount":N} sets it (0 to 2,000,000,000). Nothing in Python or the console reaches it, so during the TASK-088.02 purchase check it had to be sent as a raw command file. Add the same wiring press-button has: a run.py subcommand, an MCP tool and a console verb, plus docs.

Out of scope: any change to what the command does in the mod; the gold command, which also has no run.py wiring (note it in the task notes, do not wire it here without asking).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 run.py silver prints the balance and run.py silver --amount N (or a positional amount, matching how sibling commands take values) sets it; a negative or non-integer amount is rejected before anything is sent
- [x] #2 An MCP tool silver(amount?) returns {before, after} and rejects a bad amount as a tool error
- [x] #3 A console verb reads or sets the balance through the same command, gated like the other dev verbs
- [x] #4 Tests for the payload builder, argument validation, the MCP tool and the console verb are written first and run red
- [x] #5 Verified in the running game: the read matches the on-screen balance, and a set shows in the Shop footer counter
- [x] #6 docs/development.md documents the subcommand, tool and verb, including the before/after result shape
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
Plan (recorded before implementation, after research at ebae9bc; press-button wiring 89ca613 is the template).
1. Console verb: player.silver [N], placed after player.add_item in console_command_registry.cs and following it exactly: gated (dev flag, like the other player verbs), args.Count is 0 or 1, amount validated with Int(args[0], 0, HarnessCommand.MaxSilverAmount, out amount) so a negative, non-integer or above-cap word replies with the usage line and binds nothing; 0 args reads, 1 sets (SilverArgs.Amount). Naming: player.* not debug.* because it is player economy state and player.add_item already validates an amount this way; debug.* is for debug introspection. Gold gets no verb (same gap as run.py; noted, out of scope).
2. run.py: MAX_SILVER_AMOUNT = 2_000_000_000 (mirrors MaxSilverAmount). build_silver_command(amount=None) returns {command:silver}, adds amount, and raises ValueError for bool/non-int/negative/above-cap like build_damage_command. silver_amount(value) argparse type validator raises ArgumentTypeError (SystemExit before anything is sent, like damage_amount). Positional optional amount matching item (run.py silver [AMOUNT]). silver_payload maps args; dispatch case silver near item; usage-text line after the item line.
3. mcp_server.py: silver(amount?) tool after item: raises ToolError before sending for amount < 0 or > MAX_SILVER_AMOUNT (non-integers are refused by the int schema), payload via run.build_silver_command; docstring states the {before, after} shape and that a set writes the profile and can fund Shop purchases.
4. Tests first, run red. tests/test_run.py: build read/set shapes (0 and cap included), builder rejects -1/1.5/True/'5'/cap+1 with pytest.raises(ValueError, match integer), CLI parse_args rejects '-1'/'1.5'/'five'/cap+1 with SystemExit, payload mapping for silver and silver 500, and a silver-prints-result-JSON test like the item one. tests/test_mcp_server.py: INPUT_TOOL_CASES entries silver {} and silver {amount:0}/{amount:1000}; bad-amount (-1, cap+1) is_error and seen == [] (interact-style test). tests/MegabonkLevels.Tests/console_command_registry_tests.cs: Bindings entries player.silver and player.silver 500 -> Silver; gated-verb InlineData player.silver 500; bad-arg InlineData player.silver -1 / lots / 2000000001 / 1 2; a Fact like Bind_CarriesItemNameAndAmount asserting Silver.Amount null on read and exact on set.
5. docs/development.md: command-table row after item ({"command":"silver"} / amount / run.py silver [AMOUNT]); add silver to the Results-section list of commands that return a result (missing since 7bc0186); new '## Profile silver' section after '## Player items' documenting run.py/MCP/console spellings, the {before, after} result shape, the 0..2,000,000,000 range and where it is enforced (CLI and MCP before sending, TryParseSilver in the mod), that a set applies the delta through AddSilver/RemoveSilver and saves progression immediately with no run needed; add silver to the MCP tools list and its carry-data/validation sentence; add silver to the Not-covered return-data list.
6. Verify: dotnet test tests/MegabonkLevels.Tests and task check. Name expected failures in notes: tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws and the pre-existing dotnet format findings in files untouched here (placement_probe.cs etc.).
7. Live: task mod:build, uv run scripts/run.py relaunch --no-level (MEGABONK_DEV=true in .env). Read path: run.py silver vs the main-menu top-right counter in a screenshot. Set path: ASK the maintainer first (it writes the profile); only if approved, set, confirm the Shop footer counter, then restore the original value (14,288 at writing) and confirm by read. The connected megabonk MCP server predates press_button and must be restarted after the Python change before using its tools. The console verb can be exercised live with run.py console 'player.silver'.
8. Finalize per the finalization guide: behavior-level evidence per AC, finalSummary, Done, conventional commit with no attribution. Out of scope: any change to the mod command, gold wiring, TASK-087.02 AC #4.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Gap noted per task: the gold harness command (HarnessCommandKind.Gold, PlayerGold, MaxGoldAmount 2,000,000,000, added before silver) has the same wiring gap: no run.py subcommand, no MCP tool, no console verb and no docs. Not wired here; TASK-087.03 covers exposing gold.

Research done at HEAD ebae9bc; silver exists only in the mod (TryParseSilver, ProfileSilver.Apply returning {before, after}) and in tests/MegabonkLevels.Tests/harness_command_tests.cs. Working tree clean. Paused before implementation pending maintainer go-ahead; the set-path live check additionally needs explicit approval to write the profile balance (restore 14,288 afterwards).

Implemented at the recorded plan; tests written first and observed red before implementation (16 collection errors in test_run.py for the missing run symbols, 3 unknown-tool failures in test_mcp_server.py, 8 failing registry cases in dotnet). After implementation: 602 passed in test_run.py+test_mcp_server.py; dotnet test 3060 passed; task check fails only the pre-existing tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws (kf1 pack geometry, untouched by this diff); task lint clean. Live (relaunch --no-level at version 1.0.69): run.py silver -> {"before":14288,"after":14288}; run.py console 'player.silver' -> same; main-menu screenshot top-right counter reads 14,288, matching the read. CLI rejects -1, 2000000001 and lots with exit 2 (argparse, nothing sent). Set-path check (Shop footer) awaits maintainer approval.

Set-path live check done with maintainer approval: run.py silver 500 -> {"before":14288,"after":500}; pressed UI/Tabs/Menu/Content/Main/Buttons/B_Shop via press-button and the on-screen counter read 500 with the Shop open (A_SilverChanged reaches open counters); restored with run.py silver 14288 -> {"before":500,"after":14288}, then a bare read returned {"before":14288,"after":14288} and the screenshot counter read 14,288 again. Profile balance left at its original 14,288. The connected megabonk MCP server still needs a restart to pick up the new silver tool; its behavior is unit-tested (payload round-trip and the bad-amount tool-error-sends-nothing case).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Wired the existing silver harness command into all three surfaces, copying the press-button wiring (89ca613); the mod-side command is unchanged.
run.py: `silver [AMOUNT]` subcommand (positional optional amount, matching `item`). MAX_SILVER_AMOUNT = 2_000_000_000 mirrors the mod cap; build_silver_command raises ValueError for bool/non-int/negative/above-cap; the silver_amount argparse validator exits with code 2 before anything is sent (verified live for -1, 2000000001, lots); dispatch prints the result JSON, so a read prints {"before":n,"after":n}.
MCP: silver(amount?) after item; a negative or above-cap amount raises a tool error before sending (fake-mod test asserts nothing reached the harness); otherwise the payload round-trips and returns the result file object.
Console: player.silver [N] after player.add_item, dev-gated like the other player verbs, amount validated with Int(args[0], 0, HarnessCommand.MaxSilverAmount); 0 args reads, 1 sets; bad amounts get the usage line and bind nothing.
Tests first (observed red: 16 collection errors in test_run.py, 3 unknown-tool failures in test_mcp_server.py, 8 failing registry cases in dotnet, all before implementation): payload builder shapes and rejections, CLI SystemExit rejections, payload mapping, result-JSON printing, INPUT_TOOL_CASES entries, tool-error-sends-nothing, Bindings/gated/bad-arg entries and Bind_CarriesSilverAmount. After: 602 Python tests passed, dotnet 3060 passed, task lint clean. task check fails only the pre-existing tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws (kf1 pack geometry, untouched here).
Docs: new 'Profile silver' section (spellings, {before, after} shape, 0..2,000,000,000 enforced at CLI/MCP before sending and by TryParseSilver in the mod, AddSilver/RemoveSilver + immediate profile save, Shop warning), plus silver added to the command table, the Results return-data list, the MCP tools list and its validation sentence, and the Not-covered return-data list.
Live at version 1.0.69 (relaunch --no-level): run.py silver read 14,288 matching the main-menu top-right counter; with maintainer approval a set to 500 showed 500 on the Shop screen counter, then restored to 14,288 confirmed by read and screenshot. Live console check: run.py console 'player.silver' returned the same result.
Out of scope, noted: gold (HarnessCommandKind.Gold) has the identical wiring gap and stays unwired (TASK-087.03); TASK-087.02 AC #4 (purchase-spend check) untouched.
<!-- SECTION:FINAL_SUMMARY:END -->
