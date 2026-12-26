---
id: TASK-094.01
title: Fight the Forest Stage 3 boss in the Vita Tier 3 final arena
status: Done
assignee: []
created_date: '2026-12-26T22:04:39Z'
updated_date: '2026-12-26T23:13:38Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/development.md
modified_files:
  - vita/combat/combat.c
  - vita/combat/combat.h
  - vita/combat/test_offline_final_boss.c
  - docs/vita-offline.md
parent_task_id: TASK-094
priority: medium
ordinal: 405000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Vita preview's Forest final arena fights a graybox boss with ten times the preview boss HP. In the pinned PC build 21750826 (Windows GameAssembly SHA-256 4350a7ae25ba7aec35677c213fdceabbb638676bb00ab59131d7d9c37b6e3d9e) the last stage of a map has no stage-boss shrine: the final spawner loads the arena without changing the current stage, and FinalFightController.SpawnBoss spawns currentStage.stageTimeline.boss with the StageBoss and FinalBoss flags. The same path serves Forest, so stock Forest Tier 3 is expected to fight the StageForest3 timeline boss. That is a static reading for Forest; only Desert has been confirmed in the running game (see "The Tier 3 last stage" in docs/vita-offline.md). The Desert arena already uses its stage boss's converted base stats. Runtime stat scaling is tracked separately.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The boss stock Forest Tier 3 spawns in the final arena is confirmed in the running PC game, with its HP, damage and speed read from live EnemyData, without writing to a real save
- [x] #2 The Vita Forest final arena fights that boss with stats converted by the documented health and damage conversion, with host fixtures written red first
- [x] #3 The Forest arena flow, rewards and clear-save behavior are unchanged
- [x] #4 A Forest Tier 3 run is checked in Vita3K, with harness-assisted checks labeled and a played-route claim made only when the run ends with assisted false
- [x] #5 docs/vita-offline.md describes the result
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
1. PC confirmation (AC 1), before production edits. An earlier live StageData dump (.tools/evidence/task053_mapdata_d3.json) names EntStage3 (EEnemy Ent3 = 21; HP 10,000, damage 22, speed 3) as the StageForest3 timeline boss; that is not an arena observation. Clone the Wine prefix into .tools/task094/forest3/ (APFS clone), remove the clone's saves, confirm the Steam stub in the clone, repair doorstop paths, hash the real save files before and after. Launch with MEGABONK_DEV=true and MEGABONK_DEV_STAGE_OVERRIDE=true, map 1 stageIndex 2; verify currentStage StageForest3 and BossSpawnerFinal, interact, read the spawned enemy's EnemyData (kind, hp, damage, speed) and live maxHp. Report any repeat of the arena-load crash.
2. Red fixtures in vita/combat: Forest Tier 3 arena boss HP, speed and contact damage, each shown failing on its own against the unchanged code (not only the first assert). Update the graybox 10x expectation in test_offline_final_boss.c. Keep guards that Forest stage 1 and 2 bosses stay graybox.
3. In stage_boss_stats (combat.c) return the Forest Stage 3 stats in the Forest final arena only; reuse pc_hp_in_base_hits and the existing damage conversion. Drop COMBAT_OFFLINE_FINAL_BOSS_SCALE if nothing uses it. No change to arena flow, rewards, clear save, or stage 1/2 bosses.
4. Focused fixtures, pinned task check, shipping and harness offline VPKs.
5. Vita3K with an isolated portable profile: try a played Forest Tier 3 with the automated route (claim only if assisted is false at the end); otherwise a labeled assisted check and the played route recorded as unverified.
6. Update docs/vita-offline.md, record evidence, check only supported criteria, commit locally.

Out of scope: runtime HP scaling (TASK-094.02), boss special attacks, Forest Stage 1/2 boss HP. Expected report: converted HP is 11,000 for Sir Oofie against graybox 88 (stage 1) and 220 (stage 2).
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
PC (assisted, pinned GameAssembly SHA-256 4350a7ae..., throwaway Wine prefix clone with saves removed and the Steam stub): MEGABONK_DEV_STAGE_OVERRIDE gave currentStage StageForest3, a BossSpawnerFinal(Clone) and no BossSpawner(Clone). Interacting spawned EntStage3 (EEnemy 21, 'Bark Vader'): EnemyData hp 10000, damage 22, speed 3; flags 36; live maxHp 5,840,881 (runtime scaling, TASK-094.02). The arena load succeeded on the first try (no repeat of the Desert crash). Real save files (plain-Wine prefix and CrossOver bottle, 14 files) hashed identical before and after. Evidence: .tools/task094/forest3/pc-*.

Red first (.tools/task094/forest3/red.log): each new test run alone against unchanged combat.c. HP (Sir Oofie 11000, and CL4NK 5000 run separately) and speed failed. The contact-damage assertion could not fail there: round(22 x 0.06) = 1 hit, the same as the graybox boss. It was shown live with a temporary damage of 40, which failed it. A guard keeps the Stage 1/2 bosses at 88 and 220 HP for Sir Oofie.

Checks: 55 Vita pytest tests, pinned task check (3,090 C# and 3,582 Python passed, 1 skipped, 1 expected failure), vita:offline:desktop, shipping and harness VPKs (VitaSDK GCC 15.2.0).

Vita3K, isolated portable profile. Played (play_route, assisted false): 18 completed attempts across Sir Oofie, Fox and CL4NK all ended in death, furthest stage index 1; none reached the arena, so a played Forest Tier 3 is unverified (the second batch was cut off by the 10-minute background limit). Assisted (load-level at stage index 2, kills, teleports, invulnerability toggled, pad Square at both interactions): boss 4970/5000 HP for CL4NK, one contact cost 1 hit with invulnerability off, victory exit completed, flags 64 (Forest Tier 3 clear) persisted across relaunch. The default Vita3K profile was unchanged. Hardware not tested.

Balance report: the converted boss takes 1,000 base weapon hits against 8 and 20 for the graybox Stage 1 and 2 bosses (125x and 50x HP), and 12.5x the previous graybox arena boss. Host measurement with the boss held in range, no upgrades: Sir Oofie 1,249 s, CL4NK 416 s, Fox 1,499 s (.tools/task094/forest3/ttk.txt). Stage 1/2 bosses left as they were.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Vita Forest final arena now fights the Forest Stage 3 boss, EntStage3 ("Bark Vader"), confirmed by an assisted load of the pinned PC build: 10,000 HP, 22 damage, speed 3, converted with the existing health and damage rules. Arena flow, rewards and clear save are unchanged. Verified by host fixtures, pinned task check, both VPK builds and an assisted Vita3K run. Unverified: a played Forest Tier 3 (18 attempts died before the arena), hardware, runtime HP scaling and boss attacks. Balance risk: the boss takes 1,000 base weapon hits, about 7 to 25 minutes without upgrades.
<!-- SECTION:FINAL_SUMMARY:END -->
