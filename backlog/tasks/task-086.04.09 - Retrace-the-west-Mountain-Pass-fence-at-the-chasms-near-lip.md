---
id: TASK-086.04.09
title: Retrace the west Mountain Pass fence at the chasm's near lip
status: To Do
assignee: []
created_date: '2026-12-03T17:53:00Z'
updated_date: '2026-12-03T18:43:00Z'
labels:
  - kf1
  - level
dependencies: []
references:
  - .tools/kf1/mesh.json
  - scripts/level_geometry.py
  - scripts/kf1_mountain_pass.py
  - .tools/evidence/kf1-perimeter/
  - TASK-086.04.07
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
type: bug
ordinal: 363000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The player reached (-286, -34, 87) sideways on a drawn shelf in the west chasm, at feet y about -34, with nothing returning him: the terrain collision there ran from y -34 to -40, the kill floor arms at y -72 so there was no kill, and the ring's boxes at x -284 to -288 closed the outward direction. Dropping the undrawn slabs above the drawn ground, see TASK-086.04.07, removed most of that hole's walls, so a player who walks there now falls past the kill floor; the drawn shelf at (-288, -38.7, 90) and the neighboring drop are what is left. Retrace that stretch so the walkable shelf above the chasm stays open and explorable, and the ring bars the drop at the chasm's near lip instead of enclosing the player below it.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A player placed at (-286, -34, 87) is no longer trapped: he either walks back to drawn ground or is returned by recovery, verified in game.
- [ ] #2 The ring along the west chasm stands at the near lip, so no player-occupied cell below the lip has an unfenced outward step and no run ends enclosed by the wall.
- [ ] #3 Flooding the walking cells from the player spawn still reaches the same 47,220 cells, so the shelf above the chasm stays walkable.
- [ ] #4 The recorded containment sweep still stops every approach walking and on the hoverboard, with no run reporting the hidden stock WorldEdgeTop.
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
Measured offline on the installed pack's mesh.json and the pre-fix build kept at .tools/kf1/mesh.BEFORE.json.

The trap column is a falling-only place, before and after the hidden-wall pass. In the west pocket (x -292..-274, z 78..96) the 45-degree walking mask holds three cells, (-280, 80), (-280, 82) and (-278, 80), at y -11.0 to -9.7, in both builds; the 90-degree standable mask holds the chasm cells down to y -37.75. So no walk route reaches (-286, 87): a player gets there by falling off the shelf above, which is how the live report reads.

The trap is the ring box, not terrain. The box at center (-286, 426.98, 89), size [8, 1253.97, 2], yaw -90, covers plan footprint x -287..-285, z 85..93 and spans y -200 to 1054; both the reported (-286, -34, 87) and the probe's held position (-285.60, -32.27, 87.60) are inside it. Its footprint straddles the cell boundary at x = -286, so 1 unit of it stands over the cell it fences, and the kept chasm wall (the undrawn triangle (-285.824, -35.72, 86.240) (-288.288, -39.95, 88.704) (-285.824, -33.28, 88.704), which drop_hidden_walls keeps because nothing is drawn under it) hangs over into that cell. A player who falls onto that face is inside the BoxCollider, and a CharacterController already inside a collider moves in no direction: the probe held him at the same coordinates to five decimals for 12 seconds, reporting no contact, no fall to the kill floor at y -72, and no response to held keys.

Proposed fix, to be tested: stand each box on the open-air side of the boundary line instead of straddling it. A cell that the fence's own 90-degree mask excludes has no collision face at all, so a box placed wholly over that cell covers no floor a player can occupy, and it still fills the cell end to end, so nothing passes it. Keep the 1-unit past-each-end padding that lets the ring turn corners. The invariant to assert is then sharp: no fence box covers a cell that has any floor above the kill floor.

Confirmed in game on the installed pack, which is what makes this the live bug rather than a stale report. Dropped at (-286, -30, 87.6) the player settles at (-286.41, -32.805, 87.60) and stays there: PlayerMovement reports grounded false and groundedObject null, and holding a key for 6 s moves him 0.00 units west (key 0), 0.00 east (key 2) and 0.01 north (key 13) while inputState shows the input reaching the game with the window frontmost. Dropped 5 units inland at (-281, -30, 87.6) he free-falls from -38.8 to the catch floor near -70 and is pushed back to -62, so the difference at (-286.4, 87.6) is the ring box, not the drop. His rest height matches the kept chasm wall face whose top is y -33.28, and his column is inside the box at center (-286, 426.98, 89), size [8, 1253.97, 2], yaw -90, which spans y -200 to 1054. So a player who falls into the west chasm comes to rest 1 unit inside the fence's own footprint, and a CharacterController that starts inside a solid collider cannot move at all.

Scope that measurement adds: the boxes reach y -200 because prepare passes bottom=KILL_FLOOR_Y to geometry.perimeter, so wherever the ground on the open-air side is solid rather than a void, the ring encloses space a player can fall into. 623 of the 1,168 boxes cover at least one column that is not walkable but has a surface above the kill floor. Standing each box wholly on the open-air cell, as proposed above, removes that whole class; a shallower bottom would be the alternative, and both change the box centers and sizes that tests/test_kf1_mountain_pass.py and tests/test_conker_colors.py assert, so neither goes in without Lance's call.
<!-- SECTION:NOTES:END -->
