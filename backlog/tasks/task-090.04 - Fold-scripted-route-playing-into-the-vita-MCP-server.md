---
id: TASK-090.04
title: Fold scripted route playing into the vita MCP server
status: Done
assignee: []
created_date: '2026-12-16T18:35:35Z'
updated_date: '2026-12-16T21:12:14Z'
labels:
  - ps-vita
  - dev-harness
dependencies:
  - TASK-090.02
  - TASK-090.03
parent_task_id: TASK-090
ordinal: 389000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Route scripts (reach the shrine, summon the boss, fight, take the portal, enter the final arena) currently live as untracked scratch files under .tools and are rewritten per task. Making them reusable, tested tool calls in the vita MCP server removes that repetition and records exactly what each run did. The vita MCP is a separate repository.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A vita MCP route tool plays a named route (character, tier, stage range) and returns per-stage outcomes, timings and evidence screenshot paths.
- [x] #2 A played mode uses only normal stick and button input plus read-only state, and an assisted mode may use harness commands; the result states which mode ran and which commands were assisted.
- [x] #3 Route steps are exposed as testable library functions with unit tests written first for step selection, stuck and death handling, and upgrade choice.
- [x] #4 Unsupported level, tier and character combinations return explicit errors; the preview's missing Desert and Graveyard maps are reported, not skipped.
- [x] #5 A failed route reports the stage reached, the cause (death, stuck, timeout) and leaves the game in a recoverable state.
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
Research findings (game and vita_mcp at 7943acc):
- `state` carries screen (0 title, 1 benchmark, 2 run, 3 character), phase (0 play, 1 level-up panel, 2 defeat, 3 exited), tick, player.position [x, z], tier (0 to 2), stage, bossSpawned, bossDefeated, portalOpen, finalArena, shrine [x, z], health, assisted. So the screen, the level-up panel and death are all identifiable from state; offer names and the highlighted character or tier are not, so upgrade choice is by index and the menu is navigated blind (the game clamps, no wrap) then verified from state.character and state.tier after the run starts. No game-side change is needed.
- The shrine, the stage portal and the final-arena exit are all at state.shrine; interaction range is 5 units. Tier 1 (tier 0) has no portal; Tier 3 stage 2 has the final-boss point usable on arrival. Start on the title screen quits the app, so recovery must read state before every Start press.

Decisions:
- Tool: one blocking `play_route` call with progress notifications (`_progress`), a per-stage cap and a hard total cap (`max_seconds`, default 900, at most 3600); cancelling the call stops the worker at its next sleep. Why: a route needs exclusive use of the controller, so start/status/stop adds state, orphan workers and a second tool surface for no concurrency gain; the call fits the client timeout because progress notifications keep it alive. A module lock refuses a second concurrent route.
- Arguments: route (map name, only `forest`; `desert` and `graveyard` are reported as missing from the preview), character, tier and stages in harness numbering (tier 0 to 2 = displayed Tier 1 to 3; stage 0 up to tier), mode `played` or `assisted`, upgrades (index cycle), stage_seconds, max_seconds, evidence_dir (absolute, default under VITA_MCP_STATE/routes/<id>), variant (must resolve to offline). The route table (maps, character menu order) lives in `src/vita_mcp/route.py`.
- Played mode: press plus read-only `state` only, starts through the menus, never sends any other queue command, starts at stage 0 only, checks state.assisted false at the end and reports a violation instead of a pass. Assisted mode: `load` for the start (any stage; says it bypassed unlock checks), then teleport, interact, kill_enemies and dismiss_levelup; every command is listed in the result.
- Step selection is a pure function of state (`select_step`); both modes share it and differ only in how a step is executed. The game is behind an injectable `Driver` (press, state, screenshot, command, clock, sleep, progress, cancelled) so tests use a fake game with no emulator.
- Stuck: over `stuck_window` seconds with movement commanded, displacement below `stuck_distance`, or tick not advancing in play, is a verdict; recovery is a deterministic detour (perpendicular, other perpendicular, opposite) and the route fails as stuck after 3 detours without progress. Upgrade policy: index cycle, default [0], played mode presses Down index times then Cross, assisted falls back to choice 0 if the game refuses an index.
- Failure causes: death, stuck, timeout, locked, unexpected, assisted (violation), error. Locked content is reported at the menu, never worked around. Recoverable means the title screen reached by Start presses read from state, otherwise `recovered:false` with a relaunch hint.
- Evidence: PNGs under the evidence dir, reported as absolute paths in the result (runtime output only; docs and tests use no real paths). The route refuses unless `harness.profile()` passes and the control socket is available. Played mode never opens the progress save; the game's own saves in the scratch profile are normal gameplay.

Steps: (1) tests first for plan validation, select_step, stuck detector, recovery, upgrade policy, played and assisted runs on a fake route game (tests/fake_route_game.py); (2) run, see them fail; (3) implement route.py and the server tool; (4) docs in vita_mcp docs/harness.md and README; (5) task test and lint; real played and assisted Forest Tier 1 routes in the scratch Vita3K profile; (6) megabonk_mods docs pin and task file commits after approval.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Implemented in vita_mcp (uncommitted): src/vita_mcp/route.py (plan, select_step, direction, detour, kite_heading, UpgradePolicy, StuckDetector, Driver, play), the play_route tool in server.py, tests/fake_route_game.py, tests/test_route.py, tests/test_route_tool.py, docs/route.md. 251 tests pass (150 existing unchanged). Mutation checks on the recovery, assisted-flag, detour-limit, refusal-limit and level-up-cursor logic each fail a test.

Real Vita3K runs (scratch profile copied from the vr084 control profile, COMBAT_HARNESS=ON offline build): a played Forest Tier 1 route walks to the shrine, summons, answers level-ups and fights; it reports death or success with screenshots and recovers to the title. Survival is a matter of luck with state alone: state carries the enemy count but no enemy positions, and the player has 6 health, so the played fight only backs away from the shrine (about 1 clear in 5 on Sir Oofie in early samples; standing still and circling did worse). A caller retries by calling the tool again, since a failed route leaves the game on the title screen. No game-side change was needed; the offer names on the level-up panel are not in state, so upgrades are chosen by index.

Found while testing: Start on the title screen quits the app (handle_buttons returns false), so recovery reads state before every Start press and a test fails the fake game if it is pressed there.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added the play_route tool to vita_mcp (91bcd3d; route.py library behind an injectable driver, server tool, docs/route.md, 252 tests with the 150 existing unchanged). Evidence on a scratch Vita3K profile: a played Forest Tier 1 route cleared on its second attempt with the game's assisted flag false; assisted Tier 1 and a full assisted Tier 3 (final arena and victory exit) passed with every command listed; a played Tier 3 on a profile without it returned cause locked with no commands and recovered to the title. Missing maps, unknown characters, tiers and stages are explicit errors before anything is pressed. Failures report stage reached and cause and return the game to the title by Start presses read from state (Start on the title quits the app, so it is never pressed there). Played fights have no enemy positions in state, so deaths are common (about 1 clear in 5); callers retry. The megabonk_mods docs pin now names 91bcd3d with a paragraph on the tool. task test and task lint pass in vita_mcp; task check passes here.
<!-- SECTION:FINAL_SUMMARY:END -->
