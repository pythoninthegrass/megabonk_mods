---
id: TASK-080.12.07.02
title: Provide guest signal handling for the rebuilt runtime
status: To Do
assignee: []
created_date: '2026-12-17 02:53'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: high
ordinal: 393000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The bounded runtime gate (`scripts/native_runtime_probe.py`, documented in docs/development.md "Services reached by il2cpp_init") currently stops in `il2cpp_init` at the named abort for `sigaction`. Still refused in the same family: `signal`, `pthread_sigmask`, `sigsuspend`, `pthread_kill`. The signal-set helpers (`sigemptyset`, `sigfillset`, `sigaddset`, `sigdelset`) already exist and act on the guest's 128-byte set with Linux signal numbers.

This is a design decision, not a wrapper. Installing a guest handler needs Linux signal numbers, the Linux `siginfo_t` and `ucontext_t` layouts for SA_SIGINFO handlers, and a guest function called from a host signal handler through the register-file convention already used for `__cxa_finalize` and thread-key destructors. The runtime and its GC use signals for null-reference faults and for suspending threads, so a handler that is recorded but never delivered silently drops that behavior. Decide with the maintainer between (a) a record-only `sigaction` that logs its limitation as a stopgap, and (b) full delivery, then implement the chosen one.

Add each service as a compat entry in `scripts/lift_imports.py` (COMPAT signature table, C registry, wrapper, name-set registration), tests first in `tests/test_lift_imports.py` and `tests/test_lift_imports_exec.py` using the shared `build_service` helper. Iterate by relinking in place into an existing link output directory (about 30 seconds), because `lift_imports.py` is not part of the shard fingerprint.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The signal handling approach (record-only stopgap or full delivery) is decided with the maintainer and recorded in docs/development.md, including what a recorded-but-undelivered handler would drop.
- [ ] #2 sigaction, signal, pthread_sigmask, sigsuspend and pthread_kill each have a tested native arm64 compat implementation, or an explicitly justified named abort that is never reached by the runtime gate.
- [ ] #3 Execution tests cover Linux signal number translation, sigaction struct layout, flags, the previous-handler result and Linux errno values, plus failure paths.
- [ ] #4 If delivery is chosen, a guest handler runs on a host signal with correct siginfo and ucontext fields and returns with a balanced guest stack; an unbalanced handler aborts by name.
- [ ] #5 docs/development.md describes the decisions and limits; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
