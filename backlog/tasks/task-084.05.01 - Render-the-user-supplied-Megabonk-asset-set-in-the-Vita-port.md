---
id: TASK-084.05.01
title: Render the user-supplied Megabonk asset set in the Vita port
status: Done
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-16T15:42:06Z'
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
- [x] #1 With an asset directory installed at ux0:data, characters, enemies, bosses, weapons, pickups and the portal render their supplied sprites; with the directory absent the port runs unchanged on graybox geometry.
- [x] #2 The asset manifest format, the install path and the fallback rules are documented in docs/vita-offline.md, and the VPK still ships no game-derived art (check_vpk unchanged).
- [x] #3 A Vita3K run with assets installed shows the sprite pass for at least one character, one enemy and one boss, with screenshots recorded locally.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The offline desktop manifest fixture exercises all 18 mapped slots with supplied PNGs, including pickups and portals, and verifies per-slot fallback. The real-art Vita3K Forest Tier 1 run independently showed Sir Oofie, Lil Bark and default ghosts; a separate boot of the same package without art verified graybox. The install guide documents the manifest and target paths. The VPK validator and archive inspection confirmed no game-derived art or manifest. See TASK-084.05.01.05 for screenshots and check logs. Full-port and hardware criteria remain open.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Verified the optional local-art presentation on the desktop and in a played Vita3K Forest Tier 1 clear. Documented install and fallback, and confirmed MBVK00009 ships without user art. This closes the presentation slice.
<!-- SECTION:FINAL_SUMMARY:END -->
