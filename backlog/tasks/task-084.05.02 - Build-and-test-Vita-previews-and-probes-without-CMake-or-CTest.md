---
id: TASK-084.05.02
title: Build and test Vita previews and probes without CMake or CTest
status: Done
assignee: []
created_date: '2026-12-16T03:41:34Z'
updated_date: '2026-12-16T04:00:27Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
parent_task_id: TASK-084.05
type: chore
ordinal: 381000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Use the repository Taskfile workflow end to end for Vita development so contributors can build and run the existing targets without installing CMake or CTest. Preserve the user-supplied-art model and existing artifact paths.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Vita Taskfile targets build the supported desktop previews, timing profiles and Vita VPK variants without CMake or CTest.
- [x] #2 The desktop Taskfile targets run the same fixtures, including the Forest and offline sprite fixture, and propagate a fixture failure.
- [x] #3 VPK titles, versions and packaged files match the existing variants; game-derived assets remain outside the packages.
- [x] #4 Vita developer docs use the replacement build and test commands.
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
1. Verify the sprite handoff and capture the existing desktop test and VPK baseline.
2. Run the existing Taskfile entry points with CMake and CTest blocked to demonstrate the dependency.
3. Replace the in-repo Vita build definitions with Taskfile recipes backed by direct desktop/Vita compiler and SDK commands; retain the runtime pin, profile switches, font hashes, fixture coverage, and artifact paths.
4. Verify the full build matrix and package metadata with CMake and CTest blocked, update Vita docs, and run repository checks.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified the handoff: the staged manifest contains 11 resolved files and seven explicit fallbacks; the renderer still selects only character.fox. The sprite mapping and played Vita3K acceptance criteria remain open in their own tasks.

The CMake baseline passed all five combat desktop cases, but standalone Vita combat failed to compile because sprite logging used a runtime-only header. Restored runtime-free logging for that variant and kept the runtime logging path for emulator-enabled builds.

The desktop task failed with CMake blocked before migration. The replacement runs the original five combat desktop cases plus the two Orbit checks with CMake and CTest blocked, and an injected failure in the sprite fixture returned a nonzero Task exit. All 33 Vita pytest cases and task lint pass. The full task check has the same six KF1 failures as the handoff because the local KF-MountainPass.t3d export is absent.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Vita Taskfile now builds desktop previews and ARM packages directly and runs the original desktop fixtures. Removed the in-repository CMake build files and preserved public task names, runtime pin, artifact paths, title metadata, and package contents. Verified the desktop fixtures, failure propagation, desktop timing profiles, and all nine Vita title variants with CMake and CTest blocked. Each VPK has the same entry set and byte-identical non-executable payloads as the CMake build; no game art is included. All 33 Vita pytest cases and task lint passed. Task check still reports the six known KF1 failures caused by the absent local export; the corresponding Definition of Done item remains unchecked. Implementation commit: 77b54f5.

Follow-up: staged the checksum-matched KF1 export and matching generated fixtures from the main checkout. Task check now reports 3,230 passing Python tests and one remaining KF1 failure: an authored spot is unreachable in the generated geometry. The same test fails at the same spot in the main checkout.

After correcting KF1 placement generation and regenerating the local fixtures, the full task check passed (3,232 Python tests passed, 156 skipped, one expected failure).
<!-- SECTION:FINAL_SUMMARY:END -->
