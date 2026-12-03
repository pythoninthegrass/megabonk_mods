---
id: TASK-086.04.07
title: Make the Mountain Pass walkable edge match the ground the level draws
status: In Progress
assignee: []
created_date: '2026-12-03T05:57:00Z'
updated_date: '2026-12-03T18:43:00Z'
labels:
  - kf1
  - level
dependencies: []
references:
  - TASK-086.04.06
  - TASK-086.04.04
  - .tools/evidence/kf1-perimeter/
  - .tools/kf1/mesh.json
documentation:
  - docs/kf1-mountain-pass.md
modified_files:
  - scripts/kf1_mountain_pass.py
  - tests/test_kf1_mountain_pass.py
  - docs/kf1-mountain-pass.md
  - .tools/kf1/mesh.json
parent_task_id: TASK-086.04
priority: medium
type: bug
ordinal: 361000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The pack's collision and its drawn ground disagree at the edge. The terrain layer draws a quad only where KF1 marked the cell, and `walkable_terrain_indices` keeps every quad within `BORDER_MARGIN` of a marked one before `drop_unreachable_terrain` removes the cut-off ones, so 8,177 of the 37,572 collision cells it keeps sit under nothing at all against 29,395 drawn cells. The containment fence deliberately follows the collision, so it stands outside that collar and the player is stopped while standing on ground the level never draws: the west approach `(-222, -11, 0)` is a marked quad, the collar below it, cells `(-115, 1)` through `(-120, 2)`, is kept collision with no marked quad, and the run ends at `(-238.40, -39.22, 6.40)` with the border haze beginning a few units past the wall. Nothing looks like a wall there and nothing looks like floor, so the edge reads as a mistake either way. Fencing the drawn mask instead of the collision is not the fix: it stands the wall behind the collar, the player starts outside it, and the escapes TASK-086.04.06 just closed come back. The two halves have to be made to agree instead, by whatever the collision keeps.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 On the installed pack, no cell with collision inside the perimeter fence lacks a drawn terrain quad.
- [ ] #2 Flooding the walking cells from the player spawn reaches the same 47,220 cells it reaches today, so no route the player could walk before is cut off.
- [ ] #3 The perimeter fence stands at the edge of the drawn ground, so a player stopped by it is standing on terrain the level draws.
- [x] #4 A regenerated and installed pack stops every recorded approach at the fence, walking and on the hoverboard, with no run reaching its recorded outside rest and no run reporting the hidden stock `WorldEdgeTop`.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Half of this task is settled: undrawn terrain quads that stood clear of the drawn ground were invisible walls, not walkable collar. At (95, 2, 165) and around the barricade at (100, 2, 172) the block the player hit was terrain collision 16 to 19 units above the drawn surface, from quads `QuadVisibilityBitmap` leaves hidden. `walkable_terrain_indices` kept them because they sit within `BORDER_MARGIN` of a drawn quad, and `drop_unreachable_terrain` kept them because a player standing on the slab top is standing on them. `drop_hidden_walls` in `scripts/kf1_mountain_pass.py` now runs between those two passes and drops an undrawn quad whose face tops out more than `WALL_CLEARANCE` (1.0) above the drawn ground under its centroid, keeping an undrawn quad with nothing drawn beneath it (the border collar and chasm walls) and one within a step of the drawn surface (the collar the player walks out onto). On the installed pack's `--csg` build that is 1,708 quads, collision 233,340 to 223,092 indices, and the ring's boxes go 1,116 to 1,168 with the placements re-run along the new edge. At (95, 165), (95, 167), (100, 166), (106, 168) and (103, 169) the collision top no longer exceeds the drawn top; the chest on the barricade at (100, 2, 172) is reachable again.

What is left here is the collar half, unchanged by that fix: the ring still stands outside ground the terrain never draws, so a player stopped by the wall is standing on invisible floor. The west approach (-222, -11, 0) still ends at (-238.40, -39.22, 6.40) on undrawn collision. AC #1 and #3 stay open for that.

The fix also opened the west chasm at (-286, -34, 87): the ledges the player was trapped on sideways were undrawn collision and are gone, so he now falls past the kill floor instead of resting at y about -34 with the ring at x -305 to -270 barring the outward direction. The drawn shelf at (-288, -38.7, 90) remains, and where the ring should stand on that stretch is the west-retrace task; recovering a player who does get below it is the pit-recovery task.

Probe validity, found the hard way: a whole 14-run sweep read as contained when it measured nothing. Every route reported moved 0.0 with the player standing on MountainPass(Clone), and the two that did move travelled 0.27 units per sample while sinking 0.42 - he was sliding down the slope under gravity, not walking. Cause: OS-level keys reach the frontmost app, and the game window was not frontmost (front=1437:Firefox). kf1-click posts a click wherever the frontmost app is and prints who has focus; the probe never read that line, so focus loss was invisible.

Two rules for these probes. Bring the window front with osascript -e 'tell application "System Events" to set frontmost of (first process whose unix id is <pid>) to true' - NSRunningApplication.activate() does not, macOS refuses the steal and the frontmost stays whatever it was. And gate the measurement on it: read the frontmost pid, hold the key for 1.2 s and confirm the player actually moves before the timed hold starts, then teleport back to the start. A probe that cannot get the game both frontmost and moving writes its record with valid false, so a focus failure cannot be read as containment.

Measured what the pass costs in walking ground, on the pre-fix build kept at .tools/kf1/mesh.BEFORE.json against the installed mesh.json. The flood of standing cells from the authored spawn covers 45,059 cells before and 44,629 after: 441 lost, 11 gained where a removed face had been a wall in a doorway. The lost cells are ground that was only ever reachable by crossing an undrawn slab, and none of the level's 71 authored shrine, power-up or interactable positions is among them. tests/test_kf1_mountain_pass.py now asserts that directly in test_the_installed_authored_spots_stand_on_ground_the_level_draws: every authored spot must read reachable from the spawn over drawn ground alone, with the hat-frog egg's dark-border point (7.61, -21.29, -281.99) asserted not reachable so the flood cannot go vacuous. AC #2's 47,220 figure was counted over collision including the slabs, so the honest reading is this one: no route over drawn ground is cut off, and the ground that is cut off was never visible.

In-game verification on the regenerated and installed pack, 14 runs (7 recorded approaches x walk and hoverboard), every one gated on the focus guard. All 14 valid: the game was frontmost (front 99824:wine on the first attempt) and the held key reached it (inputState.moveHorizontal/moveVertical non-zero during the hold). All 14 contained: no run reported a standable column outside the ring, no run came within 13.5 units of its recorded outside rest, and no run reported the hidden stock WorldEdgeTop; the surfaces contacted are MountainPass(Clone) or none. The two plaza blockers are gone in game: walking +x from the plaza reaches z 278.4 at x 95 and z 280.9 at x 95/100 where the invisible block stopped him before, and the run that ends at (100, 164) now reaches (100, 172) and on to z 255.7 across the barricade top at y 1.925. The four runs that end ungrounded do so inside the chasm against the ring, at (-238.40, -37.25, 2.40) and (14.78, -18.49, -240.40), which is the recovery and west-retrace work, not containment.

Chest reachability measured in game. The level file has no chest near the barricade, so the probe loads a scratch copy with one authored chest at the reported (100, 2, 172). Walking +z from (100, 3, 164) the player reaches (100, 1.925, 169.6), 2.37 units from it, and continues past z 172 to z 255.7: nothing blocks the barricade any more. Teleported to (100, 3, 169.5) the game's own CanInteract accepts it, interact returns {interacted: true, name: Chest(Clone), type: InteractableChest, distance: 2.5, canInteract: true}. Its Interact() call returns false with the prompt "30 gold", and an unrelated chest elsewhere in the level behaves the same way from 3.2 units, so opening is the gold price and not a wall; the harness has no verb for the currency, so the paid open is not covered here.
<!-- SECTION:NOTES:END -->
