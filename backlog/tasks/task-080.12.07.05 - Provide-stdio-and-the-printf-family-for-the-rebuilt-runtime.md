---
id: TASK-080.12.07.05
title: Provide stdio and the printf family for the rebuilt runtime
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: high
ordinal: 396000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Refused in the linked image: variadic and va_list functions `fprintf`, `snprintf`, `sprintf`, `vsnprintf`, `fscanf`, and stdio and raw writes `fopen64`, `fclose`, `fputs`, `fputc`, `fflush`, `fdopen`, `fileno`, `setvbuf`, `write`, `writev`. The SDK binder refuses variadics because a guest x86-64 call passes variadic arguments in registers and on the stack in a layout the host ABI does not read. Guest `FILE*` values from `fopen64`/`fdopen` are opaque to the guest but guest code may also be handed the guest's own `stderr` and `stdout` globals. A `va_list` argument is the x86-64 `__va_list_tag` structure.

Implement a guest-ABI-aware formatter: read arguments from the register file and overflow area for variadic calls and from the guest `va_list` structure, format with the host's `vsnprintf` semantics for the conversions the runtime uses (check with a census of the format strings reachable from the runtime gate before widening), and map `%ld`/`%lld`/`%p`/`%s`/`%f` correctly. Reject conversions it does not model by name.

Tests first with native fixtures, iterating by relinking in place into an existing link output directory.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 fprintf, snprintf, sprintf and vsnprintf format guest variadic and va_list arguments correctly for integer, pointer, string and floating-point conversions, verified against the shipped Linux x86-64 reference output.
- [ ] #2 An unmodeled conversion aborts by name instead of printing wrong data.
- [ ] #3 fopen64, fclose, fputs, fputc, fflush, fdopen, fileno, setvbuf, write and writev work on guest FILE handles and descriptors with Linux errno values, including the guest stdout and stderr.
- [ ] #4 fscanf is implemented for the conversions the runtime uses or justified as a named abort never reached by the runtime gate.
- [ ] #5 docs/development.md describes the variadic bridge and its supported conversions; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
