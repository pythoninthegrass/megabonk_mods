---
id: TASK-090
title: Give the Vita port the PC dev harness and MCP surface
status: To Do
assignee: []
created_date: '2026-12-16T18:35:19Z'
updated_date: '2026-12-16T18:41:55Z'
labels:
  - ps-vita
  - vita-delivery
  - dev-harness
dependencies: []
documentation:
  - docs/development.md
  - docs/vita-runtime.md#combat-with-focus-free-emulator-controls
  - docs/vita-offline.md
priority: medium
ordinal: 385000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Verifying the Vita port by hand-written controller scripts is slow and unreliable: a Tier 3 run needs a surviving Stage 2, and framing captures need specific terrain, so each check takes many failed attempts. The PC build already has a harness and the megabonk MCP server (state, teleport, invulnerable, spawns, kill, interact, level-up and offer dismissal, level load, screenshots, quit and relaunch), and the same verification tasks recur on both platforms. Bring the non-editor features to the Vita port and expose them through the existing vita MCP server (the separate vita_mcp repository, which already drives Vita3K through its control socket), with the in-game harness excluded from release builds. The megabonk MCP and run.py stay PC-only. Editor commands are out of scope. Harness-assisted progression is a framing and regression aid and must be reported as such; it does not replace a played route on normal controller input.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every non-editor command the PC harness exposes either works on the Vita preview with the same command name and result shape, or is listed with the reason it does not apply.
- [ ] #2 The vita MCP server exposes those commands as tools and drives the Vita3K backend; existing vita MCP tools and the PC megabonk MCP and run.py behavior and tests are unchanged.
- [ ] #3 Release and shipping VPK builds contain no harness code or command path; a build check fails if they do.
- [ ] #4 Assisted progression is labeled as assisted in tool output and in the docs, and played-route evidence continues to require normal controller input.
- [ ] #5 The development guide documents setup, the command list, the Vita3K profile, the vita_mcp revision it requires and the assisted versus played distinction; task check and the offline desktop fixtures pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
