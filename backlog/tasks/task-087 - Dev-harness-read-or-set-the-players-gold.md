---
id: TASK-087
title: 'Dev harness: read or set the player''s gold'
status: To Do
assignee: []
created_date: '2026-12-14T03:21:38Z'
labels:
  - harness
  - mcp
dependencies: []
priority: medium
type: feature
ordinal: 373000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The dev harness and MCP server have no way to read or change the player's gold. Route and shop checks against the shipped game (for example, buying upgrades during an instrumented run) need a player with enough money, which today takes a long play session.

The pinned build's PlayerInventory has a `gold` float property, a `goldInt` int property and `ChangeGold(int amount)` (see .tools/il2cpp_dump/dump.cs). Follow the existing `item` command (`harness_command.cs`, `player_items.cs`) as the pattern for a read-or-set player value.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A `gold` harness command reads the live player's gold, and with an amount sets it; `max` sets it to the largest value the HUD and shop accept
- [ ] #2 `run.py gold [AMOUNT|max]` and an MCP `gold` tool expose the command
- [ ] #3 Setting gold with no live player is rejected with a clear error
- [ ] #4 The HUD and the shop show the new amount, and a purchase spends from it, confirmed in the running game
- [ ] #5 docs/development.md lists the command in the harness command table
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
