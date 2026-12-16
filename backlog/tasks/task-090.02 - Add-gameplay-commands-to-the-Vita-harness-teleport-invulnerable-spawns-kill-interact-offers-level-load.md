---
id: TASK-090.02
title: >-
  Add gameplay commands to the Vita harness: teleport, invulnerable, spawns,
  kill, interact, offers, level load
status: Done
assignee: []
created_date: '2026-12-16T18:35:28Z'
updated_date: '2026-12-16T19:16:34Z'
labels:
  - ps-vita
  - dev-harness
dependencies:
  - TASK-090.01
modified_files:
  - vita/combat/harness.c
  - vita/combat/harness.h
  - vita/combat/harness_json.c
  - vita/combat/harness_json.h
  - vita/combat/combat.c
  - vita/combat/combat.h
  - vita/combat/main.c
  - vita/combat/test_harness.c
  - vita/build.sh
  - tests/test_vita_offline_play.py
  - docs/vita-runtime.md
parent_task_id: TASK-090
ordinal: 387000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Framing captures, terrain checks and final-arena inspection need the player at a chosen place and alive, and verification runs need a chosen character, tier and stage without replaying earlier stages. These are the non-editor PC harness commands that make the same checks cheap on both platforms.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Teleport, invulnerable, spawns on or off, kill enemies or bosses, and interact (shrine, portal, final-arena entrance, victory exit) work in the preview through the command channel and return the PC result shape.
- [x] #2 Dismissing a level-up panel and loading a run for a given character, tier and stage work; a stage or tier the preview lacks returns an explicit unsupported error.
- [x] #3 Each command uses the game's own rules and state transitions, so a teleport or interact that the game would refuse is refused and reported.
- [x] #4 Host tests written first cover each command against the desktop build, including refusal cases, and pass under the sanitizer configuration used for the offline fixtures.
- [x] #5 Simulation, save and movement behavior is unchanged when no command is sent.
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
1. Sanitizers: none exist in the repo; decided with the maintainer to add ASan+UBSan to the harness host fixture only (tests/test_vita_offline_play.py), leaving the other offline fixtures as they are. AC #4 is read as that.
2. Mutation points (all under COMBAT_HARNESS so the default Combat layout, tick path and binary are unchanged): a `CombatHarness {invulnerable, spawns_off, assisted}` field in Combat; a skip of player damage in chase(); a skip in spawn_enemy(); `combat_harness_kill_enemy` (hit_enemy with max damage, so xp, kills, boss-defeated and portal rules run) and `combat_harness_teleport` (forest_can_move validity + update_routes). initialize() resets the field, so a new run clears it, as on PC load.
3. main.c: factor the SQUARE branch into `press_interact(view)` (interact else exit, incl. the CL4NK desert quest) and make start_forest_run take a seed; expose both to the harness through a `HarnessHost {game, view, start_run, interact}` struct. harness_execute/harness_poll take the host instead of const pointers.
4. Typed field access in harness.c: bounded scanner that finds a top-level key and reads number, bool, string, or an array of up to 3 numbers, no allocation, same depth/size limits.
5. Commands (PC names; planar differences are explicit): teleport (position [x,z] or cell [cx,cz]; 3-number position rejected), invulnerable, vulnerable, spawns {enabled}, kill-enemies {target nearest|all|bosses}, interact {type,maxDistance,force} (force:true is an unsupported error; refusal returns ok with interacted:false like PC), dismiss-levelup {choice}, load-level {character,tier,stageIndex,seed}; map and path are unsupported errors. Stage > 0 is reached through the game's own transitions (teleport to shrine, interact, kill boss, interact to exit) through the host hooks; stage > tier, tier > 2, unknown character, or any of these on a non-offline build is an explicit unsupported error.
6. Assisted label: sticky `assisted` in CombatHarness set by every successful mutating command and by load; state reports `assisted`, mutating results carry `"assisted":true`. A load bypasses unlock gating (combat_view_can_enter) and writes progress like a played run (documented: use a scratch profile).
7. Not implemented here, recorded for 090.05: dismiss-offers (the preview has only the level-up panel), kill (player), editor and other PC-only commands.
8. TDD: extend vita/combat/test_harness.c first (each command, refusals, malformed/oversized/bad-type arguments), see it fail, then implement. Docs: extend "Debug command channel" in docs/vita-runtime.md. Verify: task check, ruff format --check, nm for harness_ symbols in the default build, COMBAT_HARNESS=ON build.sh -Werror, Vita3K run.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Sanitizers: none existed. With the maintainer's go-ahead, ASan+UBSan (-fno-sanitize-recover=undefined) was added to the harness host fixture only in tests/test_vita_offline_play.py; the other offline fixtures are unchanged.

Design: Combat gains a `harness` field (invulnerable, spawns_off, assisted) only under COMBAT_HARNESS, plus combat_harness_kill_enemy (hit_enemy with max damage) and combat_harness_teleport (forest_can_move + update_routes). The default Vita offline ELF is byte-identical (sha256 84df88eb...) to a build of the previous commit, and the default desktop and Vita binaries have no harness symbols. COMBAT_HARNESS=ON builds under -Werror for desktop and Vita, offline and forest.

Decisions on PC parity: (1) positions are [x, z] and `cell` is the 15x15 Forest grid [cx, cz]; a 3-number position is an error. (2) `interact` force:true is an explicit unsupported error (it would bypass game rules); out-of-range returns ok with interacted:false like PC; types are shrine, final-arena, portal, victory-exit. (3) `load-level` takes character/tier/stageIndex/seed; `path` and `map` return unsupported errors; stage > 0 is reached by shrine, boss kill and portal through the game's own functions via host hooks. (4) invulnerable/spawns return a small object, not PC's null result. (5) kill-enemies lists at most 8 entries and adds `truncated`. (6) Not implemented, for the docs task to list: dismiss-offers (the preview has only the level-up panel), kill (player), all editor and PC-only commands.

Assisted label: sticky `assisted` in the run, set by any command that changes it (teleport, kills found, invulnerable, spawns off, interaction that took effect, level-up choice, load), reported in `state` and every successful result, cleared on the next run start. Decision: a load bypasses unlock gating (combat_view_can_enter is not consulted) and saves progress, silver and quest flags like a played run, so it is for scratch profiles; documented in docs/vita-runtime.md.

Found in stock Vita3K: running the harness after the frame's save check meant a harness-driven exit (phase EXITED) never called save_run or wrote the metrics row. harness_frame now runs after `was_running` is captured and before handle_buttons, so commands behave like button presses. Re-verified: the victory exit now writes progress.1 and run-metrics.csv.

Verified in Vita3K v0.2.1 with a fresh profile: load CL4NK tier 2 stage 2, invulnerable, spawns off, teleport (valid, outside the map, while exited), interact refusal with distance, final-arena entrance, boss kill, victory exit, dismiss-levelup (panel open and closed), unsupported tier and force errors. task check passes (3438 passed).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added teleport, invulnerable/vulnerable, spawns, kill-enemies, interact, dismiss-levelup and load-level to the COMBAT_HARNESS command queue (commit e7b3928), with PC command and argument names and planar [x, z] positions. Each command goes through the game's own functions (combat_interact/combat_exit via the main-loop press routine, hit_enemy, combat_choose, forest_can_move, the run-start path), so refusals are reported. A sticky `assisted` flag is reported in state and every result. load-level bypasses unlock gating and saves like a played run (documented). Stage > 0 is reached through the game's own shrine, boss and portal steps; unsupported tier, stage, character, path and map return explicit errors. Evidence: harness fixture (written first, failed to compile on the missing API) passes under ASan+UBSan including every prefix of each command on an exact-size buffer; task check 3438 passed; default Vita offline ELF byte-identical to the previous commit and no harness symbols in default desktop or Vita builds; COMBAT_HARNESS=ON builds under -Werror for desktop and Vita, offline and forest; stock Vita3K run exercised load, teleport, interact, kill, level-up and victory exit with saves written. An emulator finding (harness-ended runs not saved) was fixed by polling before button handling.
<!-- SECTION:FINAL_SUMMARY:END -->
