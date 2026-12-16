---
id: TASK-084.05
title: Port the full offline Megabonk base game to PS Vita
status: In Progress
assignee: []
created_date: '2026-11-18T06:02:00Z'
updated_date: '2026-12-15T06:02:40Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.04
  - TASK-084.03
references:
  - https://github.com/pythoninthegrass/megabonk_data
  - ~/git/megabonk_data
documentation:
  - .agents/skills/vita-port/SKILL.md
  - docs/vita-offline.md
parent_task_id: TASK-084
type: feature
ordinal: 290000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Start only after the PCH-2000 swarm gate explicitly records GO. If it records NO-GO, close this task as Done with all acceptance criteria unchecked and cite the gate. After GO, extend the playable Forest run to the pinned release's complete offline base game, rather than shipping a demo. Steam network services and mod/editor compatibility are not part of the offline port.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 An inventory from the pinned reference accounts for every offline stage/tier, character, enemy and boss, weapon, tome, item, unlock and quest; all are available through the intended progression paths.
- [ ] #2 Offline menus, HUD, audio, controls, map generation, combinations and save/progression behavior are covered by documented checks.
- [ ] #3 The local content build validates supported source inputs and does not require distributing game-derived assets or proprietary runtime modules.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Inventory the v1.0.69 source dump, quest and challenge tables by stable ID; link each to its unlock predicate, ownership gate, stage timeline, or specific encounter. Check serialized references missing from the flat dump against OpenBonk and the pinned Windows player before implementing the affected behavior. Keep the detailed raw join local.
2. Build a test-first local content compiler from the verified snapshot. Reject unsupported or incomplete sources and write a deterministic local-only catalog. Never copy art, binaries, saves, or run output into source control or the VPK.
3. Add offline title/profile isolation and test the starter character, Forest Tier 1 clear, next-tier unlock, CL4NK purchase, and stage 2 portal route. Keep the Forest-only title and benchmark binaries and save paths working; preserve their existing behavior and evidence. Confirm native stage transitions and end-of-tier rules against the shipped game before wiring them.
4. Add Forest/Desert/Graveyard as separate playable progression slices: distinct geometry, stage teleport and carry-over inventory, pools/timelines, boss moves and phases, secrets and challenge modifiers. Cover stock unlock predicates, including the Desert and Graveyard gates, with both positive and negative fixtures.
5. Add the weapons, tomes, items, passives, shop, quests, challenges and cosmetics along those routes. Cover representative stacking, proc ordering, bounded combinations, offer reroll/skip/banish, progression currency, purchase and toggle rules with deterministic host tests.
6. Complete offline menus, HUD, controls and audio with branch-local desktop/Vita3K runs from a fresh profile and clean relaunch. Run focused regressions and task check; keep physical PCH-2000 qualification and reproducible VPK delivery in their separate tasks.

Current slice on feat/vita-offline-parity: the Forest Tier 3 final-boss portal and fight. End-of-tier rules are confirmed on the pinned Windows player: Tier 1 ends with no portal, Tier 2 opens a portal after the stage 1 boss and ends its last stage in an endless final swarm, and the final boss is reached only on Tier 3 through a final-boss portal on its last stage. Confirm from a played Tier 3 run on the Windows guest scratch copy when that portal becomes usable; unlock overrides and Android probes cannot establish stock timing. Write red host fixtures for portal availability, the final-boss state, carry-over from stage 3, and what a Tier 3 clear versus a defeat saves, then implement the smallest passing route transliterated from OpenBonk's reconstructed C#. Rebuild and validate the preview VPK, keep the desktop fixtures green under ASan/UBSan, and check the route in patched Vita3K with an isolated profile and normal controller input. Leave full-port criteria open.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Maintainer authorized starting this task while the physical Forest dependency remains open. Started on an isolated branch from local main at 0aa30f8. The swarm GO and provisional Vita3K clear remain evidence for their original scope; hardware qualification and reproducible VPK delivery stay in their separate tasks.

On the maintainer host, the installed Windows reference reports Steam build 21750826 and Windows depot 3405342 manifest 446680890915713051. Recorded executable and GameAssembly SHA-256. The data checkout at 093dac234d15b3c7d937a6d33ed4810ea2cc4bc2 labels the dump v1.0.69, matching the pinned player title screen, but the dump has no embedded Steam manifest. Its exact input files are pinned separately from the player. OpenBonk 5f0d282efdc7d44021d9d50dfb74871a8b8345fd supplies behavioral cross-checks; its own unlock overrides and Android probes cannot establish stock behavior.

Local inventory on the build host: .tools/vita-offline-inventory.md. Data census: 3 maps and 7 generated stages (Forest and Desert 3 each, Graveyard 1), 21 characters, 30 weapons, 23 active tomes plus 3 disabled, 87 item rows (86 in pool, Golden Ring enabled but excluded from ordinary pool), 53 enemy rows including 2 test entries, 8 shop upgrades, 3 encounter rows, 55 enabled challenges and 264 quest asset rows (117 general unlock/achievement quests, 22 hats, 112 skins, 13 disabled). Forest Tiers 1–3 and Desert Tiers 1–3 require the prior tier to unlock the next; Desert needs CL4NK entering Forest stage 2 on Tier 2, Graveyard needs the Desert Tier 2 Calcium grave/statue encounter. Single-tier Graveyard uses Tier 3 scaling. OpenBonk locates Spooky Steve at Graveyard crypt overtime. Starter characters are Fox and Sir Oofie; Tony is gated by two challenges plus Wireless Dagger ownership in the stock path.

Parity gaps: current graybox implements one Forest stage, Tony/Wireless Dagger, partial tome effects, a normalized enemy pool, terminal portal and an isolated two-slot record. No shop, offline quests, challenge progression, cosmetics, alternative maps, stocked item/proc systems, or complete HUD/audio. The tier descriptions in the wiki say a final boss map follows every tier; reconstructed portal logic only continues ordinary stages while stage index is below selected tier, and a final-map entrance is placed on the biome's last stage. Do not treat the provisional Forest-only exit portal as the stock Tier 1 transition. Verify tier-end and completion timing with shipped behavior. Some stage-boss and character dependency references are missing from the flat dump; wiki and OpenBonk hints need serialized or gameplay confirmation before implementing them. The raw inventory is a census and join, not a claim of full reachability or parity.

Preview and content compiler committed at 8600363. The local catalog build rejects missing or mismatched snapshot files and invalid IDs, and atomically writes a deterministic artifact from the pinned inputs. The VPK contains only the preview executable, placeholder LiveArea resources, and the open font/license; the generated catalog and inventory remain ignored. The catalog is not yet used for gameplay. No release acceptance criteria are complete.

Closed the Tier 1 portal discrepancy: the shipped-game tier checks in docs/development.md confirm the Tier 1 boss does not open a portal, while the Tier 2 stage 1 boss does. The preview models Tier 1 with Sir Oofie/Sword, normalized Forest enemies, the post-boss grace and final swarm, and saves a clear on terminal defeat after the boss. The timing of stock save commits and final arena routing still need verification. Forest-only keeps its separate terminal portal. Existing Forest clear save slots matched both earlier handoff copies byte for byte.

Wrote failing checks before implementing the compiler, starter Sword, save isolation and Tier 1 post-boss outcome. Twelve focused Python tests passed. Desktop preview, Forest and benchmark CTest fixtures passed; the preview lifecycle also passed five repeats under ASan/UBSan. VitaSDK GCC 15.2.0 built and VPK validation passed for Offline Preview MBVK00009, Forest MBVK00008, Combat MBVK00002, Profile MBVK00006 and Stress Profile MBVK00007. Patched Vita3K normal controls verified preview boot, Sir Oofie selection, movement, boss summon, upgrade selection and defeat at level 5 with 24 kills. After a clean emulator exit and relaunch, the isolated profile showed Runs 1 / Clears 0 / Best level 5 and its save slot was byte-identical. A preview boss kill and post-boss clear were exercised by the desktop fixture only. Emulator evidence is local under .tools/offline-vita3k/normal.Gi9gkg.

task check built the mod and reached the Python suite: 3,007 passed, 354 skipped and 1 expected failure, with 8 failures and 4 errors matching the previously recorded missing KF1 outputs and unavailable x86_64 execution on the build host. Focused Ruff, formatting, Markdown lint and git diff checks passed. Remaining work includes stock stage/boss and ownership-reference verification, additional playable routes and characters, shop/challenges/quests, full combat and item effects, and audio. The physical Forest dependency stays In Progress; physical parity, performance qualification and reproducible VPK delivery have not started.

Branch feat/vita-offline-parity (345c24a, 95cbe08, 49be4bd). The content compiler now also writes a local-only .tools/vita-offline/content_tables.h of #define constants for character health, shield, speed, pickup, luck and evasion and for weapon base stats; unsupported character modifier types are rejected. Sir Oofie, the Sword, Fox and the Firestaff read those constants, and the offline CMake build fails with a hint when the header is missing. Fox is a second starter on the character screen (left/right), with Firestaff upgrade offers from the catalog and no cross-starter weapon offers. Fox's starting weapon comes from the data checkout's wiki table, not the exported character rows, and is unconfirmed against the shipped game; Fox has not been run in Vita3K. Tests were written first: content pytest (8 passed), C sword and fox fixtures (ASan/UBSan, 5 repeats each), offline/forest/combat desktop ctest, and VPK builds with check_vpk for MBVK00009, MBVK00008, MBVK00002 and MBVK00005. task check matched the recorded baseline (8 failed, 4 errors, 3010 passed). Maintainer approved the table approach and use of the pinned Windows installation for route verification; the latter has not been started. Remaining: stage transitions and bosses, shop, quests, challenges, more maps, characters, weapons, items and audio.

Fox in Vita3K (patched emulator, isolated profile, normal controller input): character screen cycled to Fox, Firestaff showed in the HUD, 4 enemies defeated, defeat at 0:07, Start returned to the title. Not yet checked in the emulator: a Firestaff level-up offer and Fox's save record after relaunch. Fox dies quickly at 6 health with no movement beyond the start; whether that matches stock Fox durability is unverified. Evidence is local under .tools/fox-vita3k.

Commit 36f88cf: offline Forest tiers 1-3 play as 1-3 consecutive stages. The character screen picks the tier with up/down. Stage timers are 10:00/9:00/8:00, stage boss health scales 1x/2.5x/5x, a stage boss opens the exit portal only while later stages remain, and the portal loads a fresh generated map while keeping level, experience, kills, health, weapons and tomes. The tier's last boss opens no portal and the clear is recorded on terminal defeat. Tests were written first (test_offline_stages.c: Tier 1 no portal, Tier 2 portal to stage 2 with carry-over and timer change, last-stage boss no portal with 2.5x scaling, Tier 3 5x), run under ASan/UBSan with 5 repeats, plus offline/forest/combat desktop ctest and VPK builds with check_vpk for MBVK00009/8/2. Not verified against the shipped game: Tier 2 and 3 end-of-tier timing, the final-boss map after a tier, health carry-over between stages, and the stage-boss scaling formula (taken from the data checkout wiki). The preview run record does not yet store which tier was cleared. Not run in Vita3K yet.

Route verification on the Windows guest (pinned build 21750826, manifest 446680890915713051, GameAssembly SHA-256 4350A7AE...3D9E, checked on a scratch copy; the original install was not modified). A scratch mod build with the custom-level tier cap raised to 2 loaded Forest at tier index 1 under the harness. Stage 1 boss kill: BossEvents A_StageBossDied, A_BossDefeated True, one PortalBlue became interactable; entering it loaded stage index 1 (MapController.index 1, vanilla-generated stage). Stage 2 boss kill (stage index equals tier index): A_StageBossDied, A_BossDefeated False, all three PortalBlue objects and the BossSpawnerFinal object stayed inactive for 30+ seconds afterward, and no final-boss map loaded. This matches the offline preview's rule (portal only while later stages remain). Still open: what activates InteractableBossSpawnerFinal and InteractablePortalFinal, and when; presumably the end of the final swarm, but that was not observed. Boss health at the two stages (8594 at stage 1, 533532 at stage 2) is not comparable to the 2.5x stage multiplier because run-time scaling and character differ, so the scaling formula stays unconfirmed. Health carry-over between stages was not checked.

Played Tier 2 run on the Windows guest scratch copy, instrumented by a 2-second poller: stage 1 boss gave A_BossDefeated True and activated a PortalBlue to stage index 1; the stage 2 boss gave A_BossDefeated False and no portal; InteractableBossSpawnerFinal stayed inactive across about 400 samples and the game never entered a final-boss stage. The maintainer confirmed Tier 1 has no final-boss portal and Tier 2 ends in an endless final swarm; the final boss is reached only on Tier 3, from the final-boss portal on its last stage. The preview's Tier 1 and Tier 2 end rules match. Next: implement the Tier 3 final-boss portal and fight, and confirm when the portal becomes usable on a played Tier 3 run.
CL4NK slice committed on feat/vita-offline-parity: the offline preview adds CL4NK as a third character with the Revolver and a shield, a per-run silver currency, quest flags, tier-unlock gating, and a 36-byte MFR2 save record while legacy MFR1 records stay readable and unassigned to tiers. Stock rules were verified statically against the pinned build 21750826 (GameAssembly SHA-256 4350A7AE...3D9E) through serialized asset fields, dump.cs signatures, and native disassembly at resolved RVAs, not by played runs: the Clank character asset links the a_clank quest and WeaponRevolver, its serialized price 8 is multiplied by 1.75 at purchase for 14, the quest completes on the Forest Stage 1 boss event, rewards are claimed separately from the purchase, and tier victory is recorded by the game-over handler from the last-stage boss event. Tests were written first (red logs kept in .tools/progression-evidence/): the three desktop CTest configs pass, the nine offline Python fixtures pass, the preview lifecycle passes under ASan/UBSan, and task check matches the recorded baseline exactly (6 KF1 failures, 3203 passed) against a baseline worktree at branch tip b35ced8. Vita3K (patched, isolated profile, normal controller input) confirmed the scripted Tier 1 route end to end through the Forest Tier 1 clear record after boss kill and death; the quest claim, purchase, a CL4NK run, CL4NK stage 2 arrival, and the saved record after a claim or purchase have not been checked in the emulator because the session ended mid silver-farming. Save-format cross-loads against a baseline b35ced8 build were exercised on the host; the Forest-only and Tony titles keep reading MFR1.

Tier 3 final-boss slice implemented on feat/vita-offline-parity: the Tier 3 last stage exposes the final-boss interact point the moment it loads, entering loads the arena (generated map kept, ordinary openers skipped, one boss at ten times the base stage-boss health, no final swarm, no regular spawns), the final-boss death opens the victory exit, and exiting records FOREST_TIER_3_CLEAR (bit 6) on the run record; the HUD marks the stage FINAL. Tests were written first (test_offline_final_boss.c: portal usable on arrival, arena keeps run progress, final-boss death opens the victory exit, no swarm and no regular spawns) and pass under ASan/UBSan beside the existing offline/forest/combat desktop CTest configs. Vita3K (patched, isolated profile, normal controller input) reached Tier 3 stage 2 on repeated scripted runs, but global contact damage kills the bot before the final stage, so the final arena itself is not yet proven in the emulator; a debug hook to jump straight to the final arena is the open option for that gap.

Presentation decision: the port will render user-supplied Megabonk PNG assets from ux0:data with a graybox fallback instead of bundling game-derived art (the maintainer's Option 2). The slice is tracked as TASK-084.05.01 with subtasks .01 reference-art audit and manifest freeze, .02 PNG decoder and textured-quad renderer, .03 ux0:data loader with graybox fallback, .04 entity/HUD slot mapping, and .05 install docs plus a Vita3K visual pass; the task files are committed at ed9fc33 and docs/vita-offline.md records the model.

<!-- SECTION:NOTES:END -->
