---
id: TASK-086.04.02
title: Verify the Mountain Pass map edges stop a player on all four sides
status: Done
assignee: []
created_date: '2026-11-28 02:55'
updated_date: '2026-12-03T02:18:00Z'
labels:
  - level
  - kf1
dependencies: []
references:
  - TASK-086.03.30
  - TASK-086.04.04
  - TASK-086.04.05
  - TASK-086.04.06
documentation:
  - docs/kf1-mountain-pass.md
modified_files:
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.04
priority: medium
ordinal: 313000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In the Killing Floor 1 Mountain Pass level, killFloorY is -72 at runtime and about 0.1 percent of the terrain (minimum -137) lies below it, so a fall can land on terrain instead of the kill floor. The stock Forest backdrop (a 960 by 960 mesh at the origin) sits underneath the map and is not part of it. One edge has been tried: a player teleported to [-340, 80, 0], 25 units past the west terrain edge, ended resting at [-317.6, 5.72, 20.5] and was not killed; x was clamped to -317.6, about 2 units beyond the terrain edge, so something solid stopped the lateral drift. Whether that was the perimeter wall (mesh.json carries a perimeter from level_geometry) or the Forest backdrop is not established, and no walking player has been tried. The terrain spans roughly plus or minus 315 units on x and z. Use the megabonk MCP harness (relaunch with the generated level, spawns off, teleport, state) and real movement input; see docs/development.md. The goal is evidence of what stops a player at each edge and a decision on whether a player can leave the intended map.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 For each of the four edges, the result of dropping a player from height beyond the edge is recorded: where it came to rest, and which collider stopped it
- [x] #2 A player walking or hoverboarding into each edge is shown to stay inside the map, or the gap is recorded with the location
- [x] #3 It is established whether any edge lets a player reach the kill floor or an area outside the intended map
- [x] #4 Any gap found is fixed or filed with coordinates and a screenshot, and docs/kf1-mountain-pass.md records the edge behavior
- [x] #5 Evidence screenshots and state readings are saved under .tools/evidence and named in the task notes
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
1. Confirm the runtime uses the installed Mountain Pass pack; relaunch through the development harness, disable spawning, enable invulnerability, and exit editor mode.
2. Capture beyond-edge drops on all four sides and both reported coordinates, with state and screenshots under .tools/evidence. Compare runtime coordinates against collision terrain, perimeter wall and backdrop geometry and check kill-floor outcomes.
3. Drive walking and hoverboarding toward each edge and both repros using gameplay input, recording start/end states and any escape.
4. Identify the missing-wall cause in the generator. Fix a localized gap with a failing test first if warranted, or file confirmed gaps with coordinates and screenshots. Document verified behavior, run task check, and finalize with a conventional commit.

File the confirmed gaps for a boundary that follows the playable terrain. The sampled escapes span all four sides, so a local patch at one coordinate would not close the verified failure. Record collider names through PlayerMovement.groundedObject and keep the authored and runtime kill thresholds distinct.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Installed Windows bundle matches the local build by SHA-256. Runtime reports the kf1 pack loaded and kill floor armed at y=-72. The generator's full-heightmap perimeter has 59 boxes and the nearest box to (-111, 38, 250) starts at Z=311; generated terrain beneath that point is drawn at Y=35.80. Tony McZoom passed the edge on all four approaches via real gameplay input, including both named routes. Board evidence is .tools/evidence/kf1-perimeter/board-verified-{west,east,negative-z,positive-z,invisible-floor,missing-wall}.{json,png}, with matching -held.png screenshots.

Calcium drop samples: west (-318.17, 7.93, 14.24), east (326.36, 5.96, 1.24), and positive Z (-7.13, -44.70, 329.86) rested on WorldEdgeTop. Negative Z first touched WorldEdgeTop at (3.01, -46.36, -312.80), then fell and looped without a final rest; Tony McZoom had settled at (1.79, -41.30, -321.21) in the initial pass. Former invisible-floor drop stayed airborne at (4, *, -284). Missing-wall drop rested on MountainPass(Clone) at (-112.24, 37.37, 250.04). Lowest sampled body Y was -70.45 and the log recorded no kill-floor death. Half-second polling does not rule out brief crossings of -72.

Evidence root: `.tools/evidence/kf1-perimeter/`. Drop evidence: `drop-{west,east,negative-z,positive-z,invisible-floor,missing-wall,outside-skirt}.{json,png}`, `drop-contact-sheet.png`, `pack-geometry.txt`, and `kill-floor-log.txt`. Walking: `walk-verified-{west,east,negative-z,positive-z,invisible-floor,missing-wall}.{json,png}`, corresponding `-held.png` frames, and `walk-contact-sheet.png`. The board input readings in the previously named JSON files were live; the board screenshots have the pause overlay. The clean walking and drop captures show the filed gaps.

Filed all observed perimeter gaps together in TASK-086.04.06. This task changes documentation only; no production logic was added or modified.

`task check` passed: installer checks, 2,949 .NET tests, and 3,343 Python tests (one skip and one expected failure), plus lint. Test-first logic changes were not applicable to this verification and documentation task. Documentation and gap report committed as `ea0c73f`.
<!-- SECTION:NOTES:END -->

## Comments

<!-- COMMENTS:BEGIN -->
created: 2026-12-02T06:49:00Z

---

Manual Mountain Pass playtest: trace the logical playable perimeter with invisible collision that follows the scenery and the KF1/KF2 layout where possible. The wall is missing at (-111, 38, 250); there is an invisible floor at (4, -19, -284). Include both points in the walking, hoverboarding, and drop checks. The egg and recovery behavior are tracked separately.

---
<!-- COMMENTS:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Verified that walking and hoverboarding can leave Mountain Pass on all four sampled sides. The generated perimeter follows the full heightmap well outside the playable edge. The hidden Forest skirt supported three repeated outside drops and briefly caught the fourth. The former invisible-floor repro remained airborne; the missing-wall repro landed on drawn terrain before movement carried the player past the edge. No kill-floor death was observed. Filed the perimeter gaps together with coordinates and screenshots, documented the behavior, and saved the runtime evidence under `.tools/evidence/kf1-perimeter/`.
<!-- SECTION:FINAL_SUMMARY:END -->
