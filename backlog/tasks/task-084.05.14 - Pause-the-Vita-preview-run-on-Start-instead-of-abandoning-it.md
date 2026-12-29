---
id: TASK-084.05.14
title: Pause the Vita preview run on Start instead of abandoning it
status: Done
assignee: []
created_date: '2026-12-27T21:21:45Z'
updated_date: '2026-12-29T04:23:53Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: enhancement
ordinal: 408000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Pressing Start during a run returns to the title and abandons the run with no pause, no run record and no banked silver (handle_buttons in vita/combat/main.c). The game has no pause at all, and later audio settings need a pause panel to live in.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Start during a run opens a pause panel with resume and quit
- [x] #2 The simulation does not advance while paused, and a button press made in the panel does not leak into the resumed run
- [x] #3 Quitting from the panel records the run and banks silver as the stock game does, or the difference is documented
- [x] #4 A short patched Vita3K check on controller input confirms pause, resume and quit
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
Pinned build (static, GameAssembly SHA-256 4350A7AE, headless Ghidra plus a rel32 reference scan; not run live): PauseUi.Pause/CanPause refuse to open during an encounter window or cutscene. Opening calls MyTime.Pause, which lets MyStats and MyAchievements save. Exit shows a confirm prompt, then loads the main menu without raising A_GameOver or PlayerHealth.A_Died, and MainMenu.Start saves progression and stats. Silver is added to progression at pickup (PlayerInventory.AddSilver), so it is kept. TrackStats.OnDead (the runs stat) and the ProgressionSaveFile and ChallengesTracker game-over handlers (character xp and run count, map and tier completion) do not run.

Approved design, as built: COMBAT_OFFLINE only. A view paused flag on SCREEN_RUN; Start in play opens Resume/Quit (Resume default); Start or Circle resumes, Up/Down and Cross choose; Start is ignored while an upgrade, chest or shrine menu is open; defeat, exit, title and character screens are unchanged. While paused: no ticks, accumulator held, pending jump dropped, camera frozen, frame capture suspended; harness state reports paused, mutating verbs are refused, load-level clears it. Quit flushes quests and counters and banks run silver once, with no death, clear flag, or runs/clears/kills/best-level update. No quit confirmation.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Tests were written first and failed before the change (desktop play fixture checks and the harness state assert).

Results on the final tree: task vita:offline:desktop, task vita:offline (VPK check 0 errors, 0 warnings), a COMBAT_HARNESS=ON desktop offline build and tests/test_vita_offline_play.py + test_vita_offline_save.py (25 passed) succeed. task check: 3631 passed, 1 skipped, 1 xfailed; on two runs, two tests in tests/test_native_runtime_probe.py failed under parallel load and passed when run alone. The forest, combat, combat-runtime, profile, stress and harness forest ELF/velf/self binaries are identical to main.

Patched Vita3K, scratch profile, harness build, injected controller input: Start ignored over a level-up menu; tick held while paused; Cross, Circle and Start resumed; quit took saved silver from 0 to 1 with runs, clears, kills, best level and flags still 0 and no runs stat; both save slots identical after relaunch; 30 s paused recorded 0.8 s elapsed in run-metrics.

Not verified: physical console; PC behavior in a played run; a resume jump leak in the emulator (covered by the desktop fixture only); quit after a boss kill (host fixture only); the release VPK in the emulator.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Start during a run in the offline preview now opens a Resume/Quit panel. While paused nothing advances, panel presses do not reach the run, and run metrics leave the pause out. Quit banks the run's silver and writes stat counters and quests without a run record, matching leaving a run on PC as read statically from the pinned build. Differences are documented in docs/vita-offline.md: no quit confirmation, and silver is banked on quit or run end rather than at pickup. Forest-only, combat and profile binaries are unchanged. Not tested on a physical console.
<!-- SECTION:FINAL_SUMMARY:END -->
