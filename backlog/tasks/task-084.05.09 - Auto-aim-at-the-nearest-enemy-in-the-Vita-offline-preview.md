---
id: TASK-084.05.09
title: Auto aim at the nearest enemy in the Vita offline preview
status: Done
assignee: []
created_date: '2026-12-17 05:35'
updated_date: '2026-12-17 06:31'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.06
parent_task_id: TASK-084.05
priority: medium
ordinal: 396000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Once the right stick is the camera look stick, weapon aim in the Vita offline preview follows the last left-stick move direction. On the PC weapons auto aim and fire, and only the sniper has opt-in manual aim. Add nearest-enemy targeting to the sim for the weapons that read game->aim (Tony's hitscan cone and the sword swing), keeping the dagger's existing targeting. Needs a decision on tie-breaking, range and whether sniper-style manual aim is modeled. Camera pitch and yaw must stay view-only.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Weapons that read game->aim fire at the nearest enemy without player aim input, matching the PC's auto aim, covered by host fixtures written red first.
- [x] #2 Camera input still never changes aim, hitboxes, ranges or spawning.
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Maintainer decisions: auto aim picks the nearest live enemy by distance within each weapon's own reach, ties to the lowest enemy slot. With no enemy in reach, aim stays the last move direction. Sniper manual aim is not modeled and stays an open item in docs. Applies to the offline preview build only; Forest-only, Tony and benchmark builds keep right-stick aim.

Implemented: aim_at_nearest in combat.c (offline build only, skipped for the benchmark) is called by swing_sword and the Tony hit scan. Fixtures in test_offline_sword.c, written red first: sword aims at the nearest enemy over the input aim, ties go to the lowest slot, no enemy in reach keeps the aim, hit scan aims at the nearest enemy within 13. The desktop fixture comparing a run with and without tilt input still passes, so camera input does not change aim. Verified: uv run pytest tests -k vita (63 passed), task vita:offline:desktop, the COMBAT_HARNESS desktop build, task check exit 0.

Vita3K check (patched emulator, isolated profile, dev build, Sir Oofie, controller-socket input, top-down view while holding the left stick left): in the 0:20 frame the sword ring is displaced toward the nearest enemy (right and down) while the move stick points left, and the ring stays on the player when the nearest enemy is out of reach. Qualitative only: aim is not logged, so the ring position is the evidence. Frames: .tools/evidence/camera-pitch/aim-h-sheet.png.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Sir Oofie's sword swing and Tony's hit scan aim at the nearest live enemy within their own reach in the offline preview, the lowest slot on a tie; with no enemy in reach the aim stays the last move direction. Offline build only, benchmark and other builds keep stick aim. Covered by host fixtures written red first, task check, and a qualitative Vita3K check (aim is not logged, so the sword ring position is the evidence). The sniper's manual aim is not modeled.
<!-- SECTION:FINAL_SUMMARY:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
