---
id: TASK-084.05.22
title: Load large sprite sets in the Vita preview without exhausting memory
status: Done
assignee: []
created_date: '2026-12-27T21:22:08Z'
updated_date: '2026-12-29T00:36:31Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
  - .agents/skills/vita-port/SKILL.md
parent_task_id: TASK-084.05
priority: high
type: enhancement
ordinal: 416000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The loader decodes every PNG and holds all of them before uploading, inside an 8 MiB newlib heap, and the manifest is capped at 32 slots. 32 sprites at 256 by 256 RGBA is exactly 8 MiB, while weapons, tomes and items alone need 139 icons. A failed load falls back to graybox with only a log line. This has to be fixed before weapon and item art grows. Hardware measurement is deferred, so memory budgets are checked statically and in Vita3K.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Each sprite is decoded, uploaded and freed before the next one
- [x] #2 Manifest capacity covers the full planned sprite set
- [x] #3 Only the current map's and loadout's sprites stay resident
- [x] #4 A host fixture checks the heap and texture budgets and fails when a set exceeds them
- [x] #5 A patched Vita3K check loads a full-size set with no graybox fallback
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
Offline preview only (COMBAT_OFFLINE); other variants keep the old loader, verified by identical Vita binaries.

1. asset_loader_stream(dir, wanted, upload) decodes, hands over and frees one sprite at a time; table capacity 256.
2. Planned set 230: 21 characters, 30 weapons, 26 tomes, 87 items, 53 enemies, 8 shop, 5 world.
3. render.c keeps a per-slot map mask and resident set keyed on (map, character), swapped outside the drawing scene.
4. sprite_budget.h and a host fixture check the heap and CDRAM budgets.
5. Tests first, then desktop fixtures, offline VPK, task check, patched Vita3K scratch profile with synthetic PNGs, docs/vita-offline.md.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified: forest, combat, combat-runtime and profile Vita binaries are byte-identical before and after. Full 230-slot set at 256x256: heap peak 751,827 of 8,151,040 bytes, textures 60,293,120 of 110,886,912 bytes (host fixture; CDRAM computed from the allocation rule). Patched Vita3K with a 230-entry set showed no graybox fallback on Forest, Desert and Graveyard loadouts.

Open: with 230 extra sprite draws from the first frame on the title screen, this branch crashes patched Vita3K in its Vulkan draw path every time, and the unchanged code does not (same patch and art). Loading before the first frame, synchronous shader compilation and disabling memory mapping did not stop it. Cause unknown. The same draws started after 300 frames render normally, and 230 extra draws during runs survived six map and character changes.

The desktop play fixture fails intermittently on its final defeat hit, on main as well.

No physical Vita check. Stage portals and the final arena were checked in the host fixture only.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The offline preview now decodes, uploads and frees one sprite at a time, holds only the current map's and loadout's art, and accepts 256 manifest entries against a planned 230. A host fixture checks the heap and CDRAM budgets. Other Vita variants build byte-identical binaries.

Verified: new budget, streaming and residency tests; offline VPK; desktop fixtures; task check; patched Vita3K with a 230-entry set and no graybox fallback.

Accepted risk, merged on the owner's decision: patched Vita3K crashes when the first title frames draw 230 extra sprites on this code but not on the previous code. Cause unknown; recorded in docs/vita-offline.md. No physical Vita check.
<!-- SECTION:FINAL_SUMMARY:END -->
