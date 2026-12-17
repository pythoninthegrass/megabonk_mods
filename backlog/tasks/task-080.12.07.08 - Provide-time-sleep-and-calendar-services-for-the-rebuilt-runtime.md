---
id: TASK-080.12.07.08
title: 'Provide time, sleep and calendar services for the rebuilt runtime'
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: medium
ordinal: 399000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Refused in the linked image: `time`, `gettimeofday`, `clock_getres`, `nanosleep`, `usleep`, `gmtime`, `localtime`, `mktime`, `difftime`, `strftime`. `clock_gettime` and `clock` already exist (guest clock ids mapped onto host clocks by suspend semantics, guest two-int64 timespec written positionally). Guest `struct tm` is 56 bytes with `tm_gmtoff` and `tm_zone` at the end and glibc's field order; time zone data must come from a stated source, not from guessing, and `strftime` formats depend on the C locale only.

Implement them on the established conventions (guest struct layouts written field by field, Linux errno values, `nanosleep` returning the remaining time and `EINTR` as Linux does), and only for what the bounded runtime gate reaches. Tests first, comparing with the host's own results and fixed epoch values.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 time, gettimeofday and clock_getres return values consistent with the host clocks in the guest's layouts.
- [ ] #2 gmtime, localtime, mktime and difftime use the guest struct tm layout, including tm_gmtoff and tm_zone, with fixed-epoch tests across a DST boundary.
- [ ] #3 strftime supports the conversions the runtime uses in the C locale and aborts by name on others.
- [ ] #4 nanosleep and usleep sleep at least the requested time, report remaining time on interruption and return Linux errno values on bad input.
- [ ] #5 docs/development.md states the time zone source and limits; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
