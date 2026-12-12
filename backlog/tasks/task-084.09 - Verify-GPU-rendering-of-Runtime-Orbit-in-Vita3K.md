---
id: TASK-084.09
title: Verify GPU rendering of Runtime Orbit in Vita3K
status: In Progress
assignee: []
created_date: '2026-12-12 19:24'
updated_date: '2026-12-12 22:16'
labels: []
dependencies: []
parent_task_id: TASK-084
ordinal: 365000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Extend the local Runtime Orbit probe with an accelerated backend and compare actual rendered samples with the software reference.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Preserve the software reference and exercise the same scene with GPU draws
- [x] #2 Verify five GPU framebuffer samples in Vita3K and document limits
<!-- AC:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Branch from the verified Orbit worktree. Check native vitaGL prerequisites and GXM fallback. Use the existing sample oracle as a red test, share scene geometry, build distinct VPK, verify GPU readback under Vita3K Vulkan, rerun software check and document.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Local commits 1676218 (probe) and 88014a2 (emulator). Five Vulkan frames matched exactly while guest memory stayed black on macOS. Host marker, negative controls, software reference and VPK checks passed. Full task check hit missing KF1 fixtures and x86-64 oracle errors as before.

Commit prepared for main: c6b4fe2.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Add a GXM render path to Runtime Orbit and a reproducible diagnostic Vita3K patch. Verified Vulkan output through a complete sweep on Apple silicon. No physical hardware timing claims.
<!-- SECTION:FINAL_SUMMARY:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
