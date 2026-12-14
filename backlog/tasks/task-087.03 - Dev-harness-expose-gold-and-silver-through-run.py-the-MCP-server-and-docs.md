---
id: TASK-087.03
title: 'Dev harness: expose gold and silver through run.py, the MCP server and docs'
status: To Do
assignee: []
created_date: '2026-12-14T22:39:29Z'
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
- [ ] #1 `run.py gold [AMOUNT|max]` reads or sets gold
- [ ] #2 `run.py silver [AMOUNT]` reads or sets silver
- [ ] #3 MCP `gold` and `silver` tools send the same commands
- [ ] #4 Parameter-to-command tests are written first, alongside the existing `item` tests in tests/test_run.py and tests/test_mcp_server.py
- [ ] #5 docs/development.md lists both commands in the harness command table
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
