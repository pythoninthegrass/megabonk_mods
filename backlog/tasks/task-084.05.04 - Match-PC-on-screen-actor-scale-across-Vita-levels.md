---
id: TASK-084.05.04
title: Match PC on-screen actor scale across Vita levels
status: In Progress
assignee: []
created_date: '2026-12-16T15:48:22Z'
updated_date: '2026-12-17 02:13'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.03
documentation:
  - docs/vita-offline.md
  - docs/vita-runtime.md#combat-with-focus-free-emulator-controls
parent_task_id: TASK-084.05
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

2026-12-16 Forest scale implemented (commit 26cf20e). vita/combat/actor_scale.c holds a presentation-only height table (player 1.35, goblin-sized 1.0x, ghost 0.55x vertical, boss 5.8x), used by render.c for offline sprites and for non-boss graybox boxes; the boss box keeps its old size because unclipped boxes are dropped whole at the near plane. test_actor_scale.c (tests/test_vita_actor_scale.py) projects each size through the camera model within 20 percent of the PC numbers; it was red on the old goblin ratio (0.68 vs 1.0) before the table. Desktop offline fixtures and the camera tests pass. task check fails only on 5 test_kf1_lighting tests that need the gitignored .tools/kf1/export/KF-MountainPass.t3d, missing on this box. Vita3K (control-patched copy, harness-assisted loads and teleports, so framing only): Fox sprite about 85 px of 544 (0.156) vs 0.174 PC at follow 12; graybox enemies read player-sized or larger; a placeholder enemy.boss sprite is grounded but its top leaves the frame at the preview's fixed pitch 20 with the player 6.5 units from the shrine. The boss position is not in the harness state, so its distance is unconfirmed. Open: ghost presentation (PC ghosts fly horizontally, length 2 to 2.5x), boss framing at pitch 20, Lil Bark art, and a played (not assisted) route. Desert, Graveyard and the final arena stay blocked; AC #1 to #3 left unchecked. Evidence is in ignored .tools/vita-offline-scale-evidence/.

2026-12-16 Decisions applied: ghost length 2.5x the player (sprite stretched sideways, not drawn in flight orientation) and boss shrunk from 5.8x to 3.75x because a 5.8x boss crops at the preview's fixed pitch 20 at the PC separation (model top y -24; 4.0x left the top at the HUD edge in Vita3K, 3.75x leaves it at y 84). Fixtures now check ghost length and that the boss lies between the golem (3.3) and Lil Bark (5.8) heights with its top 80 px below the frame top; red first on the ghost length (0.36 vs 2.5) and on the 4.0 boss (head 71 < 80). Ghost graybox box depth is capped at its height so the wide box does not reach the near plane; the test_forest_play fixture probe for ghost kinds moved to height 0.2 (front face). task check passes with the KF1 export files (KF-MountainPass.t3d, Terrain_Main.bmp, mesh_coverage.py, t3d_refs.py) copied into ignored .tools/kf1/export/ from the other Mac. The shrunk boss and the wide ghost were not re-captured in Vita3K after the final 3.75 value; the 4.0 boss was captured. Ghosts appear only in the final swarm and were never captured in Vita3K.

2026-12-16 Lil Bark art: Mesh Ent (path id 1900) and Texture2D Ent1 (546) read from sharedassets1.assets with UnityPy, rendered as an orthographic front billboard (face on the -Y side) at 256 px tall into .tools/lilbark/LilBark.png and staged as enemy.boss in the local art manifest; boss sprite aspect set to 0.80 to match. Mesh is 13.8 tall x 11.1 wide, 22 units at rendererScale 1.6, matching the PC overlay estimate. Vita3K recapture (harness-assisted): feet y 230, horn tips y 68 (about 0.30 of the frame) at the PC-style separation, grounded and uncropped; at about 3.5 units it stays below the HUD bar. Evidence in .tools/vita-offline-scale-evidence/lilbark/. Still open: played route, ghost capture, other levels.

2026-12-16 Fox: PC comparison first. Added a dev-only fox name to DevCharacter (ECharacter.Fox 0, test first) and loaded Forest as Fox on the PC build, frozen at run start: 293 px (0.203 of the 1440 px frame) hat tip to boots, about 4.4 PC units, 1.17x Tony; frame .tools/evidence/pc-scale/fox-02.png shows the dark skin and a held staff. The old Vita Fox (Fox.png icon) was 85 px of 544 (0.156) and a different look. Rendered the game's FoxWizard mesh (sharedassets1 path id 1831, 4.4 tall) with Fox_Default (sharedassets0 path id 77) front-on at 256 px into .tools/fox/FoxWizard.png and staged it as character.fox. actor_scale.c now sizes Fox at 1.13x the default player (fixture red on the 1.0 value first). Vita3K (harness-assisted): hat tip y 225, boots y 323, 98 px of 544 (0.180) vs 0.203 PC, about 11 percent under, inside the 20 percent tolerance (PC frame at pitch 0, Vita at 20). Side-by-side in .tools/vita-offline-scale-evidence/fox/pc-vs-vita.png. Differences: default blue skin vs the dark skin in the PC frame, bind pose with arms out, no staff. Other characters unmeasured. task check passes.

2026-12-16 Sprite script committed: scripts/render_vita_sprites.py (task vita:offline:sprites, UnityPy via uv run --with) renders LilBark.png and FoxWizard.png into .tools/vita-offline/sprites/. The earlier ad hoc renders were mirrored (UnityPy negates x on export and the renderer flipped it again); against the PC Fox frame the device is in the viewer-right hand, which the script now matches. Output is the exact mirror of the earlier files, restaged in the local art directory; the Vita3K Lil Bark and Fox frames already recorded were taken with the mirrored sprites and were not retaken (size and framing are unaffected). tests/test_vita_render_sprites.py covers the rasterizer on synthetic meshes and renders both sprites when the game and UnityPy are present.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
