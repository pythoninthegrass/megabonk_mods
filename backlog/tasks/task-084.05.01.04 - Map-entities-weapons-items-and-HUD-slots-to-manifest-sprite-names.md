---
id: TASK-084.05.01.04
title: Map entities, weapons, items and HUD slots to manifest sprite names
status: To Do
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-15T20:35:13Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.01.02
  - TASK-084.05.01.03
references:
  - vita/combat/render.c
  - vita/combat/combat.c
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05.01
priority: medium
type: feature
ordinal: 378000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Wire the frozen manifest to the graybox entity kinds so every renderable object draws its sprite when assets are installed. Cover at minimum: the playable characters (Tony McZoom, Sir Oofie, Fox, CL4NK), the normalized enemy pool, stage and final bosses, weapons and projectiles, pickups and items, the terminal portal, and the HUD markers the renderer draws. Any entity whose slot is missing from the manifest or whose file failed to load falls back to its graybox quad. Write the mapping-table fixture first (red), then the resolution logic. Keep the table data-driven from the manifest rather than hardcoding per-entity branches where a lookup suffices.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every renderable entity kind resolves to a sprite slot when the manifest provides one, and to graybox when it does not
- [ ] #2 A desktop fixture asserts the mapping table for each kind, written red first
- [ ] #3 In Vita3K, a played run shows the correct sprite for the chosen character, a common enemy and the stage boss
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->