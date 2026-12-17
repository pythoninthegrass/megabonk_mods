---
id: TASK-080.12.07.10
title: >-
  Close the runtime gate once the rebuilt image initializes and runs the managed
  ladder
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies:
  - TASK-080.12.07.02
  - TASK-080.12.07.03
  - TASK-080.12.07.04
  - TASK-080.12.07.05
  - TASK-080.12.07.06
  - TASK-080.12.07.07
  - TASK-080.12.07.08
  - TASK-080.12.07.09
parent_task_id: TASK-080.12.07
priority: high
ordinal: 401000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Starting point (measured): the link built with `task re:lift-link LIFT_BASELINE=.tools/lift-image-full-v13 LIFT_OUT=<dir> -- --jobs 8` (Ghidra 12.1.4 headless in GHIDRA_HEADLESS) exports all 20 required il2cpp functions, runs the 22 ELF startup hooks at load, returns from `il2cpp_set_data_dir`, opens, maps and closes the shipped metadata, and stops in `il2cpp_init` at the first refused import it reaches (currently `sigaction`). Each sibling task provides one family of the services that import list needs; this task is the integration that proves the result.

Run the bounded gate (`scripts/native_runtime_probe.py` with `--control .tools/native-runtime/linux-control.json`) against the finished link until it passes the whole ladder: `il2cpp_init`, non-null domain, `il2cpp_thread_attach`, assembly enumeration (the Linux control reports 72), `System.Math.Abs(-7)` = 7, `System.String.Concat("mega", "bonk")` = `megabonk`, and the Assembly-CSharp method `InventoryUtility.GetWeaponMaxLevel()` = 40, then `il2cpp_shutdown` with a clean exit. Record the image, ELF and metadata hashes and `proc_translated=0` for the run. Also re-run the reference scenarios against the image with the 53 named-trap bodies linked in and confirm none of them fires (this evidence closes the open part of the lift task's runnable-build criterion).

No Unity window, graphics or mod-loader detour is involved, and nothing from `.tools/` is committed.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A bounded native arm64 host (proc_translated=0) loads the rebuilt runtime and the pinned metadata, initializes a non-null domain, attaches a thread and enumerates the expected assemblies and classes.
- [ ] #2 The managed-method ladder (Math.Abs, String.Concat, InventoryUtility.GetWeaponMaxLevel) returns the Linux reference values, with ELF, metadata and image hashes recorded.
- [ ] #3 il2cpp_shutdown completes and the host exits cleanly with no orphan processes; a missing or mismatched metadata file and a startup failure are diagnosed by the gate.
- [ ] #4 None of the 53 named-trap bodies fires in the reference scenarios run natively against the image.
- [ ] #5 docs/development.md reproduces a clean startup and shutdown with the exact commands; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
