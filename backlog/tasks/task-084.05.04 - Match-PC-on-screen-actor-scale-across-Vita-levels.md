---
id: TASK-084.05.04
title: Match PC on-screen actor scale across Vita levels
status: In Progress
assignee: []
created_date: '2026-12-16T15:48:22Z'
updated_date: '2026-12-17 01:03'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.03
documentation:
  - docs/vita-offline.md
  - docs/vita-runtime.md#combat-with-focus-free-emulator-controls
parent_task_id: TASK-084.05
type: feature
ordinal: 384000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview draws user art at graybox actor sizes, so actors can appear much smaller than in the shipped PC game. Use the matched third-person camera and pinned PC reference to calibrate visible actor sizes across Forest, Desert, Graveyard, and the final level. The final level is reached only through Tier 3 routes on maps with three tiers. Forest is available for early validation, and the task stays open until all levels are verified. Keep visual calibration independent of movement, hitboxes, combat ranges and spawning; keep reference art and evidence in ignored .tools/.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Matched-aspect-ratio PC and Vita captures measure visible player height as a fraction of viewport height and compare player-to-enemy and player-to-boss size ratios at documented distances across all four levels.
- [ ] #2 With the matched camera, the player, representative enemies and bosses meet documented PC visual-scale tolerances in normal controller-driven Vita3K play, including Lil Bark in Forest and the boss in the final level.
- [ ] #3 On representative terrain in all four levels, sprites remain grounded and uncropped. The same build still draws graybox actors with the art directory absent.
- [ ] #4 The offline guide documents the comparisons and remaining visual differences; the offline desktop fixtures and task check pass.
<!-- AC:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Measure the PC reference on the offline Wine build on this Mac: matched 960x544 captures of the player, representative enemies and Lil Bark at documented distances; record visible height as a fraction of viewport height and the player-to-enemy and player-to-boss ratios. Evidence stays in ignored .tools/; numbers go in docs/vita-offline.md.
2. Write red C fixtures beside test_camera.c pinning projected actor height as a fraction of viewport height within a documented tolerance for player, ghost, normal enemy and boss. Keep them independent of hitboxes, ranges and spawning.
3. Calibrate a presentation-only per-actor sprite height table in vita/combat/render.c. Confirm sprites stay grounded and uncropped on terraced terrain and that graybox still draws with the art directory absent.
4. Verify in patched Vita3K on normal controller input: Forest player, enemies and Lil Bark against the PC ratios; capture evidence.
5. Scope: Forest only for now. Desert, Graveyard and the final-arena boss are not in the preview or not reachable by normal play, so record them as blocked and leave AC #1-#3 unchecked; the task stays open.
6. Update the offline guide, run task vita:offline:desktop and task check, commit with a conventional message and no attribution.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
2026-12-16: The PC reference host is the Apple-silicon Mac with the CrossOver Steam bottle (macOS 27.2.1). The pinned game failed to start (wineserver crash) until Rosetta 2 was reinstalled after the OS upgrade; after that task game:run and the harness work. relaunch printed leftover-Wine-process notices and then the game quit on a stale queued quit; clearing harness/{commands,processing,results,done,rejected} and launching with task game:run, then load levels/example-forest.mblevel.json, editor off, works. Pulled pc-*.png and camera-match notes from the other Mac into .tools/. Existing captures give rough player heights (about 0.22 of viewport height at follow distance 12, about 0.16 at 14.9 with pitch 20, skateboard included). query-objects on SkinnedMeshRenderer/Renderer with --fields bounds --depth 1 returns world-space bounds, so actor heights can be read in world units and projected with the verified camera model instead of measured from pixels. Screen is 2560x1440; no enemy or Lil Bark ratios recorded yet.

2026-12-16 PC Forest size measurements (pinned build, 2560x1440 frames in .tools/evidence/pc-scale/; pixel heights read by eye, approximate). Player (Tony, skateboard included) is about 190-250 px depending on follow distance. Goblins (Enemy1, rendererScale 1.1-1.25): about 0.95-1.1x player height at matched depth (forest-sidebyside-01). Stone Golem (Miniboss_Golem, rendererScale 1.2): about 3.3x player, hunched pose, feet rows 905 vs 915 (forest-golem-01). Lil Bark (EntStage1, rendererScale 1.6) at run clock 4:54, frame forest-lilbark-04 with coordinate overlay: player (252,-38,203), boss (248,-28,186), horizontal separation 17.5; follow distance 15.34 from the documented formula, pitch assumed 0 and yaw aligned, so boss depth about 32.8 vs player 15.3 (ratio 2.14); boss 530 px vs player 195 px gives about 5.8x player height (+-15%). The overlay places the boss origin 10 units above the player's ground level, consistent with an origin at mid-height of a roughly 20-unit-tall model. Renderer and skinned/baked-mesh bounds are padded and unattributed, so they are not used for sizes. EnemyData rendererScale/colliderRadius/overrideHeight were read live (53 rows) and are usable as within-family multipliers. Tools: run.freeze/run.resume and ui.coordinates in the console; harness resume. Only Forest was measured; Desert, Graveyard and the final arena remain open.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
