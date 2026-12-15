---
id: TASK-084.05.01.02
title: Add a PNG decoder and textured-quad sprite renderer to the Vita graybox
status: To Do
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-15T20:35:13Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.01.01
references:
  - vita/combat/render.c
  - .agents/skills/vita-port/references/port-types.md
documentation:
  - .agents/skills/vita-port/SKILL.md
parent_task_id: TASK-084.05.01
priority: medium
type: feature
ordinal: 376000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The graybox renderer in vita/combat/render.c draws flat quads only. Add a PNG decode path and a textured-quad upload/draw path that works on both the Vita renderer (vitaGL texture upload) and the desktop CTest fixture path. Choose a decoder available under the VitaSDK toolchain or vendor a permissively licensed one (stb_image is the usual choice); record the choice and its license. Account for Vita texture orientation (flipY) so sprites are not drawn upside down. Write the tests first: a known-PNG decode fixture and a UV/quad orientation check, both under ASan/UBSan. Prototype scope is one user-supplied sprite (for example Aegis.png) on screen, proving the path end to end before the loader and mapping tasks wire real slots.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A PNG decoder test passes on a known-image fixture under ASan/UBSan, and the decoder choice is recorded with its license
- [ ] #2 The renderer draws a textured quad with correct orientation and flip handling, verified by a desktop fixture and by one sprite on screen in Vita3K
- [ ] #3 With no texture loaded, the existing graybox quad renders unchanged
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->