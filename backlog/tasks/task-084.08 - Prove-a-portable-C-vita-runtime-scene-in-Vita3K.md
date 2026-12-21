---
id: TASK-084.08
title: Prove a portable C vita-runtime scene in Vita3K
status: Done
assignee: []
created_date: '2026-12-12T10:18:00Z'
updated_date: '2026-12-21T05:32:01Z'
labels: []
dependencies: []
parent_task_id: TASK-084
ordinal: 364000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Isolated original homebrew demo with reproducible host and emulator evidence.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Test a deterministic scene on host and package it with pinned vita-runtime
- [x] #2 Launch the VPK in Vita3K and verify rendered output and progression
- [x] #3 Document reproduction, results and limits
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
Use an isolated worktree and local runtime fork. Inspect upstream examples and available SDK while staging official Vita3K. Write a failing host scene test, implement shared C demo, cross-build and validate VPK. Run in isolated emulator storage, compare guest progress and render evidence, document and check locally.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified the pinned host suite (5/5), red then green marker test, four existing Vita tests, VPK validation (6 entries, no warnings/errors), and two emulator launches. A fresh virtual filesystem matched all five submitted framebuffer samples. Negative control with no guest log failed. Documentation lint passed.

Full task check reached 2993 passes but failed on missing KF1 fixtures and x86-64 oracle execution (Bad CPU type). Keep open for the repository-wide gate. No hardware or stock vitaGL claims.

Local implementation commit d20c8f6 on TASK-084.08. Verification command: bash vita/runtime/verify.sh.

Commit prepared for main: e82aab7.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Build an isolated portable C scene and automate its Vita3K framebuffer check. Use the runtime reference rasterizer with native Vita platform and input services and a double-buffered display bridge. See docs/vita-runtime.md.

Verified on merged main at `9b8a7b29`. Full `task check` passed with zero test exclusions after selecting the pinned .NET 10 runtime and regenerating the local offline catalog with `task vita:offline:content`. The run passed 3,090 .NET tests, 3,582 Python tests, Go tests and lint. The separate Vita suite passed all 72 tests.
<!-- SECTION:FINAL_SUMMARY:END -->
