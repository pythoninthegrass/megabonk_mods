---
id: TASK-080.12.07.01
title: Generate typed il2cpp API exports in the linked arm64 image
status: In Progress
assignee: []
created_date: '2026-11-23T05:19:00Z'
labels:
  - native-macos
  - arm64
dependencies: []
references:
  - scripts/lift_link.py
  - scripts/lift_abi.py
  - scripts/native_runtime_probe.py
  - scripts/native_bind_probe/host.c
  - TASK-080.12.04
  - TASK-080.12.07
documentation:
  - docs/development.md
parent_task_id: TASK-080.12.07
priority: high
type: enhancement
ordinal: 297000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The linked arm64 dylib exports no typed il2cpp_* functions: the link step passes an empty export list to the adapter generator, so nothing can resolve the runtime API by name. The native runtime gate for the rebuilt shipped image stops before il2cpp_init because all 20 required exports are missing, and the matching macOS Unity player will resolve the whole API the same way. The pinned image's own export table lists 240 il2cpp_* names, so the host's 20 are a fraction of what the player needs. Exports used to reproduce startup so far are scratch adapters, not a production path. Confirmed constraints: prototypes come from the matching Unity editor's il2cpp API header, cross-checked against the image's own export table, and a disagreement between the two must fail the link, not be reconciled silently. The header is a local editor file and is never committed or copied into outputs. TASK-080.12.04 is editing the same link and ABI code at the same time (platform services, startup, weak imports); only one agent should write those files at once, and findings should pass between the two tasks as Backlog comments. Startup ordering (explicit startup entry plus a load-time constructor) is decided under TASK-080.12.04 and is not part of this task.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every il2cpp_* function the pinned image exports has a typed export in the linked arm64 dylib, with its prototype taken from the matching Unity editor's API header and the name set cross-checked against the image's own export table; a name present in only one source fails the link and reports both lists.
- [x] #2 The produced image reports its exported API surface in a machine-readable file (name, signature and source per export), and the runtime integration check fails when a required export is missing from it.
- [x] #3 A prototype the header lacks, or a signature the adapter generator cannot represent, fails closed with a named error; no export is skipped, defaulted or stubbed silently.
- [x] #4 Generated adapters have tests for pointer, integer, boolean and void signatures, and at least one lifted function reached through a generated export returns the Linux reference value natively on arm64.
- [x] #5 The header is read from the local editor install at build time and never copied into the repository or build outputs; developer docs say how to regenerate the exports and which Unity version is required.
- [x] #6 Existing link behavior is unchanged: the import dispositions and counts match the previous link, the dylib still loads in a fresh arm64 process, and the full suite passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Commit bc1e629 on branch TASK-080.12.07.01. New scripts/lift_exports.py parses the editor 2023.2.22f1 API headers; lift_link.py passes the typed exports to the adapter generator and writes link-exports.json; native_runtime_probe.py checks that manifest. Linked from lift-image-full-v13 into .tools/lift-link-typed-exports: 240 of 240 names match the header, 240 il2cpp_* symbols exported, exports-only gate passes all 20 required exports, import dispositions equal the previous link (1462 alias, 76 bind, 15 compat, 203 abort, 53 trap bodies). Five state-free exports return the same values natively on arm64 as the original Linux GameAssembly.so. task check passes (3484 tests). Linking a baseline built by an older Ghidra needs GHIDRA_HEADLESS pointed at that Ghidra, because the shard identity includes its version. The coordination note about TASK-080.12.04 no longer applies: that task is Done.
<!-- SECTION:NOTES:END -->
