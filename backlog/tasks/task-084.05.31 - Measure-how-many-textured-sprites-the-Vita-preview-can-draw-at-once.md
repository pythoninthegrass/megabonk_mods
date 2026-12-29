---
id: TASK-084.05.31
title: Measure how many textured sprites the Vita preview can draw at once
status: Done
assignee: []
created_date: '2026-12-29T06:30:05Z'
updated_date: '2026-12-29T07:49:49Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/vita-runtime.md
parent_task_id: TASK-084.05
priority: medium
type: spike
ordinal: 420000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Adding props, trees, weapon effects and item art to the offline preview needs a draw budget, and none has been measured. The existing 1,000-enemy stress run drew plain boxes under v-sync, so it is not a ceiling and says nothing about textured billboards. The sprite loading work only established that a 230-entry set fits in memory.

It also left an unexplained failure: patched Vita3K crashes in its Vulkan draw path when the first title frames draw about 230 extra sprites, while the same draws later in a session render normally and the code before sprite streaming did not crash. A budget measured without understanding this could mislead.

Use the patched emulator with a scratch profile, never the user's normal profile. Emulator timing is not hardware timing; no console measurement is in scope. Crash dialogs from throwaway builds disrupt the user, so say so before running crash reproductions.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Frame time and draw time are recorded in Vita3K for textured sprites at increasing counts and at small and large on-screen sizes
- [x] #2 The record states whether v-sync was off, and if it could not be disabled, that the results show only where 60 fps is lost
- [x] #3 The first-frames draw crash is reproduced and its cause recorded, or recorded as unresolved with what was ruled out
- [x] #4 docs/vita-offline.md states a working sprite budget, the conditions it was measured under and that hardware is unmeasured
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Approved measurement design.

1. Gate: COMBAT_SPRITE_PROBE=ON, Vita offline variant only, title ID MBVK00010, harness off. Nothing probe-related compiles without it.
2. Workload: extra billboards over the title screen (and one confirmation run over a live Forest scene), drawn through draw_sprite, 8 synthetic 256x256 cutout textures in rotation, on-screen 32x32 and 192x192, fixed grid. Ladder 0,64,128,256,384,512,768,1024,1536,2048,3072,4096,6144,8192,capacity; stop after two counts in a row lose 60 fps.
3. Per frame: interval_us (frame time), draw_us (sprite loop), submit_us, present_us. 0.5 s warm-up, 3 s per step, 3 fresh launches per mode.
4. Modes: v-sync on (lost when >5% of intervals exceed 25 ms) and guest + emulator v-sync off (lost when p95 > 16.67 ms; only valid if the zero-sprite run exceeds 60 fps).
5. Crash: config-file driven variants, time-boxed to 90 minutes and about 15 launches, under lldb, fresh scratch profile under .tools/sprite-probe/.
6. Docs: state the raw largest count that held 60 fps in every v-sync-on repeat per size, with a warning that hardware is unmeasured and the host GPU is far faster.
7. Tests first: C host test for ladder/stop/clamp/placement, pytest for the report and build gate. Compare unpacked eboot.bin of ordinary Vita builds with main.
<!-- SECTION:PLAN:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added a gated sprite probe (COMBAT_SPRITE_PROBE, title MBVK00010) and measured in patched Vita3K. Budget: 7,829 textured sprites per frame, set by the libvita2d vertex pool; 60 fps was not lost below it at 32 or 192 px on the title or a graybox Forest run. V-sync could not be disabled. Hardware is unmeasured.

First-frames crash: reproduced, cause unresolved. It depends on the first frame's draw volume relative to the GXM VDM ring; findings and exclusions are in docs/vita-offline.md. The crash runs did not use lldb, and the emulator was not patched or rebuilt.

Ordinary Vita builds (combat, combat-runtime, forest, offline, profile, profile-stress) have eboot.bin, ELF and param.sfo byte-identical to main. Focused pytest, vita:offline:desktop, vita:offline and task check pass.
<!-- SECTION:FINAL_SUMMARY:END -->
