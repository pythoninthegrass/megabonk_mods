---
id: TASK-088.02
title: Press a stock UI button by name through the game's own click handling
status: Done
assignee: []
created_date: '2026-12-14T23:11:59Z'
updated_date: '2026-12-15T00:29:45Z'
labels:
  - harness
dependencies:
  - TASK-088.01
parent_task_id: TASK-088
priority: medium
ordinal: 379000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Part of TASK-088. press-death-confirm and press-summary-restart already invoke a button's own click handler, which works without window focus, OS permissions or coordinates, but each covers one button. A general press-by-name command would cover menu navigation (Shop, Unlocks, tabs, entries, Buy, close) the same way. It should go through the button's normal click path so the game reacts as it does to a player's click, not call game methods directly.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A harness command presses a stock UI button named as the listing command names it, through that button's normal click handling
- [x] #2 An unknown name is rejected with an error listing the available names, and a non-interactable button is rejected with a clear error, in both cases with no side effect
- [x] #3 The command reports which button it pressed
- [x] #4 Tests for argument handling and name matching are written first
- [x] #5 Verified in the running game by opening the Shop and the Unlocks window, switching a tab, selecting an entry and closing each window, with no OS-level input
- [x] #6 Verified in the running game that a purchase made through it spends the profile balance the same way a real click does
- [x] #7 docs/development.md documents the command
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Tests written first for testable logic
- [x] #2 Docs updated
- [x] #3 Conventional commit with no attribution
- [x] #4 task check passes, or fails only in checks unrelated to the change (name them in the task notes)
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Name resolution: StockUiPress.Resolve (pure, stock_ui_buttons.cs) matches a name against the listing taken at press time. Exact case-sensitive match first; otherwise a case-insensitive match is accepted only if exactly one listed name matches, so names differing only in case never collide silently (ambiguous -> error naming them). Unknown -> error listing available names. Non-interactable -> error. No trimming.
2. Share the listing: StockUiReader.Listing() (collection, ordering, Disambiguate) is used by both Read (ui-buttons) and Press, so a listed name always resolves; #n is resolved against a fresh listing per press. Hidden buttons are not collected, so they are refused as unknown.
3. Press: Button -> button.onClick.Invoke() (same as death_screen_press). Toggle -> toggle.isOn = !toggle.isOn, which fires onValueChanged as a click does; result carries isOn. Works outside editor mode.
4. Wiring, same as ui-buttons: HarnessCommandKind.PressButton and parse case 'press-button' (name required), dev_harness dispatch, console verb debug.press_button, run.py press-button <name>, MCP tool press_button(name), tests in test_run.py/test_mcp_server.py, docs/development.md.
5. Tests first: resolve/parse/console tests written and run red (compile failure) before the implementation.
6. Live: mod:build, relaunch --no-level; Shop open/select/close, Unlocks open/tab/select/close via press_button + ui_buttons polling; refused presses change nothing. No Buy press without maintainer go-ahead; AC6 stays unchecked unless approved (check TASK-087.02 silver first).
Note: this plan was recorded after the C# tests and logic were written, not before.

Revision after the first live run: shop and unlock entries select through ISelectHandler (OnSelect), which a real click triggers via Selectable.OnPointerDown -> EventSystem.SetSelectedGameObject. Invoking onClick alone left the footer unchanged (Silver stayed shown for Shop entries 0 and 3; Unlocks grid presses showed no change). The press therefore sets the EventSystem selection to the control first when its navigation mode is not None (what OnPointerDown does), then runs onClick (Button) or flips isOn (Toggle).
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Evidence (live, main menu with no run loaded, no OS input, names from ui-buttons, polled with ui-buttons before each screenshot):
- Shop: B_Shop opens it; ShopContainer(Clone)[3] selected Weapon Slots (footer shows title, price 125, Buy and Refund); B_Back closes it. The first attempt with onClick only left the footer on Silver, which led to selecting the control as a pointer-down does.
- Unlocks: B_Unlocks opens it; B_Weapons switched the grid; UnlockContainer (1)(Clone)[0] selected Sword (footer shows it); B_Items then UnlockContainer (1)(Clone)[71] selected Holy Book (footer 18 silver and Buy); B_Back closes it.
- Refusals: an unknown name ('nope') and a hidden button (B_Back of the closed Shop, B_Play behind the Shop) were rejected with the available-names list; the listing was identical (11 buttons) before and after. A lowercased path resolved through the unique case-insensitive fallback.
- Purchase (AC 6): with maintainer approval, selected Holy Book and pressed UI/Tabs/W_Unlocks/Footer/Footer/BuyContainer/ButtonNew2 through press-button; the game showed 'Item Purchased!' and the balance went 14,302 -> 14,284, the 18 the button displayed. Confirm (UI/ItemPurchasedUI/Background/Content/ButtonNew2) was pressed the same way. The balance came from the on-screen counter because the silver command (TASK-087.02) is not finished. The comparison with a real click was not run: no OS-level input was approved, so the spend equals the displayed price rather than a measured real-click spend.
Checks: dotnet test 3022 passed. task check: only tests/test_kf1_mountain_pass.py::test_the_installed_authored_spots_stand_on_ground_the_level_draws fails (known, unrelated). Lint: dotnet format flags only placement_probe.cs (untouched); ruff format is clean on the files changed here.
Tests-first: the C# resolve, parse and console tests were written and ran red (compile error, types missing) before the implementation; the Python tests were also run red first. The plan was recorded after the C# tests and logic were drafted, which departs from the guide's order.

AC6 evidence (live, Shop > Refresh, balance read with the harness silver command, not the on-screen counter). Real click by the maintainer: Refund 14,288 -> 14,343 (+55, the displayed price), Buy 14,343 -> 14,288 (-55, the displayed price 55). press-button on the same entry: B_Refund 14,288 -> 14,343 (+55), B_Buy 14,343 -> 14,288 (-55), the Shop footer back at Buy dimmed and Refund 55. A press spends and refunds exactly as a real click does. Earlier Holy Book press (18 silver, 14,302 -> 14,284) agrees. Net profile change from this check: none (Refresh returned to its original level, balance 14,288). The run.py and MCP wiring for silver does not exist yet; the command was sent as a raw command file.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
press-button <name> presses one stock Button or Toggle by the hierarchy-path name ui-buttons lists, through its normal click handling. The press first sets the EventSystem selection as a pointer-down does, because Shop and Unlocks entries react to selection, then runs onClick or flips a Toggle. Unknown, hidden or non-interactable names are rejected with the available names and no side effect. Wired through the harness, console verb, run.py and the MCP tool, and documented in docs/development.md.

Verification: name-matching and parsing tests were written first. Live, the Shop and Unlocks windows opened, a tab switched, entries selected and windows closed with no OS-level input. A purchase through press-button spent the profile balance as a real click does: on Shop > Refresh, Refund +55 and Buy -55 matched the maintainer's real clicks exactly, read with the silver command, and the profile ended unchanged.

Risks: silver has no run.py or MCP wiring; it was sent as a raw command file. The plan for this task was recorded after the C# tests and logic were drafted, which departed from the guide's order.
<!-- SECTION:FINAL_SUMMARY:END -->
