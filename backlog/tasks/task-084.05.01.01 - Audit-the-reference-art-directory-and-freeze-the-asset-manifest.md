---
id: TASK-084.05.01.01
title: Audit the reference art directory and freeze the asset manifest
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
parent_task_id: TASK-084.05.01
priority: medium
type: task
ordinal: 375000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Inventory the local-only reference art at ~/git/megabonk_data/src/art: every sprite and atlas PNG with its dimensions and naming scheme (the directory mixes standalone character sprites such as Aegis.png with atlas images such as atlas01.png, atlas01_custom.png and atlas02.png). Decide the manifest format that maps each graybox render slot (character, enemy, boss, weapon, projectile, pickup, portal, HUD marker) to a file path or an atlas plus UV rect, and decide whether atlas sub-rects are extracted at build time or decoded at runtime. Freeze the result as a local-only artifact (for example .tools/vita-offline/asset_manifest.json) plus a short note in docs/vita-offline.md. The manifest is the contract the loader and mapping tasks consume; it stays out of the VPK.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 An inventory of ~/git/megabonk_data/src/art records every sprite and atlas with dimensions and naming, and states which graybox render slots it can cover
- [ ] #2 The manifest format (slot name to file or atlas rect) is decided, recorded as a local-only artifact, and the build-time-extraction versus runtime-decode decision is documented
- [ ] #3 Slots the reference art cannot cover are listed explicitly so the graybox fallback is a defined behavior, not an accident
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->