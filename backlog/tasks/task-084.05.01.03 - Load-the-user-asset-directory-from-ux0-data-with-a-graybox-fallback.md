---
id: TASK-084.05.01.03
title: Load the user asset directory from ux0:data with a graybox fallback
status: Done
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-15T22:34:09Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.01.02
references:
  - vita/combat/main.c
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05.01
priority: medium
type: feature
ordinal: 377000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Add the runtime loader for the user-supplied asset directory. Decide and document the exact path (default ux0:data/megabonk/art/), read the frozen manifest from it, and load the referenced PNGs at startup through the decoder from TASK-084.05.01.02. Missing files must be logged and skipped without aborting the run, and a missing or empty directory must fall back entirely to graybox geometry so the port stays playable without any assets installed. The VPK contents must not change: no game-derived art is bundled (check_vpk file list stays identical). This follows the user-supplied-asset model used by closed-source Vita ports (for example the Hollow Knight Vita patch directory), where users copy owned files to ux0:data after install.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 With the asset directory present at the documented path, the manifest and its referenced sprites load at startup; missing files are logged and skipped without aborting the run
- [x] #2 With the directory absent, startup is unchanged and the run stays fully playable on graybox
- [x] #3 The built VPK contents are unchanged (check_vpk passes with the same file list)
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
vita/combat/asset_loader.{h,c} add a pure asset_parse_manifest (a hand-rolled JSON scanner that copies resolved slots and skips fallbacks), asset_decode_file over the stb path, and asset_loader_load/find/free over a static slot table keyed by slot. The directory defaults to ux0:data/megabonk/art and the manifest to asset_manifest.json inside it; each slot file resolves relative to the directory. Two gotchas cost real time: GCC 15 -Wformat-truncation rejects the char[64] to char[64] snprintf copies, so a bounded copy_str helper replaces them; and the pretty-printed frozen manifest puts a space after every colon, which the slot/file value parser must skip or parse_string sees a space where it expects a quote (the compact synthetic fixtures masked this, so a whitespace-after-colon regression case was added). render.c sprite_upload now loads the table and draws the character.fox entry; desktop uses MEGABONK_ASSET_DIR for the manifest or keeps MEGABONK_SPRITE as a single-file prototype, and shutdown releases the table via asset_loader_free. Vita3K evidence is route.t3 assetcheck.py: with the directory absent the log reads asset: no manifest ... staying graybox and sprite: no user asset and the run reaches Combat ready; with the directory present it reads asset: loaded 11 of 11 sprites and sprite: decoded=32x32, and a03-sprite.png shows Fox palette pixels (black 0,0,0; brown 158,72,1) in the player region where a03-nosprite.png shows the green graybox.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The runtime loader reads ux0:data/megabonk/art/asset_manifest.json at startup, decodes every referenced PNG through the stb path into a slot table, logs and skips missing or undecodable files, and returns zero for an absent or empty directory so the renderer stays fully graybox. render.c draws the player billboard from the character.fox entry and falls back to the graybox box when no texture loads. Tests were written first: tests/test_vita_asset_loader.py compiles vita/combat/test_asset_loader.c, which checks slot parsing, fallback skipping, malformed and truncated rejection, and the whitespace-after-colon case. Desktop ctest, the offline pytest fixtures and the Vita VPK build (MBVK00009, 8 entries, 0 errors) are clean; task check shows only the six pre-existing KF1 artifact failures plus the new passing loader fixture, and lint is clean. Vita3K confirms both the graybox fallback with no directory and the 11-of-11 sprite load with the directory present, with the Fox sprite rendered at the player position.
<!-- SECTION:FINAL_SUMMARY:END -->