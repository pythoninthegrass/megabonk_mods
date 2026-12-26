---
id: TASK-093
title: Model the Graveyard crypt dungeon and boss room as on the PC
status: Done
assignee: []
created_date: '2026-12-20T01:13:00Z'
updated_date: '2026-12-26T20:02:50Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.05
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview opens the Graveyard boss shrine when four coffin keys are held and skips the rest. Measured stock route: the run starts inside a Normal crypt dungeon; leaving it returns to the map; with four CryptKey items the DungeonDoor starts a timed boss-type dungeon; leaving that dungeon enters the GraveyardBossRoom, which spawns GhostKingData. Four BossLamp objects set boss armor to 0.99, 0.95, 0.80, 0.60 and 0.0 for 0 to 4 lit lamps, the shield display shows the unlit count, and lamps go out on their own after a random interval. The room also has lava and pillar cycles and a metal gate that opens after the boss dies.

Values now read from the pinned build (all in docs/vita-offline.md; measured unless marked): boss spawns 3.0 s after the room activates. Lamp charge 3.0 s (progress drains 4x faster when nobody charges), go-out after a random whole 20 to 75 seconds (exclusive upper bound estimated), countdown runs only while no player is in the zone, zone radius 11.25 units (11 from the live collider plus 0.25), lamps on an 84 unit square in a room about 196 by 206. Lava, pillars and rising objects cycle: first rise 30 s after activation, 4.0 s rise staggered 0 / 3.0 / 4.5 s (rising objects, lava, pillars), 13 units up, hold until 25 s after the rise began, lower staggered lava 0 / pillars 2.0 / rising objects 3.5 s (7.5 s to finish), then 30 s idle: a 62.5 s cycle; it stops when the boss dies. Boss death kills all remaining enemies, opens the leave door at once and the metal gate 3.0 s later; bossDeadGracePeriod (10.0) is never read. The boss dungeon time limit is the sum of the placed rooms' traverse times (3 rooms of 11 to 28 each, so 40 to 78 s with distinct rooms) times 1.0, not a shown countdown: when the dungeon timer passes it the game spawns an invincible boss-flagged GhostInvincible (EEnemy 48) near the player; one live dungeon (11 + 15 + 19 = 45 s) produced it about 44 s after a walk inside. Unread: what starts the dungeon timer, the lava's damage, a lamp charge watched live.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Preview Graveyard runs start in a graybox first crypt and leave it to the map, with host fixtures written red first.
- [x] #2 Four keys open the DungeonDoor into a timed boss dungeon, and leaving it enters the boss room; fewer keys refuse, with positive and negative fixtures.
- [x] #3 Boss armor follows the measured lamp table, the shield count follows the unlit lamps, and lamps charge and go out on the measured rules or documented estimates.
- [x] #4 Lava, pillars and the metal gate are modeled or each recorded as a known difference, and a boss kill still saves the Graveyard clear.
- [x] #5 Each value used is marked measured or estimated in docs/vita-offline.md.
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
1. Extend the Graveyard host fixture and observe it fail on the old route, covering crypt exits, the coffin-key gate, trigger/timeout, lamp transitions and armor, lava/gate behavior, and clear persistence.
2. Implement graybox crypt and boss-room states within the offline Combat and Forest tile systems. Preserve the outdoor generation and spawn tables. Use three placed room times, the measured trigger and stateful lava rule from docs/vita-offline.md, and the existing save lifecycle. Keep room layout and hazard presentation graybox and document any omissions.
3. Render the door, crypt exits and trigger, four lamps, shields, arena hazards and victory exit. Extend harness state/interaction for isolated Vita3K evidence, then exercise the route and verify the saved clear after relaunch. Label controller inputs separately from assistance.
4. Run focused fixtures, pinned task check, and the offline VPK build. Update the guide and acceptance evidence, and commit the implementation and task locally.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
AC 1: red.log records the pre-implementation fixture failure. red-baseline-behavior.log also reproduces the early coffin objective against the pre-change sources. The passing host fixture verifies the reachable Normal exit and the objective becoming available outdoors. Vita3K controller-normal-exit.json records the same route with assisted=false.

AC 2: the host fixture rejects 0–3 keys, enters with four, verifies the placed-room sum and hidden trigger, checks the exact overtime boundary and one-shot spawn, and exits into the boss room. Vita3K controller inputs confirmed three-key refusal, four-key entry, timer-marker crossing, a 48 s limit with one overtime Ghost, and the timed exit. Coffin positioning and kills were assisted.

AC 3: the host fixture checks the exact three-second boss delay, charge, fourfold drain, paused countdown, random range, expiry, shield count, armor table and effective weapon damage. Vita3K state and HUD confirmed four shields and staged reductions to zero with assisted lamp positioning.

AC 4: the host fixture checks lava damage escalation/reset, the gate delay, victory exit and a save/load round trip. In Vita3K the assisted boss kill persisted GRAVEYARD_CLEAR before the controller pressed Square to leave. Save slots were checksummed and byte-identical after relaunch with one run, one clear and flags 0x1000. Pillar/rising-prop collision, gate collision, and other fidelity differences are recorded in the guide.

AC 5: docs/vita-offline.md distinguishes measured values, the estimated exclusive 75 s upper bound, and preview-specific layout, hazard and damage representation.

Verification: all 10 focused fixtures passed. Pinned task check passed using .NET SDK 10.0.108 explicitly on PATH. VitaSDK 2026.08/GCC 15.2.0 built and validated the shipping and harness VPKs (MBVK00009). Logs, captures and scratch saves are under ignored .tools/evidence/graveyard-crypt/. Physical Vita and a fully unassisted clear were not tested. Implementation commit: 13d2b46.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Vita offline Graveyard now runs from the Normal crypt through four coffin keys, the timed boss crypt, and the lamp-shielded Ghost King fight. A boss kill stores the clear flag and the leave door completes the run. Host fixtures, pinned checks, VPK builds and an isolated Vita3K run verified the route, including persistence after relaunch. The guide records the graybox differences and estimated lamp bound.
<!-- SECTION:FINAL_SUMMARY:END -->
