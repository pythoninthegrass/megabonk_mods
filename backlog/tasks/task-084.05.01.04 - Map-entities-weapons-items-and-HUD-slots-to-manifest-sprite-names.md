---
id: TASK-084.05.01.04
title: Map entities, weapons, items and HUD slots to manifest sprite names
status: Done
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-16T15:42:06Z'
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
modified_files:
  - docs/vita-offline.md
  - vita/build.sh
  - vita/combat/combat.c
  - vita/combat/combat.h
  - vita/combat/desktop.c
  - vita/combat/render.c
  - vita/combat/sprite_fixture.py
  - vita/combat/test_forest_play.c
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
- [x] #1 Every renderable entity kind resolves to a sprite slot when the manifest provides one, and to graybox when it does not
- [x] #2 A desktop fixture asserts the mapping table for each kind, written red first
- [x] #3 In Vita3K, a played run shows the correct sprite for the chosen character, a common enemy and the stage boss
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
1. Add a synthetic manifest pixel fixture to the offline desktop Taskfile entry point and run it against the Fox-only renderer to demonstrate failure.
2. Map actual character and enemy kinds and the existing world/HUD draw sites to the frozen slots. Keep world geometry, billboards, player and HUD in their existing layers and keep geometric/text fallbacks for unavailable art. Use weapon icons in the HUD and keep attack effects separate.
3. Run the requested desktop, VPK, Python and repository checks; document the slot contract and hand off the played Vita3K check if genuine stage-boss art is unavailable.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Red-first: `task vita:offline:desktop` failed before renderer changes with CL4NK expected ABGR `0xfffd0002` and Fox actually rendered as `0xfffe0001`. The separate final arena entrance probe also failed before its portal mapping was wired. Green: all three desktop targets pass, including the legacy raised-cell and held-key fixtures, all 18 mapped slots, and absent, missing, corrupt and fully transparent fallback cases.

`task vita:offline` built MBVK00009 with VitaSDK 2026.08/GCC 15.2.0. The VPK validator reported 8 entries with no errors or warnings; the ZIP contains only the executable, stock packaging resources and font/license, with no user PNGs or manifest. `uv run pytest -n0 tests/test_vita*.py -q`: 33 passed.

Played Vita3K criterion remains unchecked: the frozen manifest lists `enemy.boss` as a fallback and the staged files have no confirmed stage-boss art. TASK-084.05.01.05 carries the played verification once genuine user-supplied art is available.

Final `task check` passed with the staged KF1 fixtures: Python suite 3,232 passed, 156 skipped, 1 xfailed; build, installer tests, and lint completed.

Boss identity follow-up: the first Forest stage boss is Lil Bark (`EEnemy.Ent1`), identified by the live spawn evidence in `docs/level-format.md` and `docs/runtime-map-structure.md` and corroborated by the Il2Cpp enum and local EnemyData export. The reference art contains `Ent1.png`, `Ent2.png`, and `Ent3.png`; inspection shows model texture sheets, not standalone actor sprites. `psd_boss.png` is a skull icon. For played verification, use a user-supplied Lil Bark sprite or render a billboard locally from the correctly textured Ent1 model. Keep derived art outside Git and the VPK.

Played criterion verified on local main ee675e4 in an isolated patched Vita3K profile. The Forest Tier 1 clear showed the model-derived Sir Oofie and Lil Bark billboards and the supplied default ghost sprite in the final swarm. The screenshots and run details are recorded in TASK-084.05.01.05.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Mapped the selected character, enemies, bosses, pickups, projectiles, portals, trees and weapon HUD icons to manifest slots with per-slot graybox or text fallback. The red-first desktop fixtures cover all 18 slots; a normal Vita3K Forest Tier 1 clear also verified Sir Oofie, Lil Bark and default ghost art in play.
<!-- SECTION:FINAL_SUMMARY:END -->
