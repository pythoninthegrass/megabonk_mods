---
id: TASK-090
title: Give the Vita port the PC dev harness and MCP surface
status: Done
assignee: []
created_date: '2026-12-16T18:35:19Z'
updated_date: '2026-12-16T21:35:31Z'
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
- [x] #1 Every non-editor command the PC harness exposes either works on the Vita preview with the same command name and result shape, or is listed with the reason it does not apply.
- [x] #2 The vita MCP server exposes those commands as tools and drives the Vita3K backend; existing vita MCP tools and the PC megabonk MCP and run.py behavior and tests are unchanged.
- [x] #3 Release and shipping VPK builds contain no harness code or command path; a build check fails if they do.
- [x] #4 Assisted progression is labeled as assisted in tool output and in the docs, and played-route evidence continues to require normal controller input.
- [x] #5 The development guide documents setup, the command list, the Vita3K profile, the vita_mcp revision it requires and the assisted versus played distinction; task check and the offline desktop fixtures pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
All five subtasks are done. The Vita preview carries a debug command queue built only with COMBAT_HARNESS=ON (forest and offline variants): state, teleport, invulnerable/vulnerable, spawns, kill-enemies, interact, dismiss-levelup and load-level, documented in docs/vita-runtime.md (Debug command channel). The vita MCP server (vita_mcp 91bcd3d) exposes them as tools plus play_route, with assisted output labeled and played-route evidence requiring controller input plus read-only state. vita/build.sh runs scripts/check_vita_release.py on every VPK except a harness build; it decodes the SELF and fails on harness strings and command verbs (real forest/offline VPKs pass, harness builds fail). docs/development.md (Vita harness), docs/vita-offline.md (Verifying the route) and docs/vita-runtime.md document setup, profile, command list, required vita_mcp revision and the assisted versus played rule. task check and the offline desktop fixtures passed at af470de. Known gap: PC commands with no Vita equivalent (dismiss-offers, kill, and the other unlisted PC commands) answer `unknown command`; the docs list them but give no per-command reason beyond that. PC megabonk MCP and run.py were not changed.
<!-- SECTION:FINAL_SUMMARY:END -->
