---
id: TASK-084.05.36.02
title: Draw Desert props and trees in the Vita preview
status: Done
assignee: []
created_date: '2026-12-31T16:25:50Z'
updated_date: '2026-12-31T17:10:24Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.31
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05.36
priority: low
type: enhancement
ordinal: 427000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline Desert has no bushes, cacti or trees. PC captures identify these families and their density for individual runs; confirm seed and stage behavior before claiming placement parity. Use art sourced from the user's own install and keep derived files out of Git and the VPK.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Desert draws locally generated stock prop and tree art where supported, without changing gameplay or collision.
- [x] #2 Missing scenery files preserve a playable graybox preview.
- [x] #3 Patched Vita3K in a scratch profile confirms representative placement and counts actual draws against the measured sprite budget.
- [x] #4 The offline preview documentation describes placement fidelity and remaining PC differences.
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
1. Compare stock Desert clone transforms across available seed/stage captures; match mesh/material identities and scales in the pinned local install. Record which placement details are sampled or approximated.
2. Add failing tests for local art staging, deterministic terrain placement, and conservative visibility culling. Render supported prop models using the existing rasterizer and stage their entries into the optional manifest.
3. Stream the scenery slots only on Desert, generate presentation-only placement, and submit visible props through the existing sorted world billboard queue. Preserve the no-art graybox and keep all generated art local.
4. Capture representative, dense, and missing-art views in a patched Vita3K scratch profile. Count actual billboard submissions and track terrain/water vertices and batches separately; leave hardware unmeasured.
5. Update docs/vita-offline.md, run focused tests, desktop and Vita builds and task check, record evidence, and commit the feature branch for review.

Use the stock StageData family counts and configured scale ranges: StageDesert3 targets 50 trees versus 15 in StageDesert1/2. Keep the coordinate algorithm an explicitly documented approximation.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Two complete clone captures are both StageDesert1 (including the one named desert3), with equal family counts and different positions and variant splits. Archived StageData records identify StageDesert1/2/3 configuration and reveal the Stage 3 tree count difference. The fixed-seed terrain captures cannot prove stock prop transform parity.

Pinned local GameAssembly hash begins 4350a7ae and ends 3d9e. The five stock mesh/texture pairs were identified from prefab references. PC source evidence: .tools/task094/pc-desert*-transforms*.txt and .tools/evidence/task053_stagedata_d2.json plus task053_mapdata_d3.json. All 435 prop names and positions matched the same-run resample; zero exact matches across the two StageDesert1 runs. Three local preview seeds across three stages produced the configured family totals and distinct placements. No PC placement parity is claimed.

Patched Vita3K scratch verification: Tier 1 Stage 1 seed 424242 drew 168 billboards at spawn (8,952 terrain vertices, no visible water) and 268 at the shoreline (10,731 terrain + 1,248 water vertices). Tier 3 Stage 3 seed 1074874845 peaked at 187 in eight camera samples (8,841 terrain + 3 water vertices). Textured terrain and water share one batch. The densest sampled frame used 3.4% of the 7,829-sprite emulator budget. Scenery CDRAM was 1.25 MiB, separate from the 768 KiB surface atlas. Hardware was not measured.

In a separate scratch profile with manifest entries but missing PNGs, the matched shore drew 0 billboards and 11,208 graybox terrain vertices; normal input moved the player after the harness unfroze the run. One patched-emulator cold launch raised EXC_BAD_ACCESS around the first font draw; the next launch completed. Screenshots, harness results, and placement census are under ignored .tools/desert-scenery/. The shipping VPK listed eight entries, none derived from the PC art.

Focused tests passed (22), as did task vita:offline:desktop, task vita:offline, and task lint. The full check reached 3,491 passing Python tests with the local KF1 fixtures staged, but the unrelated native runtime timeout fixture reported dlopen instead of il2cpp_init under load; retrying in isolation and with fewer workers.

Feature commit: c5af428 (feat(vita): draw Desert scenery from local art). The feature branch is left for review.

The native runtime timeout fixture passed in isolation. The final task check passed with eight pytest workers (3,492 passed, 157 skipped, 1 xfailed), plus the mod/installer checks and repository lint.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Desert streams five locally rendered stock scenery billboards through the existing manifest and world queue, with seeded preview placement, stage-specific density, viewport culling, and a playable missing-art fallback. Patched Vita3K submitted up to 268 world billboards in sampled frames; terrain and water were measured separately. PC coordinate parity and hardware performance remain unverified. Focused tests, desktop/Vita builds, and the full check passed.
<!-- SECTION:FINAL_SUMMARY:END -->
