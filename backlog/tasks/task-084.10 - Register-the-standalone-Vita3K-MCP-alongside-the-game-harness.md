---
id: TASK-084.10
title: Register the standalone Vita3K MCP alongside the game harness
status: In Progress
assignee: []
created_date: '2026-12-12 19:55'
updated_date: '2026-12-12 22:16'
labels: []
dependencies: []
parent_task_id: TASK-084
ordinal: 366000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Publish the standalone vita_mcp source and verify project-local registration.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Public GitHub main matches published source
- [x] #2 Project configuration can start the published server and discover its tools
<!-- AC:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Check tracked history and publication identity, update stale project status, publish with gh, connect the original checkout, configure both local MCP project files and verify discovery and a read-only call.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Published public standalone main 5736e02, synced original checkout, registered both project configs (local commit 6d76344 on Vita branch). Verified all 10 tools discovered, status and paths called, both MCP connections active. Server tests 92 passed, lint clean. No new application logic. Repository-wide check previously blocked by unrelated fixtures and CPU requirements.

Commit prepared for main: d2b8982.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Publish the standalone Vita3K server and register the project-local uvx commands. Select the supported protocol explicitly for both game servers.
<!-- SECTION:FINAL_SUMMARY:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
