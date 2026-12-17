---
id: TASK-080.12.07
title: Initialize the rebuilt shipped IL2CPP runtime natively on macOS
status: In Progress
assignee: []
created_date: '2026-11-16T19:05:00Z'
updated_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies:
  - TASK-080.12.02
  - TASK-080.12.03
  - TASK-080.12.04
  - TASK-080.12.05
  - TASK-080.12.06
references:
  - scripts/native_bind_probe.py
  - scripts/native_bind_probe/host.c
documentation:
  - docs/development.md
parent_task_id: TASK-080.12
priority: high
ordinal: 274000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The existing native-bind probe proves the official probe-player runtime on macOS and the shipped runtime on Linux separately, not the rebuilt shipped runtime on macOS. This integration gate consumes the calling interface, relocated image, platform services and complete lift from sibling tasks. It must load the shipped metadata rather than substitute the probe project's assemblies. No Unity window, graphics or mod-loader detour is required at this gate.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A bounded native arm64 host loads the rebuilt shipped runtime and matching metadata, initializes a non-null domain, attaches a thread and enumerates the expected game assemblies/classes.
- [ ] #2 The required public il2cpp API surface is callable and identified in the produced image; missing exports fail the integration check.
- [ ] #3 The managed-method ladder returns the shipped reference values, including a game-authored Assembly-CSharp method, with binary/metadata hashes and non-translated process evidence recorded.
- [ ] #4 Missing/mismatched metadata and startup failure are diagnosed without leaving orphan processes; regression tests and docs reproduce a clean startup and shutdown.
<!-- AC:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Extend the existing native-bind host with a strict headless runtime gate; add a separate driver for pinned identities, bounded execution, and failure reports. Test with native synthetic images first.
2. Probe an existing pinned link without rebuilding it. Enforce public API exports, and report link/startup blockers to the platform-services task. Keep diagnostic execution separate from the integration gate.
3. Reuse the managed invocation ladder for a pinned native Linux control and the macOS candidate. Record process architecture, metadata and image hashes, and actual startup/shutdown evidence before closing criteria.

The fresh v13 stock link reproduces the export gate and all diagnostic stops. Next consume the platform layer's agreed startup contract and add production typed public entry points without replacing its service code. Re-run the full gate against a separately pinned link only after those pieces are available.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Native gate and regression tests committed in `9159c26`. Pinned ELF SHA-256 `a86fd434619dafb328ec741b6bc285992ee1f52e69533b2db8f35185c2ed5ba1`; metadata `53ca3fd0c07051c949329c03d377efdf7de556f97024cca82748e93ac8bc480e`. A fresh native Linux x86-64 capture of the same C host reports 72 assemblies and clean shutdown for Abs(-7) = 7, Concat(mega, bonk) = megabonk, and Assembly-CSharp InventoryUtility.GetWeaponMaxLevel() = 40. No Steam, Unity player, or real save profile was used. Local control: `.tools/native-runtime/linux-control.json`.

An earlier relocated-data arm64 link (`.tools/lift-link-data/libgameassembly.dylib`, digest `91949266c5ab5c096cd85cabf27746f0517c33bb07590fd2e00dbd252a2a36bb`) loads eagerly (`proc_translated=0`) but fails all 20 required public IL2CPP exports. Scratch-only adapters diagnose the uninitialized `std::string` at `il2cpp_set_data_dir`, the first `.init_array` constructor's `__cxa_atexit` abort, and a separate `il2cpp_init` call's `setlocale` abort. These are separate comments on the platform-services task, not substitute implementations. The v13 baseline is unchanged and a fresh stock link is building in `.tools/lift-link-runtime-v13`. No acceptance criteria checked.

Fresh stock build from `.tools/lift-image-full-v13`: `.tools/lift-link-runtime-v13/libgameassembly.dylib` SHA-256 `c926649e44e28bba3f8a808685887d78a93426bfef672eeff4287e140f4a7e8a` (link identity `b30e267e197fe9732f0f86e6435e6f7c6b5bb4ac3cbf18bc5c8c816591a4064b`), 259,102 bodies, 53 traps, 218 named-abort imports. Fresh arm64 non-translated subprocess loaded it but reported all 20 public exports missing; report `.tools/native-runtime/v13-exports/report.json`. Scratch-only adapter image SHA-256 `92de43b4958e131c950009689e307b03d754314a89a133cf787529cf7b4d45a9` reproduced SIGSEGV at `il2cpp_set_data_dir` (Mach-O offset `0x1e949a8`, invalid address `0xffffffffffffffe8`) and separate `setlocale` abort. An isolated ELF `DT_INIT` call aborts earlier at `__gmon_start__` because its weak GOT slot is erroneously non-null; the first array constructor still aborts at `__cxa_atexit`. Four distinct findings posted on the platform-services task. No game-derived artifacts were committed.

task check passed (2,941 Python passes, one skipped, one expected failure; 2,869 C# passes; lint passed). The native Linux control and macOS synthetic failure gates pass. All four acceptance criteria remain unchecked: public exports are missing, startup/metadata consumption and clean shutdown are not measured on the rebuilt image, and no macOS managed result exists. Confirm the production export and startup interface with the platform-services work before rebuilding.

Re-measured on the typed-exports link (`.tools/lift-link-typed-exports/libgameassembly.dylib`, SHA-256 `b628eefa6f052e190e4aa26bcd0f7588ad3a9e08c854de60b3dce511c8c3b979`, built from main with the 15 compat services and 203 named aborts). The bounded arm64 runtime ladder (`scripts/native_runtime_probe.py`, `proc_translated=0`, ELF and metadata hashes matching the pinned values) now resolves all 20 required exports and stops in phase `il2cpp_set_data_dir` with SIGSEGV; no later phase is reached. Report: `.tools/native-runtime/ladder-typed/report.json`. Cause is unchanged from the v13 diagnostics: nothing runs the image's `DT_INIT` and 21 `DT_INIT_ARRAY` hooks before the API is called, so the guest `std::string` global is uninitialized. Finding: the link has no production startup entry. `nm`/`otool` show no startup export and no `__mod_init_func`; the only load-time constructor is `lift_data_init` in `lift_bind.py`, and the hooks run only through the diagnostic `lift_startup_probe.py`/`startup.c` driver, which 080.12.04 documents as a diagnostic runner, not automatic initialization. The 'explicit startup entry plus load-time constructor' contract referenced by 080.12.07.01 was not implemented by 080.12.04. No acceptance criteria are checked.

Added the production startup entry here with the maintainer's approval (`scripts/lift_startup.py`, wired into `lift_link.py`; tests in `tests/test_lift_startup.py`; docs 'Startup at load'). Fresh link `.tools/lift-link-startup/libgameassembly.dylib` SHA-256 `9571da3a49e8ce45ef147028a7f71caadabb7d62ecbec3e2a15898eefad4b8b3` (v13 baseline, Ghidra 12.1.4, `lift_startup` exported). Bounded arm64 gate (`proc_translated=0`, pinned ELF and metadata hashes): all 20 exports resolve, the 22 startup hooks run at load, `il2cpp_set_data_dir` now returns, and the host stops in phase `il2cpp_init` with SIGABRT at the named abort `lift_import_refused: setlocale: outside the value-only libc headers` (PLT stub 0x4e2b310 = 81947280). Report `.tools/native-runtime/ladder-startup/report.json`. The gate now reports `lift_startup:` abort lines as `stop`. task check passed (3,490 passed). 203 imports remain named aborts (locale: setlocale/newlocale/gettext; files and mmap; pthread_create, cond, sem; signals; time; sockets). The platform-services task's closing summary assigns families not reached at startup to this task, while the task brief assigns them to platform services; the choice is awaiting the maintainer. No acceptance criteria are checked.

Correction to the note above: the setlocale PLT stub is 81947280 = 0x4e26a90 (the hex written there was wrong). The startup entry is committed as f9fce09 on branch TASK-080.12.07, not yet merged to main.

Platform services driven by `il2cpp_init` (committed on branch TASK-080.12.07 after f9fce09; docs 'Services reached by il2cpp_init'). Wave-by-wave, tests first, each one found by the bounded gate: setlocale, newlocale/freelocale (C locale only), pthread_self, pthread_setcancelstate (Linux state numbers), pthread_attr_init/destroy/getattr_np/attr_getstack (host stack bounds), __errno_location with host-to-glibc errno translation, open64 (Linux flag translation), __fxstat64 (glibc x86-64 struct stat), dup/read/lseek64/close, getpagesize (host page size, 16 KiB), mmap64 (MAP_ANONYMOUS/NORESERVE translated, MAP_FIXED_NOREPLACE refused), clock, sem_init/wait/post/timedwait/getvalue (host mutex and condition, since Darwin has no unnamed semaphores), sigemptyset/fillset/addset/delset. Compat services 15 to 43, named aborts 203 to 175. Relinking in place reuses the shards (about 30 s per wave). Latest link `.tools/lift-link-w1/libgameassembly.dylib` (SHA-256 `54beca33d01a4600f52a8a0cc480f96b887e699864d2cc06653314d4756f4e3c`), gate report `.tools/native-runtime/ladder-lift-link-w1/report.json`: all 20 exports, startup hooks run, `il2cpp_set_data_dir` returns, `il2cpp_init` now stops at the named abort `sigaction`. The metadata file is opened, mapped and closed before that stop. task check passed (3,540 passed). Remaining refused families that need design rather than a wrapper: signal handler delivery (sigaction/signal/pthread_sigmask/sigsuspend/pthread_kill), exceptions (_Unwind_*), setjmp/longjmp, pthread_create with a guest entry point, the variadic printf family, and the _l locale-aware string functions. No acceptance criteria are checked.

Work stopped here at the maintainer's direction. Outstanding work is split into subtasks .02 (signals), .03 (unwinding and non-local jumps), .04 (thread creation and synchronization), .05 (stdio and printf family), .06 (locale-aware text and gettext), .07 (file system and process information), .08 (time and sleep), .09 (sockets, polling, dynamic loading) and .10 (closing integration gate, depends on the others). Branch TASK-080.12.07 (f9fce09 startup entry, 601ea23 compat services) is merged into main locally. No acceptance criteria of this task are checked.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
