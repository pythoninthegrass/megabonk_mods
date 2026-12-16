---
id: TASK-084.05.01
title: Render the user-supplied Megabonk asset set in the Vita port
status: To Do
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-15T20:35:13Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
references:
  - ~/git/megabonk_data/src/art
documentation:
  - docs/vita-offline.md
  - .agents/skills/vita-port/SKILL.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 374000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The maintainer chose the user-supplied-asset presentation model: the port keeps its native C graybox geometry but renders the real Megabonk look from PNG art the user copies into the Vita, so the port visually resembles the PC game without shipping game-derived files in the VPK (TASK-084.05 acceptance criterion 3). The reference art lives in the local-only data checkout at ~/git/megabonk_data/src/art (atlas PNGs plus per-character and per-item sprites); it is gitignored and must never be bundled into a VPK. This slice adds a texture path to the graybox renderer, a ux0:data asset loader with graybox fallback, an entity-to-sprite mapping, and user-facing install documentation, verified in patched Vita3K with normal controller input.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 With an asset directory installed at ux0:data, characters, enemies, bosses, weapons, pickups and the portal render their supplied sprites; with the directory absent the port runs unchanged on graybox geometry.
- [ ] #2 The asset manifest format, the install path and the fallback rules are documented in docs/vita-offline.md, and the VPK still ships no game-derived art (check_vpk unchanged).
- [ ] #3 A Vita3K run with assets installed shows the sprite pass for at least one character, one enemy and one boss, with screenshots recorded locally.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->