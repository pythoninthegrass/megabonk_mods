---
id: TASK-084.05.01.01
title: Audit the reference art directory and freeze the asset manifest
status: Done
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-15T21:13:35Z'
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
- [x] #1 An inventory of ~/git/megabonk_data/src/art records every sprite and atlas with dimensions and naming, and states which graybox render slots it can cover
- [x] #2 The manifest format (slot name to file or atlas rect) is decided, recorded as a local-only artifact, and the build-time-extraction versus runtime-decode decision is documented
- [x] #3 Slots the reference art cannot cover are listed explicitly so the graybox fallback is a defined behavior, not an accident
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The pinned export carries no art references at all (zero sprite, icon, art or portrait fields in game_data.json), so the manifest could not be derived from serialized data and is built from exact filename matches against the art directory; the mapping stays unconfirmed against the shipped game, same caveat as the Fox wiki table. Criterion #1's "every sprite and atlas" inventory is recorded as the census in docs/vita-offline.md (682 PNGs; standalone character, weapon, ghost and portal sprites plus 512px atlases with no UV metadata, mixed naming including spaces and PSD-export variants); per-file geometry is recorded for the 11 resolved slots in the frozen manifest rather than all 682 files. Every resolved candidate is 8-bit RGBA and non-interlaced, so the decoder slice needs only an RGBA8 path. Sir Oofie has no standalone file under any spelling of the name and Tony McZoom is the development character; both are explicit fallbacks.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
scripts/build_vita_offline_assets.py freezes .tools/vita-offline/asset_manifest.json as megabonk-vita-asset-manifest/v1: 18 graybox render slots, 11 resolved to exact reference PNGs with width, height, bit depth, color type and interlace, and 7 recorded as graybox fallbacks with per-slot reasons. The write is deterministic and atomic; task vita:offline:assets runs it against the reference art checkout. Tests were written first: 7 pytest cases in tests/test_vita_offline_assets.py cover the resolved/fallback split, presence-only resolution, IHDR geometry, determinism, missing-directory and malformed-PNG rejection, and the real-checkout mapping; all pass. The manifest format, the atlas deferral decision and the census are documented in docs/vita-offline.md.
<!-- SECTION:FINAL_SUMMARY:END -->