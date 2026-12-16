---
id: TASK-090.03
title: Expose the Vita harness commands as tools in the vita MCP server
status: To Do
assignee: []
created_date: '2026-12-16T18:35:31Z'
updated_date: '2026-12-16T18:42:00Z'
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
- [ ] #1 The vita MCP server provides tools for state and every command from the gameplay-commands subtask, using the PC tool names and result shapes where the command applies.
- [ ] #2 The tools work against the dedicated patched Vita3K portable profile, refuse to touch other profiles, and never modify a source save slot; a test verifies the refusal.
- [ ] #3 Tool output marks harness-assisted commands so evidence can distinguish them from played input.
- [ ] #4 Python tests written first in the vita_mcp repository cover command encoding, error handling and profile refusal without launching an emulator; existing vita MCP tests pass unchanged and its lint passes.
- [ ] #5 This repository's docs pin the vita_mcp revision that provides the tools, and the PC megabonk MCP and run.py are unchanged.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
