---
id: TASK-084.05.37
title: Make the Vita desktop sprite fixture's defeat checks deterministic
status: Done
assignee: []
created_date: '2026-12-31T19:16:26Z'
updated_date: '2026-12-31T20:05:05Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
parent_task_id: TASK-084.05
priority: medium
type: bug
ordinal: 428000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
test_desktop --sprite (vita/combat/test_forest_play.c, run by task vita:offline:desktop) fails intermittently where it expects the player to die. On main at 2e6a1d4 it failed 11 of 120 runs: mostly the defeat check in lose_run, plus two later checks that also expect COMBAT_DEFEAT. It failed 6 of 60 runs with the weapon framework applied. Runs seed from the clock. An unconfirmed guess at the cause is that the enemy placed on the player does not always land the killing hit, through evasion or a weapon killing it first.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The cause of the intermittent defeat check is identified
- [x] #2 test_desktop --sprite passes 200 consecutive runs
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
1. Work on branch fix/vita-sprite-defeat-determinism in its own worktree.
2. Read lose_run and the combat damage, evasion, weapon and seeding paths.
3. Reproduce with test_desktop --sprite and capture the seed and combat state at the failing defeat check.
4. Write a test that fails every run for that cause. Stop and report if the cause is a game bug.
5. Fix the fixture, confirm 200 consecutive passes, then run task vita:offline:desktop and task check.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Cause: evasion. Each forced-defeat step draws one defense roll, and a roll at or under the player's evasion (0.0099 base, 0.099 at the Tier 3 final step in one capture) dodges the hit. The run seeds from the clock, and a run has about a dozen such steps. The mod behavior is correct, so this is a fixture bug. The guess that a weapon kills the enemy first is wrong: weapons tick after enemy contact.

Evidence: 12 failures in 100 instrumented runs, all with the hit cooldown set, health unchanged and a defense roll under the evasion stat. Seed 400931 rolls 0.0041 on its first draw. Over 2,000,000 seeds the first draw is under 0.009891 at a rate of 0.99%.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The intermittent failures were the player evading the hit that was meant to kill. All five forced-defeat steps in test_forest_play.c now go through step_into_hit, which sets defense_rng to a state that rolls 0.999. The defeat checks and game code are unchanged. A new check seeds an evading roll (seed 400931) before lose_run; it failed every run before the fix (9 of 10 at that check, 1 at an earlier random site). With the same state forced at each of the four inline sites, each failed 8 of 8 at its own check.

Results on the final build: test_desktop --sprite passed 200 consecutive runs; task vita:offline:desktop, task vita:forest:desktop and task check passed (3494 passed, 157 skipped, 1 xfailed). task check was run with the gitignored .tools/kf1 cloned into the worktree; without it six KF1 tests fail on missing files. Merge and push are left for review.
<!-- SECTION:FINAL_SUMMARY:END -->
