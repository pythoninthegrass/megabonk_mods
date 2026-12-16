---
id: TASK-084.05.01.05
title: Document the user asset install path and verify a visual pass in Vita3K
status: To Do
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-16T04:13:34Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.01.04
references:
  - docs/vita-offline.md
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05.01
priority: medium
type: docs
ordinal: 379000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Make the asset install reproducible for a user and prove the full visual pass. Document in docs/vita-offline.md how to install the assets: which directory to create (the loader path decided in TASK-084.05.01.03), how to copy the art there (Vita3K ux0 share or molecularShell on hardware), which files the manifest expects, and the fallback behavior when files are missing. Then verify in the patched Vita3K isolated profile with normal controller input that a played Forest run renders the sprite pass for the chosen character, enemies and the stage boss; record screenshots locally under .tools/ (never committed). Close out the parent slice acceptance criteria against this evidence.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 docs/vita-offline.md documents the install path, required files, manifest expectations and fallback behavior
- [ ] #2 A Vita3K run with assets installed completes a Forest run showing the sprite pass for character, enemies and boss; screenshots are recorded locally
- [ ] #3 task check matches the recorded baseline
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
Played visual verification handoff from TASK-084.05.01.04: the frozen staged manifest provides Fox/CL4NK and the default, purple, and red ghosts, but has no confirmed `enemy.boss` art. Supply a genuine user-owned stage-boss sprite for `enemy.boss` before attempting the played check. In the isolated Vita3K profile, capture the selected character, a common enemy with its matching art, and the stage boss in normal play; keep screenshots under `.tools/`. Use the same evidence to verify criterion 3 on TASK-084.05.01.04. Synthetic desktop pixels and the graybox boss do not satisfy the played check.

Boss identity follow-up: the first Forest stage boss is Lil Bark (`EEnemy.Ent1`), identified by the live spawn evidence in `docs/level-format.md` and `docs/runtime-map-structure.md` and corroborated by the Il2Cpp enum and local EnemyData export. The reference art contains `Ent1.png`, `Ent2.png`, and `Ent3.png`; inspection shows model texture sheets, not standalone actor sprites. `psd_boss.png` is a skull icon. For played verification, use a user-supplied Lil Bark sprite or render a billboard locally from the correctly textured Ent1 model. Keep derived art outside Git and the VPK.
<!-- SECTION:NOTES:END -->
