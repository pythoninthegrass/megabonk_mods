---
id: TASK-080.12.07.07
title: Provide file system and process information services for the rebuilt runtime
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: medium
ordinal: 398000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Refused in the linked image: stat family `__xstat64`, `__lxstat64` (`__fxstat64` exists and writes the 144-byte glibc x86-64 `struct stat`; reuse its writer), directory calls `opendir`, `readdir64`, `rewinddir`, `closedir` (guest `struct dirent64` layout), path calls `mkdir`, `rmdir`, `unlink`, `link`, `symlink`, `readlink`, `chmod`, `fchmod`, `access`, `getcwd`, `fcntl`, `dup2`, `pipe`, `isatty`, `fsync`, `ftruncate64`, `futimens`, `utimes`, `sendfile64`, `ioctl`, `tcgetattr`, `tcsetattr`, `tcflush`, and process information `getpid`, `geteuid`, `getegid`, `getrlimit64`, `getrusage`, `sysconf`, `uname`, `gethostname`, `syscall`, `getrlimit64`.

Follow the conventions already established in docs/development.md "Services reached by il2cpp_init": translate Linux flag and constant values, write guest struct layouts field by field, return Linux errno values through the guest errno cell. `sysconf` and `uname` need Linux constant numbering (`_SC_*`) and the guest `struct utsname` layout; decide what identity `uname` reports and record it. Only implement what the bounded runtime gate reaches; confirm each with the gate rather than from the name list.

Tests first, iterating by relinking in place.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each file system and process-information import the runtime gate reaches has a tested native compat implementation with guest struct layouts and Linux errno values; unreached names stay named aborts.
- [ ] #2 sysconf translates Linux _SC_* numbers and rejects unknown ones with EINVAL; uname reports a documented identity.
- [ ] #3 Directory enumeration returns guest dirent64 records with Linux d_type values.
- [ ] #4 Failure paths (missing path, permission, bad descriptor, name too long) return the Linux errno values.
- [ ] #5 docs/development.md describes the mappings; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
