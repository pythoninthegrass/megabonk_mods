---
id: TASK-089
title: Wire the silver command into run.py, the MCP server and the console
status: To Do
assignee: []
created_date: '2026-12-15T00:30:49Z'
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
- [ ] #1 run.py silver prints the balance and run.py silver --amount N (or a positional amount, matching how sibling commands take values) sets it; a negative or non-integer amount is rejected before anything is sent
- [ ] #2 An MCP tool silver(amount?) returns {before, after} and rejects a bad amount as a tool error
- [ ] #3 A console verb reads or sets the balance through the same command, gated like the other dev verbs
- [ ] #4 Tests for the payload builder, argument validation, the MCP tool and the console verb are written first and run red
- [ ] #5 Verified in the running game: the read matches the on-screen balance, and a set shows in the Shop footer counter
- [ ] #6 docs/development.md documents the subcommand, tool and verb, including the before/after result shape
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
