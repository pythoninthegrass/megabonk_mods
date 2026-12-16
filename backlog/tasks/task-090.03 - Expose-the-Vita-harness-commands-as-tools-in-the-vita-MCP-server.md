---
id: TASK-090.03
title: Expose the Vita harness commands as tools in the vita MCP server
status: Done
assignee: []
created_date: '2026-12-16T18:35:31Z'
updated_date: '2026-12-16T19:33:28Z'
labels:
  - ps-vita
  - dev-harness
dependencies:
  - TASK-090.01
parent_task_id: TASK-090
ordinal: 388000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The vita MCP server already launches, installs and screenshots the port, but agents still write scratch scripts for everything the PC megabonk MCP offers (state, teleport, invulnerable, spawns, kill, interact, offers, level load). The vita MCP is a separate repository, so this work lands there and is pinned from this repository's docs. One tool surface with PC-matching names lets the same checks and evidence habits apply to both platforms.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The vita MCP server provides tools for state and every command from the gameplay-commands subtask, using the PC tool names and result shapes where the command applies.
- [x] #2 The tools work against the dedicated patched Vita3K portable profile, refuse to touch other profiles, and never modify a source save slot; a test verifies the refusal.
- [x] #3 Tool output marks harness-assisted commands so evidence can distinguish them from played input.
- [x] #4 Python tests written first in the vita_mcp repository cover command encoding, error handling and profile refusal without launching an emulator; existing vita MCP tests pass unchanged and its lint passes.
- [x] #5 This repository's docs pin the vita_mcp revision that provides the tools, and the PC megabonk MCP and run.py are unchanged.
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
Base: vita_mcp main at 25b6640 (control.py fast-forwarded in from the local feat/vita3k-control branch). New module src/vita_mcp/harness.py holds profile checking, command encoding and the queue transport; server.py gets thin typed tools. Tests first in tests/test_harness.py (tmp dirs, injected clock and sleep, a fake game that plays the queue protocol inside the injected sleep; no emulator).

Tools (PC names): state, teleport, invulnerable, spawns, kill_enemies, interact, dismiss_levelup, load. Each takes optional variant (offline or forest) and timeout.

Decisions:
1. Dedicated profile recognition: VITA3K_DATA must be a real directory named portable, the configured VITA3K_BIN must live beside it (inside the same parent, the patched copy the control patch requires), and it must hold the marker file .vita-mcp-harness that the user creates. Real profiles (Application Support) fail all three. Every harness tool, state included, runs this check first, because each one writes into the profile.
2. Save slots: tools only create files under ux0/data/<app>/harness/ and delete only files carrying their own unique command name; they never open the app's progress file. A test checks the progress bytes and mtime are untouched after every tool. Caveat recorded in docs: the game's own load-level and interact save progress inside the profile, which is why the profile is dedicated.
3. App folder: variant offline (MBVK00009, megabonk-vita-offline) or forest (MBVK00008, megabonk-forest). Omitted variant uses the running title's id if it is one of the two, else an error asking for variant. An uninstalled title and an unknown variant are tool errors. A missing harness folder (the game creates it at first poll) is reported as: the build has no harness or the game has not run; build with COMBAT_HARNESS=ON.
4. Transport: write commands/<name>.tmp (exclusive create), rename to .json; name is time_ns-pid-seq-verb, checked against all five folders so a collision bumps the sequence and never overwrites. Poll results/<name>.json; malformed or partial files keep being retried until the deadline, then fail as malformed with the path. Timeout while the command is still in commands/ removes it so it cannot fire later; timeout with the command in processing/ is reported as picked up without a result. ok:false becomes a ToolError carrying the game's error text. 512-byte limit enforced before writing.
5. Cleanup: after reading a result the tool deletes its own results file and its done/rejected/processing copy (after a short settle wait for the game's move), so the folders do not pile up. The game only scans commands/, so leftovers elsewhere never affected it.
6. load: tools accept character, tier, stage (sent as stageIndex), seed, and also the PC-only level, map and unseeded; any of those set is rejected before sending with a message naming the Vita equivalent. interact also takes force and rejects it. Tier 0-2, stage 0-tier, seed 0-4294967295 validated tool-side; character is passed through (the game checks Sir Oofie, Fox, CL4NK). Positions are [x, z]; a 3-number position is rejected with the reason.
7. Output shape: {"command","ok":true,"result":{game result unchanged},"assisted":bool}. assisted is true for every mutating tool regardless of the game's field (also when interact reports interacted:false, since a command was sent). For state, assisted is the game's own result.assisted (null if the game omitted it), so a read-only state call never claims assistance but shows whether the run already carries it.
8. For the next task: only state is usable in a played route; all other tools are assisted. dismiss-offers, kill and editor commands are not exposed.

Docs: vita_mcp README section plus docs/harness.md; megabonk_mods docs pin the resulting vita_mcp commit next to VITA_MCP_REPO in docs/vita-runtime.md (and development.md if it holds Vita harness setup). Verification: task test and task lint in vita_mcp, task check in megabonk_mods, one real run with the COMBAT_HARNESS build in a portable profile.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
vita_mcp main was fast-forwarded to 25b6640 (control.py was only on a local unpushed branch feat/vita3k-control, one commit ahead of 5736e02). The tools build on that revision.

Implemented in vita_mcp (uncommitted at this point, awaiting commit approval): src/vita_mcp/harness.py, eight tools in server.py, tests/test_harness.py (56 tests) and tests/fake_game.py, README section and docs/harness.md. Tests were written first and failed on the missing harness module before the implementation. task test: 150 passed (94 existing unchanged); task lint passes (ruff is fix-only; its one pending fix is pre-existing code in server.py).

Real run: COMBAT_HARNESS=ON offline build (MBVK00009) deployed into a scratchpad copy of the patched portable profile with the marker, driven through the in-process tool functions. state, load (Fox, tier 0, stage 0, seed 12345), teleport cell [7,7] -> position [60,60], invulnerable, spawns off, interact shrine (interacted:false, distance 73.76), kill_enemies nearest (killed 1), dismiss_levelup and a final state all returned results with assisted true; a 3-number teleport, an out-of-map teleport, force, and level were refused with the expected errors. Queue folders were empty afterwards and Vita3K was quit.

Gotcha found: a copied portable profile keeps an absolute pref-path in config.yml pointing at the source profile, so the copy installs into itself but launches from the original and fails with 'No installed app matches'. Fix the path in the copy (the source profile was untouched). Not yet documented outside this note.

Committed: vita_mcp 7943acc (feat(harness)), megabonk_mods e54892a (docs pin in docs/vita-runtime.md; docs/development.md holds no Vita content so it needed no change). task check in megabonk_mods: 3438 passed, 1 skipped, 1 xfailed, lint clean. git diff d9ff85f..HEAD over src/megabonk_harness and scripts/run.py is empty.

Correction: the pref-path gotcha is documented in vita_mcp docs/harness.md and megabonk_mods docs/vita-runtime.md, and the implementation note above that says uncommitted refers to the state before commit 7943acc.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added eight harness tools to the vita MCP server (vita_mcp 7943acc): state, teleport, invulnerable, spawns, kill_enemies, interact, dismiss_levelup and load, with the PC tool names. They drive the preview's file command queue through a new harness module and run only against a dedicated profile: a real directory named portable, the patched Vita3K beside it, and a user-created .vita-mcp-harness marker. Any other profile is refused before a file is written, and tools touch only their own queue files, never the progress save. Arguments are validated before sending and PC-only ones (force, level, map, unseeded, a 3-number position) are refused with the Vita equivalent named. Output is {command, ok, result, assisted}: assisted is always true for mutating tools whatever the game reports, and for state it is the game's own flag (null if absent). Evidence: 56 new tests (written first, failing on the missing module) cover encoding, the 512-byte limit, tmp-then-rename, timeouts, ok:false, malformed results, name collisions, unknown variant, missing harness folder and profile refusal; vita_mcp task test passes 150 (94 existing unchanged) and task lint passes. A real run of a COMBAT_HARNESS offline build in a scratch copy of the patched profile returned results for every tool and left the queue folders empty. megabonk_mods docs/vita-runtime.md pins vita_mcp 7943acc and documents the tools, profile rule, pref-path gotcha for copied profiles and the assisted marker; task check passes and the PC MCP and run.py are unchanged. For the route-playing work, only state is usable in a played route. vita_mcp main was fast-forwarded to include control.py from a local unpushed branch; neither repository was pushed.
<!-- SECTION:FINAL_SUMMARY:END -->
