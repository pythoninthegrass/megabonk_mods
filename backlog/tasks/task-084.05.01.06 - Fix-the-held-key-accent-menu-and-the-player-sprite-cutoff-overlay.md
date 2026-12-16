---
id: TASK-084.05.01.06
title: Fix the held-key accent menu and the player sprite cutoff/overlay
status: To Do
assignee: []
created_date: '2026-12-15T23:37:03Z'
updated_date: '2026-12-15T23:37:03Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.01.03
references:
  - vita/combat/render.c
  - vita/combat/desktop.c
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05.01
priority: high
type: bug
ordinal: 380000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Two issues surfaced while inspecting the native desktop offline preview with the user asset directory loaded via MEGABONK_ASSET_DIR. First, holding a movement key such as WASD raises Apple's international accent/character menu, which interrupts continuous movement; the desktop input path needs to keep the OS long-press accent menu from firing during play (claim the keys or suppress the popup) so held movement is smooth. Second, the loaded player sprite is cropped and the fox billboard is drawn on top of the Sir Oofie graybox player box instead of replacing it, so both are visible at once; when a player texture is loaded the graybox player box must be suppressed and the billboard quad/UV must frame the whole sprite without clipping. Both fixes must keep the no-sprite graybox fallback intact.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Holding a movement key (WASD or arrows) during play no longer raises the macOS accent menu and movement stays continuous while the key is held
- [x] #2 The loaded player sprite renders uncropped and replaces the graybox player box rather than being superimposed on it
- [x] #3 With no sprite loaded the graybox player box still renders unchanged, so the fallback is preserved
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->