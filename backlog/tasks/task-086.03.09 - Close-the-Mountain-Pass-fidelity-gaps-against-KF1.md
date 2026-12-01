---
id: TASK-086.03.09
title: 'Keep Mountain Pass shrine, power-up and spawn spots reachable'
status: Done
assignee: []
created_date: '2026-11-28T06:28:00Z'
updated_date: '2026-12-01T00:30:00Z'
labels:
  - level
  - kf1
dependencies:
  - TASK-086.03.02
parent_task_id: TASK-086.03
priority: medium
type: bug
ordinal: 314000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The first shop volume of the compiled Mountain Pass is a sealed room with no exit: KF1 door movers are not in the BSP export, so carved pods are closed shells and the converter still places shrine, power-up and spawn candidates inside them. A player teleported or spawned there cannot leave. Limit those candidates to spots reachable from the player spawn (for example a flood fill over walkable floor), or open the interior doorways. Texture and material fidelity is tracked separately in TASK-086.03.05 (brush textures: Architecture_T roof 557 faces, Architecture_T2 stucco 117, SheetMetal_combiner 7, Engine.BlackTexture 393), TASK-086.03.06 (static mesh material slots, e.g. the gray helicopter), TASK-086.03.07 and TASK-086.03.08.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The converter reports which anchors are unreachable from the player spawn
- [x] #2 Shrine, power-up and spawn candidates are limited to reachable spots, or the interior doorways are opened
- [x] #3 The player can leave every interior in the running game, checked by walking at least the four shop volumes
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
Limit shrine, power-up, chest, spawn and boss candidates to floor the player can reach on foot and stand on, rather than opening the sealed shop doorways, which needs stair and doorway brushes the BSP export does not carry yet.

1. Add geometry.walkable_reach in scripts/level_geometry.py: a flood fill over per-cell stacks of standing levels, with steep faces indexed by the cells their footprint runs through closing a cell edge. Leave walkable_cells, _reachable, playable_cells and perimeter alone, since scripts/conker_colors.py shares them.
2. Filter make_level's anchors through the fill and report every dropped anchor through skipped, which prepare prints as "Skipped <class> <name>: <reason>".
3. Reject a spot the generated heightmap terrain covers, because the pack's terrain mesh, not the BSP, is the surface the player collides with.
4. Verify in the running game with teleport drop probes at every kept and every dropped spot, and record that player locomotion cannot be injected on macOS.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Pose comparison from the accepted capture (2026-11-30), two things that bear on walking these spots. At `trader` the terrain plane cuts the cabin's base at a hard horizontal line, so the ground a player walks on beside the shop cabin is not the dirt path the original has there; the `ShopVolume` sits at (4816, -3464) against that cabin. At `interior` the corridor has no roof and no far end wall, so a walking check will leave that interior through the missing end rather than through a doorway, and the chest prop stands in the middle of a corridor the original has empty. Evidence: docs/kf1-mountain-pass.md#comparing-the-port-at-the-captured-poses records the six poses with coordinates; the frames are `.tools/kf1/oracle/replay-final/shots/Shot000NN.png` (original) and `port/<id>.png` (port), with composites in `pairs/` and enlarged center and upper crops in `crops/`.

Fill constants: 2-unit cells, step 1.925 (the KF1 pawn's 50-unit half-height at the port's scale), drop 5.0, crouch 2.0, level tolerance 0.5, at most 6 levels per column. A move across a shared edge is blocked when a face spanning that edge rises more than a step above the higher floor and starts more than a crouch below the lower one; BSP faces have no thickness, so the low point is what tells a wall rising out of the floor from a step up. Diagonal moves need both orthogonal corridor cells and both corner edges open. Faces gentler than the 45-degree walk slope are floor, steeper ones are potential blockers.

Burial: BURY_TOLERANCE is 1.0 Megabonk unit, measured against terrain_surface for the same heightmap the pack builds its terrain mesh from. ShopVolume1's pod floor is 6.16 in the collision while the terrain over it is 34.62, so the BSP fill alone calls that pod walkable and the player is left embedded 12 units underground.

In-game drop probes: teleport 20 units above the spot, dismiss_offers so a shrine window is not pausing the run, poll state, then subtract 1.925 between the reported body transform and the feet. All 30 kept spots (spawn, boss portal, 8 shrines, 11 power-ups, 9 chests) settle within about two units of the authored floor. The buried power-ups and chest leave the player standing on the terrain 15 to 17 units above where the item would sit. The ShopVolume0 and ShopVolume3 roofs do support the player, which is what makes those two pods a reachability problem rather than a physics one.

AC3 was verified by those probes and camera shots rather than scripted walking: the harness key and mouse verbs inject editor input only, the game's movement is Rewired, and Rewired reads OS-level input, which scripts/run.py menu drive supplies on Linux and nothing does on macOS. Accepted in place of walking on 2026-11-30.

Evidence frames: .tools/evidence/kf1-ShopVolume0-reachable-inside.png and -out.png, and the same pair for ShopVolume1, ShopVolume3 and ShopVolume4.

Residual, documented in docs/kf1-mountain-pass.md under TODO: the KFAmmoPickup spot [169.27, -2.99, -98.51] passes the fill and then falls 21.6 units in game to feet -24.62, so the pack has no collider for the BSP face the converter read as its floor. Same for the sealed ShopVolume0 and ShopVolume3, whose roofs have no stair or doorway brush in the collision.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
`geometry.walkable_reach` flood fills the compiled BSP collision outward from the player spawn over per-cell stacks of standing levels, refusing a cell edge where a steep face spans it, and `make_level` now keeps only the anchors that fill reaches and that the generated terrain does not cover. `prepare` reports every anchor it drops with its reason, which is the reachability report the task asked for.

Verification: 3250 Python tests pass, including 15 written first for the fill (9) and the converter filter (6). `prepare --csg` drops ShopVolume0 and ShopVolume3 as sealed and ShopVolume1 as buried, 13 buried and 6 unreachable zombie volumes, and the buried power-ups and chests along with their no-floor neighbours, keeping 8 shrines, 11 power-ups, 9 chests and one reachable boss portal. In the running game all 30 kept spots settle within about two units of their authored floor under a drop probe, while the rejected ones either stop dead 12 units under the terrain or leave the player standing 15 to 17 units above the item.

Follow-ups, both recorded in docs/kf1-mountain-pass.md under TODO for the ordered BSP subtraction work: the stair and doorway brushes that would make ShopVolume0 and ShopVolume3 walkable, and the missing collider for the BSP face under one power-up spot. AC3 was checked by teleport and drop probes rather than scripted walking, because no harness path on macOS injects Rewired player input.
<!-- SECTION:FINAL_SUMMARY:END -->
