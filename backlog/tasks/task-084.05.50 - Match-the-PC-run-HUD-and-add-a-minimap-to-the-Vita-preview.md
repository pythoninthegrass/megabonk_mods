---
id: TASK-084.05.50
title: Match the PC run HUD and add a minimap to the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:48Z'
updated_date: '2027-01-02T02:03:54Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.44
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: low
type: feature
ordinal: 14000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The run HUD is a line of debug-style text (HP, XP, level), the clock, a gold and item list and a weapon list, all drawn in `vita/combat/render.c`. There is no minimap, so chests and shrines are hard to find.

**Already known**
- The PC minimap classes are `MinimapUi` (direction letters, scale, a jammed state), `MinimapIcon`, `MinimapArrow` and `MinimapCamera`. The il2cpp dump has their addresses.
- The preview already knows the position of every chest, shrine, pot and the boss shrine, and the Forest tile grid is in `game->forest`.
- The HUD has 64 KiB reserved in the per-frame vertex pool (docs/vita-offline.md).

**Still to establish, from PC screenshots of a Forest Tier 1 run**: what the HUD shows and where, what shows during a boss fight, which objects have minimap icons and when, the minimap's range, and whether it turns with the camera.

**Decided, do not reopen**
- Match the information and placement, drawn with shapes and text in the preview's own style. Do not ship PC textures; an optional sprite slot is fine.
- Text must be readable on the Vita's 960 by 544 screen, even where that needs larger text than the PC.
- The HUD and minimap only read game state.
- Settings screens, a full-screen map and a run-stats page are out of scope.

Establish unknown PC values from the pinned build's native code or a measured PC run, and record the source. If sources disagree or a value cannot be found, stop and ask instead of guessing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 PC reference screenshots are listed with the HUD elements and minimap rules read from them
- [ ] #2 The run HUD shows the PC's health, shield, XP, level, clock, gold, weapons, tomes and items in the matching places
- [ ] #3 The minimap shows the player, the tiles and the same object icons as the PC, and used objects disappear as they do there
- [ ] #4 Host fixtures, written red first, cover the world-to-minimap mapping, its edges and used objects
- [ ] #5 The HUD stays inside its vertex budget with 240 enemies on screen
- [ ] #6 The Forest-only, combat, profile and benchmark builds are unchanged
- [ ] #7 Patched Vita3K screenshots of ordinary play, a boss fight and a full item list show no overlap or clipping
- [ ] #8 docs/vita-offline.md describes the new behavior and lists any remaining difference from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
