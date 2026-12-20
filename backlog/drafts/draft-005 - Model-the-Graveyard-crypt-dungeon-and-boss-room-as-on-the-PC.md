---
id: DRAFT-005
title: Model the Graveyard crypt dungeon and boss room as on the PC
status: Draft
assignee: []
created_date: '2026-12-20 01:13'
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
The preview opens the Graveyard boss shrine when four coffin keys are held and skips the rest. Measured stock route: the run starts inside a Normal crypt dungeon; leaving it returns to the map; with four CryptKey items the DungeonDoor starts a timed boss-type dungeon; leaving that dungeon enters the GraveyardBossRoom, which spawns GhostKingData. Four BossLamp objects set boss armor to 0.99, 0.95, 0.80, 0.60 and 0.0 for 0 to 4 lit lamps, the shield display shows the unlit count, and lamps go out on their own after a random interval. The room also has lava and pillar cycles and a metal gate that opens after the boss dies. Lamp charge time, the go-out window, lava and pillar timings, the dungeon time limit and the gate delays are not yet read; see the measurement subtask.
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
