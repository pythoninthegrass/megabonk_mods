---
id: TASK-080.12.07.09
title: 'Provide sockets, polling and dynamic loading services for the rebuilt runtime'
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: low
ordinal: 400000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Refused in the linked image: sockets `socket`, `bind`, `connect`, `listen`, `accept`, `send`, `recvfrom`, `sendmsg`, `recvmsg`, `shutdown`, `setsockopt`, `getsockopt`, `getsockname`, `getpeername`, `getaddrinfo`, `freeaddrinfo`, `getnameinfo`, `inet_pton`, `inet_ntop`, `getifaddrs`, `freeifaddrs`, `if_nametoindex`, polling `poll`, `select`, and dynamic loading and diagnostics `dlopen`, `dlsym`, `dlerror`, `dlclose`, `dladdr`, `backtrace`, `backtrace_symbols`.

These are the lowest priority: the runtime gate (initialize, enumerate, invoke three pure methods) is not expected to open sockets or load libraries. Before implementing anything, run the bounded gate and record which of these it reaches. Anything the gate does not reach stays a named abort. Sockets need Linux address family, socket type and option numbers translated and `sockaddr` layouts written field by field (Linux `sa_family` is 16-bit with no length byte, Darwin's has `sa_len`); `dlopen` and friends need a decided policy on which libraries a guest may load.

Tests first, iterating by relinking in place.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A census from the bounded runtime gate records which of these imports are reached; unreached ones remain named aborts with that evidence in docs/development.md.
- [ ] #2 Each reached import has a tested compat implementation with Linux constants, struct layouts and errno values.
- [ ] #3 dlopen, dlsym and dlclose have a documented policy for guest libraries and refuse anything outside it by name.
- [ ] #4 task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
