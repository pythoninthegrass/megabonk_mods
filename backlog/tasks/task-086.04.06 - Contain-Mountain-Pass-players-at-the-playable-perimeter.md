---
id: TASK-086.04.06
title: Contain Mountain Pass players at the playable perimeter
status: To Do
assignee: []
created_date: '2026-12-03T02:16:00Z'
updated_date: '2026-12-03T03:59:00Z'
labels:
  - kf1
  - level
dependencies: []
references:
  - TASK-086.04.02
  - .tools/evidence/kf1-perimeter/walk-contact-sheet.png
  - .tools/evidence/kf1-perimeter/drop-contact-sheet.png
  - .tools/evidence/kf1-bridge-outside-approach.png
documentation:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
priority: medium
type: bug
ordinal: 360000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Mountain Pass perimeter boxes follow the full heightmap. The walkable map ends inward of the boxes, allowing players to move into the dark border on all four sampled sides. The west, east and positive-Z outside drops can also rest on the hidden stock Forest WorldEdgeTop collider. Repro coordinates are world units; mid-run player states report the body pivot.

| Route | Start feet | Outside sample | Screenshot under `.tools/evidence/kf1-perimeter/` |
| --- | --- | --- | --- |
| West | `(-222, -11, 0)` | `(-249.47, -43.62, 6.81)` | `walk-verified-west-held.png`, `drop-west.png` |
| East | `(151, 1, 0)` | `(210.02, -48.81, 14.20)` | `walk-verified-east-held.png`, `drop-east.png` |
| Negative Z | `(0, 1, -220)` | `(0, -30.18, -246.16)` | `walk-verified-negative-z-held.png`, `drop-negative-z.png` |
| Positive Z | `(0, 51, 200)` | `(-17.58, -46.33, 251.67)` | `walk-verified-positive-z.png`, `drop-positive-z.png` |
| Missing wall | `(-111, 38, 250)` | `(-123.91, -22.91, 300.33)` | `walk-verified-missing-wall.png` |
| Former invisible floor | approach `(4, 1, -220)`; drop `(4, -19, -284)` | `(4.77, -26.31, -251.24)` on approach; drop remains airborne and loops | `walk-verified-invisible-floor-held.png`, `drop-invisible-floor.png` |

The former invisible-floor point has no generated floor and is not a standing surface in the updated pack. The nearest perimeter face to the missing-wall repro is at Z=311. Preserve supported interior routes and coordinate the logical boundary with scenery and the original layout. Dark-border recovery, egg and pickup placement are separate.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Walking and hoverboarding outward at all recorded approach coordinates are stopped at the intended playable boundary.
- [ ] #2 Players cannot land on the hidden stock backdrop outside Mountain Pass via those approaches.
- [ ] #3 A regenerated and installed pack is verified in game, including the missing-wall and former invisible-floor coordinates.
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
Bridge-side playtest: the player reached the side of the bridge intended to be inaccessible at body position (101.106, 17.326, 226.056), cell (10, 13). Live PlayerMovement reported grounded=true on MountainPass(Clone). Screenshot: `.tools/evidence/kf1-bridge-outside-approach.png`. The route used to reach the spot was not captured.

Reported reproduction route for the bridge-side gap: start near (96, 58, 201), then jump over the bridge overpass and mountain to reach the grounded position at (101.106, 17.326, 226.056). The start is approximate and the jump was reported during playtesting; the screenshot captures the landing area.
<!-- SECTION:NOTES:END -->
