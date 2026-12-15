---
id: TASK-087.03
title: 'Dev harness: expose gold and silver through run.py, the MCP server and docs'
status: Done
assignee: []
created_date: '2026-12-14T22:39:29Z'
updated_date: '2026-12-15T02:54:56Z'
labels:
  - harness
  - mcp
dependencies:
  - TASK-087.01
  - TASK-087.02
parent_task_id: TASK-087
priority: medium
ordinal: 376000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The `gold` and `silver` harness commands are usable by agents only once the Python wrapper and the MCP server expose them and the harness command table documents them. This is the client side of the two commands.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 `run.py gold [AMOUNT|max]` reads or sets gold
- [x] #2 `run.py silver [AMOUNT]` reads or sets silver
- [x] #3 MCP `gold` and `silver` tools send the same commands
- [x] #4 Parameter-to-command tests are written first, alongside the existing `item` tests in tests/test_run.py and tests/test_mcp_server.py
- [x] #5 docs/development.md lists both commands in the harness command table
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
Plan (recorded before implementation at HEAD d211b93; TASK-089/d211b93 silver wiring is the template, copied exactly, plus the wire's max keyword).

Source confirmed first: TryParseGold (harness_command.cs) accepts no amount (read), an integer 0..MaxGoldAmount (2,000,000,000), or the literal string "max" (Max), rejecting anything else with "field 'amount' must be an integer from 0 to 2000000000 or \"max\"". PlayerGold.Apply (player_gold.cs) reads MyPlayer.Instance.inventory (run-scoped; fails "no player: start a run first"), applies the target through PlayerInventory.ChangeGold in maxGoldPerFrame chunks (resetting goldThisFrame between chunks), throws "gold stuck at N; the game refused a change of D" as a stuck guard, and never calls SaveManager — a set touches the run only, never the profile. So a live set needs no restore.

Decisions:
- MCP signature: gold(amount?) accepting int | "max" | None (one amount field mirroring the wire contract: int sets, the literal string "max" sets Max, None reads). Chosen over a separate max flag because the wire has a single amount field, the union cannot express contradictory combinations (a max flag alongside an amount), and "max" as the string value is already the documented wire spelling. Case-sensitive "max" only, matching the mod parser's text == "max".
- Console verb: add player.gold [N|max] even though this task's older ACs do not list one; TASK-089 added player.silver anyway, and matching the newer precedent keeps the read-or-set player economy verbs at parity. player.* namespace like player.add_item/player.silver.

Steps:
1. Tests first, run red, mirroring the d211b93 silver tests. tests/test_run.py: build_gold_command read/set shapes (no amount, 0, 500, cap) and the max shape ("max" -> amount "max"); builder rejects -1/1.5/True/"5"/"lots"/cap+1 with ValueError match integer...2000000000...max; CLI parse_args rejects "-1"/"1.5"/"five"/"MAX"/cap+1 with SystemExit and accepts "max"; gold_payload mapping for gold, gold 0, gold 500, gold max; gold-prints-result-JSON like the silver one. tests/test_mcp_server.py: INPUT_TOOL_CASES entries gold {} / {amount:0} / {amount:500} / {amount:"max"}; a parametrized gold bad-amount (-1, cap+1, "lots") tool-error test asserting nothing reached the harness. tests/MegabonkLevels.Tests/console_command_registry_tests.cs: Bindings entries player.gold / player.gold 500 / player.gold max -> Gold; gated-verb InlineData player.gold 500; bad-arg InlineData player.gold -1 / lots / 2000000001 / 1 2 / max max; Fact Bind_CarriesGoldAmount asserting read (Amount null, Max false), set (Amount 500, Max false) and max (Amount null, Max true).
2. run.py: MAX_GOLD_AMOUNT = 2_000_000_000 (mirrors MaxGoldAmount). build_gold_command(amount=None) returns {command gold}, adds amount when it is an int 0..cap or the literal string "max", raises ValueError for bool/non-int/negative/above-cap/other strings. gold_amount(value) argparse type: returns the string "max" unchanged, else int + builder validation, raising ArgumentTypeError (exits 2 before anything is sent). gold [AMOUNT|max] subparser after silver, gold_payload, dispatch case gold after silver, usage line after the silver line.
3. mcp_server.py: gold(amount?) tool after silver; raises ToolError before sending for a negative, above-cap, or non-"max" word amount; payload via run.build_gold_command; docstring states the {before, after} shape, the max keyword, that a run must be live, and that a set is run-scoped and never writes the profile.
4. console_command_registry.cs: player.gold verb after player.silver, dev-gated like the other player verbs, args.Count is 0 or 1; literal "max" binds GoldArgs.Max, otherwise Int(args[0], 0, HarnessCommand.MaxGoldAmount) binds Amount; 0 args reads; anything else is NoMatch (usage line, binds nothing).
5. docs/development.md: gold row after the silver row in the command table; add gold to the Results return-data list, the MCP tools list, its validation sentence and its carry-data list, and the Not-covered return-data list; new "## Run gold" section after "## Profile silver" covering the three spellings incl. max, the {before, after} shape, the run requirement and its error, the chunked ChangeGold application (maxGoldPerFrame, goldThisFrame reset) and stuck guard, and that a set never saves the profile; fix the Profile silver closing sentence that still says gold has no wiring to point at the new section instead.
6. Silver half: this task's ACs #2 (run.py silver), #3 (silver tool) and #5 (docs) are already satisfied by d211b93. Verify with behavior evidence (rerun the silver tests, a live silver read, docs section present) and close pointing at that commit; do not re-implement.
7. Verify: dotnet test tests/MegabonkLevels.Tests and task check. Expected failures named in notes: tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws (pre-existing) and pre-existing dotnet format findings in untouched files.
8. Live: task mod:build, restart the connected megabonk MCP server after the Python change, relaunch with the default forest level (NOT --no-level; gold needs a live player) and leave editor mode so the HUD shows. run.py gold read vs the HUD gold counter in a screenshot; run.py console 'player.gold' returns the same. Set path run.py gold 500 then run.py gold max: run-scoped and dies with the run, so no restore needed — but stop and ask the maintainer if anything suggests the value persists past the run.
9. Finalize per the finalization guide: behavior-level evidence per AC, finalSummary, Done, conventional commit (feat(harness): ...) with no attribution. TASK-087.02 stays In Progress untouched (AC #4 is the maintainer's call; it blocks this task in the graph — expected). Do not close parent TASK-087 (its AC #4 purchase-spend check is separate); record any incidental evidence toward it.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
- AC #1: In the default forest run, with editor mode off, the CLI and `player.gold` each read 26, matching the HUD. `gold 500` returned `{"before":26,"after":500}`; `gold max` returned `{"before":500,"after":2000000000}`. Screenshots showed 500 and 2,000,000,000 in the HUD. Invalid CLI amounts (-1, 1.5, five, MAX, 2000000001) exited 2 without sending. Console tests verified the dev gate and bad-argument handling. No purchase was made; the parent task's purchase check remains open.
- AC #2: Silver wiring shipped in d211b93. Its live evidence records a read of 14,288 matching the menu, a set to 500 matching the Shop counter, and a restore to 14,288. The current CLI again read 14,288, matching the live HUD. No silver writes were needed for this task.
- AC #3: MCP round-trip tests captured the expected read, numeric-set and max gold payloads and the existing silver read and set payloads. The invalid-gold cases returned tool errors with no command sent. A fresh checkout-backed MCP subprocess read gold at 2,000,000,000 and silver at 14,288 from the live game and rejected an unknown word, a boolean and a float. The stale git-sourced connection was not used.
- AC #4: Tests preceded implementation. Red: test_run.py could not collect without MAX_GOLD_AMOUNT, four MCP round-trip cases failed on the missing tool, and ten C# tests failed on the missing verb. Added MCP tests for numeric strings, booleans and whole-valued floats before making the schema strict; the latter two reproduced coercion. Afterward, 626 focused Python tests and 3,070 .NET tests passed. Reverse tab completion now cycles through both player.g matches.
- AC #5: Both command-table entries document the CLI/wire forms exercised above. The silver documentation came from d211b93; the Run gold section documents the result shape, literal max, live-player requirement, chunked application, stuck guard and lack of a profile write.
- `task lint` passed. `task check` remains red on the pre-existing `tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws` (3,421 Python tests passed, one skipped and one xfailed). Separate `dotnet format --verify-no-changes` runs reported pre-existing findings in untouched files, including placement_probe.cs, editor_editing_support.cs and console_command_tokenizer_tests.cs. The task-check DoD stays unchecked.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Exposed the shipped run-scoped gold command through `run.py gold [AMOUNT|max]`, MCP `gold(amount?)`, and the dev-gated `player.gold [N|max]` console verb. All three forms support reads, exact numeric sets, and the literal max keyword. The forest HUD matched the CLI and console read at 26 and both sets at 500 and 2,000,000,000. The silver CLI, tool, and docs were verified from d211b93 without reimplementation. Focused tests and lint passed; the pre-existing KF1 test failure and unrelated format findings are recorded in the notes.
<!-- SECTION:FINAL_SUMMARY:END -->
