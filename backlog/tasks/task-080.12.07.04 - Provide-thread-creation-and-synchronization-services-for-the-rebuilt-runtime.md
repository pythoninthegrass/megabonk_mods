---
id: TASK-080.12.07.04
title: Provide thread creation and synchronization services for the rebuilt runtime
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: high
ordinal: 395000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Still refused in the linked image: `pthread_create`, `pthread_detach`, `pthread_setname_np`, `pthread_once`, `pthread_cond_init`, `pthread_cond_wait`, `pthread_cond_broadcast`, `sched_yield`, `__register_atfork`. Already provided: mutex and attribute-kind services, thread keys, `pthread_self`, `pthread_setcancelstate`, thread stack attributes, and unnamed semaphores (a guest `sem_t` holds a pointer to a host mutex, condition and count).

`pthread_create` needs the guest thread entry function to run on a new host thread through the register-file convention (argument in the RDI slot, scratch guest stack, stack-balance check), with its own initialized guest TLS block (already one per host thread) and a stack size taken from the guest attribute. `pthread_cond_*` need the 48-byte glibc `pthread_cond_t` mapped onto host conditions the way the mutex family maps `pthread_mutex_t`, with glibc return codes and clock handling. `pthread_once` runs a guest routine exactly once.

Add compat entries in `scripts/lift_imports.py`, tests first with concurrency cases (two threads, join, detach, once under contention, spurious wakeups), iterating by relinking in place.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 pthread_create runs a guest entry function on a new host thread with independent guest TLS and thread-key state, and its return value reaches a join or is discarded for a detached thread.
- [ ] #2 An unbalanced guest entry function aborts by name; creation failure returns the Linux errno value.
- [ ] #3 pthread_cond_init, wait and broadcast keep glibc return codes and work with the existing mutex family; pthread_once runs once under contention.
- [ ] #4 pthread_detach, pthread_setname_np, sched_yield and __register_atfork are implemented or justified as named aborts that the runtime gate never reaches.
- [ ] #5 docs/development.md describes the guest/host thread mapping; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
