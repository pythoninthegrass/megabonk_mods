---
id: TASK-084.05.01.05
title: Document the user asset install path and verify a visual pass in Vita3K
status: Done
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-16T15:42:22Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.01.04
references:
  - docs/vita-offline.md
documentation:
  - docs/vita-offline.md
modified_files:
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
- [x] #1 docs/vita-offline.md documents the install path, required files, manifest expectations and fallback behavior
- [x] #2 A Vita3K run with assets installed completes a Forest run showing the sprite pass for character, enemies and boss; screenshots are recorded locally
- [x] #3 task check matches the recorded baseline
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Verify local Lil Bark billboard provenance and stage the audited PNGs plus genuine character and boss overrides in the new worktree.
2. Build and inspect MBVK00009. Install it in a fresh patched Vita3K portable profile, check graybox without the art directory, then play Forest Tier 1 on normal socket controls with art installed. Capture the character, Lil Bark, a matching enemy, and the terminal result.
3. Document staging, installation and fallback. Run the offline desktop fixtures and task check with the recorded baseline inputs. Record evidence, check only supported criteria and commit.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Played visual verification handoff from TASK-084.05.01.04: the frozen staged manifest provides Fox/CL4NK and the default, purple, and red ghosts, but has no confirmed `enemy.boss` art. Supply a genuine user-owned stage-boss sprite for `enemy.boss` before attempting the played check. In the isolated Vita3K profile, capture the selected character, a common enemy with its matching art, and the stage boss in normal play; keep screenshots under `.tools/`. Use the same evidence to verify criterion 3 on TASK-084.05.01.04. Synthetic desktop pixels and the graybox boss do not satisfy the played check.

Boss identity follow-up: the first Forest stage boss is Lil Bark (`EEnemy.Ent1`), identified by the live spawn evidence in `docs/level-format.md` and `docs/runtime-map-structure.md` and corroborated by the Il2Cpp enum and local EnemyData export. The reference art contains `Ent1.png`, `Ent2.png`, and `Ent3.png`; inspection shows model texture sheets, not standalone actor sprites. `psd_boss.png` is a skull icon. For played verification, use a user-supplied Lil Bark sprite or render a billboard locally from the correctly textured Ent1 model. Keep derived art outside Git and the VPK.

Reverified from a fresh worktree at local main ee675e4. Regenerated the audit manifest (11 resolved slots, 7 fallbacks) and matched the 11 staged PNGs byte-for-byte to the local megabonk_data art checkout at 093dac2. Reused the prior local billboards after verifying the staged bytes matched the actual rendered outputs: LilBark.png from sharedassets1.assets Ent mesh 1900, m_ent1 material 254, and its Ent1 albedo texture 546; SirOofie.png from Knight renderer 6848, mesh 1448, m_knight_default material 179, and Knight_Default texture 585. The pictured slots were character.sir_oofie, enemy.boss, enemy.ghost (GhostDefault.png), and weapon.sword. The frozen manifest remains without boss or Sir Oofie art. The stage and installed copies matched and all 13 sprites loaded.

VitaSDK GCC 15.2.0 built MBVK00009. The VPK validator reported 8 entries, no errors or warnings. The archive contains eboot.bin, the SFO and four placeholder LiveArea resources, and the open font/license; no user PNGs, manifest, saves, screenshots or raw content catalog. The installed eboot matched the archive. On patched Vita3K v0.2.1 2-88014a2 (orbit-control), Vulkan, a dedicated portable profile booted this build with the art directory absent and showed the graybox player and text-only Sword HUD. The no-art launch's progress directory was moved aside before the art run. No unlocked save was reused.

Normal controller buttons and sticks through the player-one socket: the first Sir Oofie attempt died before the clear; the second (seed 18203959) summoned and defeated Lil Bark, reached the default ghost final swarm, then ended naturally at FOREST TIER 1 CLEAR with level 8 and 32 defeated. The run-metrics CSV calls the terminal event defeat because Tier 1 records the clear on post-boss death. Regular pre-swarm enemies remained graybox because enemy.normal was absent; the preview shares enemy.boss with the final arena. On relaunch the menu showed Runs 2 / Clears 1 / Best level 8, newest slot progress.1 had flags 0x5, and both checksummed save records and SHA-256 hashes matched across relaunch. No debug jumps, save edits, invulnerability, gameplay tuning or physical hardware.

Evidence in the verification worktree under `.tools/visual/evidence/`: `01-graybox-without-art.png`, `02-sir-oofie-selection.png`, `03-sir-oofie-in-play.png`, `04-lil-bark.png`, `05-default-ghost-swarm.png`, `06-forest-tier-1-clear.png`, and `07-reloaded-clear.png`. Other evidence in `.tools/visual/`: `vpk-build.log`, `offline-desktop.log`, `task-check.log`, `no-art-boot.log`, `art-boot.log`, `controller.log`, `art-relaunch.log`, and `save-before-relaunch.txt` / `save-after-relaunch.txt`.

Copied the existing ignored KF1 export directory and generated Mountain Pass level, as on the latest passing baseline. `task check` matched it exactly: 3,271 passed, 167 skipped, 1 xfailed, plus build, installer, mod tests and lint. `task vita:offline:desktop` passed the lifecycle, sprite and 18-slot manifest fixtures, including fallbacks. No build/check regressions or missing inputs beyond the baseline's optional skipped cases. This slice changes documentation and verification only, so no new logic required a test-first change.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Documented how to stage and install local PNG art for MBVK00009. A fresh isolated Vita3K profile showed Sir Oofie, Lil Bark and default ghosts in a normal Forest Tier 1 clear; the clear persisted after restart. Verified same-build graybox fallback without the art directory, inspected the clean VPK and matched the passing check baseline. Art, saves and screenshots remain under ignored .tools/.
<!-- SECTION:FINAL_SUMMARY:END -->
