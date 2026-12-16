---
id: TASK-090.01
title: Add a debug-only command channel and state reply to the Vita preview
status: To Do
assignee: []
created_date: '2026-12-16T18:35:24Z'
updated_date: '2026-12-16T18:41:56Z'
labels:
  - ps-vita
  - dev-harness
dependencies: []
parent_task_id: TASK-090
ordinal: 386000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview can only be observed through a log line and driven through controller input, so tooling cannot ask it for structured state or send it anything but buttons. A command channel gives the later commands and the MCP backend one place to plug in, mirroring the PC harness queue so the same client code can drive both.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A debug build accepts commands from a host-visible channel the vita MCP server can use with the Vita3K control socket or a shared directory, and returns a result for each command in the PC harness's command and result shapes.
- [ ] #2 A state command returns player position, stage, tier, character, health, shield, enemy count, boss, portal and final-arena flags, and the shrine position as structured data.
- [ ] #3 Malformed, unknown and oversized commands produce an error result and never crash or stall the game loop; parser tests written first cover these cases.
- [ ] #4 The channel is compiled in only by an explicit debug build option; default and shipping builds omit it.
- [ ] #5 Existing read-only runtime log telemetry keeps its fields.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
