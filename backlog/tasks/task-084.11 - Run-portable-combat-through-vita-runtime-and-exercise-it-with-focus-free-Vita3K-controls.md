---
id: TASK-084.11
title: >-
  Run portable combat through vita-runtime and exercise it with focus-free
  Vita3K controls
status: In Progress
assignee: []
created_date: '2026-12-12 20:19'
updated_date: '2026-12-12 22:16'
labels: []
dependencies: []
parent_task_id: TASK-084
ordinal: 367000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Integrate the existing portable simulation and renderer as a separate Vita target and verify controller and screenshot automation via local emulator IPC.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Build a separate GXM combat VPK using vita-runtime input with host tests
- [x] #2 Implement opt-in local controller, screenshot, pixel readback and quit in diagnostic Vita3K and vita_mcp
- [x] #3 Demonstrate in-emulator movement, state change, rendered output and clean shutdown
<!-- AC:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Isolate work on branches in the combat, server and diagnostic emulator checkouts. Develop controller mapping and a firmware-free GXM view with host tests alongside a private per-process socket, Python MCP client and negative tests. Rebuild, launch and verify inputs and readback; document and record commits locally.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Local commits: combat 402a65e, Vita3K 53ad066, vita_mcp 25b6640. Full check: 2993 passed, 8 failures and 4 errors from existing KF1 fixtures and x86 oracle requirements. Keep open for that gate.

Commit prepared for main: 0642ed9.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Build MBVK00005 using vita-runtime input, GXM and a bundled OFL font. Verify movement, menu transitions, PNG and pixel agreement and SDL shutdown through private macOS IPC. Both host checks, both combat tests and 94 MCP tests passed. Confirmed 96 and 240 live entities at tick 30 in Vita3K; no hardware timing claims.
<!-- SECTION:FINAL_SUMMARY:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
