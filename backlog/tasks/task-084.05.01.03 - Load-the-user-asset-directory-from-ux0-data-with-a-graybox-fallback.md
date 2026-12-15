---
id: TASK-084.05.01.03
title: Load the user asset directory from ux0:data with a graybox fallback
status: To Do
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-15T20:35:13Z'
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
- [ ] #1 With the asset directory present at the documented path, the manifest and its referenced sprites load at startup; missing files are logged and skipped without aborting the run
- [ ] #2 With the directory absent, startup is unchanged and the run stays fully playable on graybox
- [ ] #3 The built VPK contents are unchanged (check_vpk passes with the same file list)
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->