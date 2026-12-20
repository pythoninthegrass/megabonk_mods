---
id: TASK-093
title: Model the Graveyard crypt dungeon and boss room as on the PC
status: To Do
assignee: []
created_date: '2026-12-20 01:13'
updated_date: '2026-12-20 01:47'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.05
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
- [ ] #1 Preview Graveyard runs start in a graybox first crypt and leave it to the map, with host fixtures written red first.
- [ ] #2 Four keys open the DungeonDoor into a timed boss dungeon, and leaving it enters the boss room; fewer keys refuse, with positive and negative fixtures.
- [ ] #3 Boss armor follows the measured lamp table, the shield count follows the unlit lamps, and lamps charge and go out on the measured rules or documented estimates.
- [ ] #4 Lava, pillars and the metal gate are modeled or each recorded as a known difference, and a boss kill still saves the Graveyard clear.
- [ ] #5 Each value used is marked measured or estimated in docs/vita-offline.md.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
