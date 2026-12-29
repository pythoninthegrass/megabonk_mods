---
id: TASK-084.05.19
title: Add quest and unlock screens to the Vita preview
status: Done
assignee: []
created_date: '2026-12-27T21:22:01Z'
updated_date: '2026-12-29T06:20:47Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.18
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 413000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Completed quests have to be claimed and unlocked content bought before it appears in a run. The preview only has a claim and buy shortcut for CL4NK on the character screen, and offers ignore unlock state.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Quests can be browsed and claimed on controller input, and each reward pays once
- [x] #2 Characters, weapons and tomes show locked, buyable and owned states with prices confirmed against the pinned build per category
- [x] #3 Offer pools contain only unlocked content
- [x] #4 A short patched Vita3K check claims a quest, buys an unlock and finds it after relaunch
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
Maintainer decisions: the XP tome is locked as on the PC; the screens list only content the preview implements; the CL4NK claim and buy shortcuts on the character screen are removed.

Pinned build (static, GameAssembly SHA-256 4350A7AE, headless Ghidra; not run live):
- Claim (ProgressionSaveFile.ClaimAchievement) marks the quest claimed and adds silver by difficulty: 0=1, 1=2, 2=4, 3=8.
- A character, weapon or tome is locked until its achievementRequirement quest is completed (claiming is not needed), then buyable, then owned. A price below 1 is owned from the start.
- UnlockableBase.GetPrice is round-half-even(price * 1.75) for characters, weapons and tomes. PurchaseUnlockable refuses when silver is short or already bought.

Approach:
1. Tests first: state and price per category, buy and claim once, offer gating, screen navigation in the desktop fixture, reload.
2. vita/combat/unlocks.c keyed on the generated content tables replaces the CL4NK-only claim and buy functions.
3. The generator emits filled quest descriptions and reward display names.
4. UpgradeState carries a locked-upgrade mask that upgrades_roll honors.
5. Title opens Quests (Triangle) and Unlocks (Square).
6. Verify with tests, desktop and Vita builds, binary comparison and a patched Vita3K run.
<!-- SECTION:PLAN:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added Quests and Unlocks screens to the offline preview. Completed quests are claimed for silver once, gated characters, weapons and tomes are bought at the pinned build's prices (CL4NK 14, Revolver 9, XP Tome 12), and runs offer only owned tomes. Claim and purchase apply only after the save is written.

Verification: task check passed (3633 passed, 1 skipped, 1 xfailed); desktop fixture passed, plain and harness builds; Vita package built with 0 errors and 0 warnings; combat, combat-runtime, forest and profile builds are byte-identical to main. Patched Vita3K on a scratch profile with a written save: claimed a_clank (silver 12 to 14), bought CL4NK, and after relaunch both persisted and a CL4NK run started. The desktop text-cap check was confirmed failing with the old cap after the fix was written.

Limits: prices and rules come from native code, not a played PC run; not run on Vita hardware. The XP Tome cannot be unlocked in the preview (needs pots), so a_echoShard cannot complete. Buying the Revolver has no in-run effect until weapon slots exist.

Follow-up candidate: the desktop play fixture fails intermittently, on main too, when the 1% base evasion dodges a planted killing hit.
<!-- SECTION:FINAL_SUMMARY:END -->
