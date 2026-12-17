---
id: TASK-080.12.07.03
title: Provide exception unwinding and non-local jumps for the rebuilt runtime
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: high
ordinal: 394000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The linked image still refuses these imports by name: `_Unwind_RaiseException`, `_Unwind_Resume`, `_Unwind_Resume_or_Rethrow`, `_Unwind_DeleteException`, `_Unwind_GetIPInfo`, `_Unwind_GetLanguageSpecificData`, `_Unwind_GetRegionStart`, `_Unwind_GetTextRelBase`, `_Unwind_GetDataRelBase`, `_Unwind_SetGR`, `_Unwind_SetIP`, plus `_setjmp`, `__sigsetjmp`, `siglongjmp` and `getcontext`, and the transactional-memory helpers `_ITM_*` and `_ZGTt*`. The repository already has an unwinder fixture (see docs/development.md on the lifted unwinder and `tests/test_lift_unwind_exec.py`) and per-export TLS for it; the question is how the full-image link binds these names to it and to host `setjmp`/`longjmp` semantics, given that the guest jump buffer is a glibc `jmp_buf` and guest frames are lifted arm64 code.

Confirm first which of these the runtime gate actually reaches by running the bounded gate (`task re:lift-link` into a scratch output directory, then `scripts/native_runtime_probe.py`), so the work is driven by reached stops. Do not guess an unresolved control transfer: a name nothing reaches stays a named abort.

Add services as compat entries in `scripts/lift_imports.py` or link them to the existing unwinder, tests first.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each reached _Unwind_*, setjmp-family and getcontext import is bound to a tested implementation or stays a named abort with a recorded reason.
- [ ] #2 An execution test shows a guest exception thrown and caught across lifted frames in the full-image link, and an uncaught one terminating by name, matching the shipped Linux reference.
- [ ] #3 setjmp and siglongjmp round trips restore guest stack and registers and reject a jump to a dead frame safely.
- [ ] #4 Unreached transactional-memory helpers are listed as intentionally refused.
- [ ] #5 docs/development.md describes the binding and its limits; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
