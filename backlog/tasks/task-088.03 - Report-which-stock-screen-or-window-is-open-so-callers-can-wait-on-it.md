---
id: TASK-088.03
title: Report which stock screen or window is open so callers can wait on it
status: In Progress
assignee: []
created_date: '2026-12-14T23:12:00Z'
updated_date: '2026-12-15T00:10:50Z'
labels:
  - harness
dependencies:
  - TASK-088.01
parent_task_id: TASK-088
priority: medium
ordinal: 380000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Part of TASK-088. After pressing a menu button, a caller cannot tell when the next screen is ready, so it sleeps a fixed time and reads a screenshot, which wastes time or catches a loading screen or transition. The state command reports the run and editor but not which game screen or window is showing. Exposing that lets a caller poll until the expected screen is up.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The state result names the current top-level screen (for example main menu, character select, map select, in run, death screen, run summary) and any open window over it (for example Shop, Unlocks, Quests, Settings, a reward window)
- [ ] #2 A screen or window the harness does not recognize is reported as unknown rather than omitted or misnamed
- [ ] #3 A transition in progress is distinguishable from a settled screen
- [ ] #4 Tests for the screen-classification logic are written first
- [ ] #5 Verified in the running game across main menu, Shop, Unlocks, a run, the death screen and the run summary
- [ ] #6 docs/development.md documents the new state fields
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Tests written first for testable logic
- [ ] #2 Docs updated
- [ ] #3 Conventional commit with no attribution
- [ ] #4 task check passes, or fails only in checks unrelated to the change (name them in the task notes)
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Research (dump.cs, existing code): MainMenu (MonoBehaviour) holds the main-menu tab roots as GameObject fields: tabMenu, tabCharacters, tabMaps, tabShop, tabUnlocks, tabLogs, settings, credits, quests, leaderboardsFull. ShopWindow, UnlocksUi, QuestsWindowNew, Settings, CharacterMenu, MapSelectionUi, MapMenu are the window components. In a run: UiManager.Instance (deathScreen, encounterWindows, pause), DeathScreen (deadUiWindow, statsWindow, victoryScreen, leaderboardsWindow), LevelupScreen/EncounterWindows (encounterInProgress), PauseUi.main. Purchase popup: ItemPurchasedUI.content. Transition signals the game already keeps: TransitionUI.Instance.isTransitioning (fade between scenes/screens, with A_transitionStart/End), LoadingScreen.isLoading (static, scene load), MainMenu.isAnimating (private; menu tab animation). MapController.IsMainMenu() says menu vs run.

Design.
1. Pure classifier StockScreens in src/MegabonkLevels.Mod/stock_screens.cs (no Unity types): input record StockScreenSignals of bools (loading, transitioning, menuAnimating, inMainMenuScene, one flag per MainMenu tab root, settings/credits/quests/leaderboards, purchasePopupOpen, run flags: playerPresent, deathWindowOpen, statsWindowOpen, victoryOpen, levelupOpen, otherEncounterOpen, pauseOpen). Output record StockScreen(Screen, Window, Transitioning). Screen is one of main-menu, character-select, map-select, in-run, death-screen, run-summary, loading, unknown; Window is null, shop, unlocks, quests, settings, credits, leaderboards, logs, item-purchased, level-up, encounter, pause, or unknown. Rules: two or more mutually exclusive roots active that the table does not allow, or a menu scene with no recognized root, gives unknown (never omitted, never the nearest name). Transitioning = loading || TransitionUI.isTransitioning || MainMenu.isAnimating; it is a separate field so a caller can wait for transitioning=false AND the expected screen.
2. Reader StockScreenReader in the mod (Unity side): gathers the signals from the objects above with activeInHierarchy (a window's own root GameObject, stronger than button presence because the listing covers only Button/Toggle). Works outside editor mode and with no run loaded (it reads MainMenu via FindObjectsOfTypeAll, as DeathScreenPress does).
3. Wiring: GameStateSnapshot gets Screen, Window, Transitioning (harness_result.cs; ToJson emits screen as an object {name, window, transitioning} under key stockScreen, since 'screen' is already the pixel size); dev_harness.ReadState fills it. Touched files: src/MegabonkLevels.Mod/stock_screens.cs (new), stock_screen_reader.cs (new), harness_result.cs, dev_harness.cs, tests/MegabonkLevels.Tests/stock_screens_tests.cs (new), harness_result_tests.cs, MegabonkLevels.Tests.csproj (link), docs/development.md (State table + a Stock screens section), tests/test_run.py or mcp_server tests only if state formatting needs them (run.py and mcp_server.py pass the state result through unchanged, so no Python change expected; verified by reading build_command("state")).
4. Tests first: stock_screens_tests.cs covering each screen/window, unknown cases, and the transition flag; run red (types missing) before writing the classifier.
5. Live: names of the exact root objects for Quests, Settings, character select, map select, level-up and summary are unseen, so first dump them via ui-buttons and a temporary active-roots probe in the reader log, then fix the signals; record what was found. Walk main menu, Shop, back, Unlocks, a tab, back, Play/character/map, in run, kill, death screen, summary, polling state and comparing with screenshots; poll right after a press to catch transitioning=true. No Buy/Refund, no profile change.
6. Checks: dotnet test, task check (expected failures: test_kf1_mountain_pass spots test, placement_probe.cs dotnet format). Restart the megabonk MCP server afterwards. Conventional commit, no attribution.
<!-- SECTION:PLAN:END -->
