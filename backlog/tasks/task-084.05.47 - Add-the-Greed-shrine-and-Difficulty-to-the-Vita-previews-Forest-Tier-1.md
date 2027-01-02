---
id: TASK-084.05.47
title: Add the Greed shrine and Difficulty to the Vita preview's Forest Tier 1
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:47Z'
updated_date: '2027-01-02T02:03:52Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.44
  - TASK-084.05.41
  - TASK-094.03
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 8000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Greed shrines trade a harder run for gold. They are missing because the preview has no Difficulty stat. Once TASK-094.03 scales Tier 1 enemies, Difficulty has something to act on.

**Already known**
- Forest places 8 a stage, apart from the 14 pressed-shrine draws (docs/vita-offline.md, "Pressed shrines").
- Each use adds 5% Difficulty and pays a tenth of the current chest price, or at least 25 gold. Native: `InteractableShrineGreed.Interact` 0x4CEC90.
- Difficulty enters the enemy formulas in TASK-094.02: health 1 + additions + 1.1 x Difficulty, damage 1 + additions + Difficulty, speed 1 + additions + 0.5 x Difficulty. It also raises the time-based terms.

**Still to establish**: how repeated uses combine, any Difficulty cap, rounding of the gold, whether the gold gain stat applies, and where Difficulty enters spawning.

**Decided, do not reopen**
- Forest Tier 1 only, because enemy scaling exists only there.
- Difficulty is run state and resets with the run. No save change.
- The Cursed Tome, and Difficulty as a charge-shrine reward or item effect, stay out. List them in the docs as now possible and leave the choice to the owner.

Establish unknown PC values from the pinned build's native code or a measured PC run, and record the source. If sources disagree or a value cannot be found, stop and ask instead of guessing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The stacking, cap, gold and spawning rules are recorded with their source from the pinned build
- [ ] #2 Host fixtures are written red first and stay green under ASan and UBSan
- [ ] #3 Fixtures cover 8 shrines a stage, one use each, the gold paid, and scaled enemy health, damage and speed before and after a use
- [ ] #4 Harness interact accepts greed as a type and state reports Difficulty
- [ ] #5 Other tiers and maps, and the counts of the other shrines, are unchanged
- [ ] #6 The Forest-only, combat, profile and benchmark builds are unchanged
- [ ] #7 A patched Vita3K run on a scratch profile shows it working, with harness-assisted steps labeled
- [ ] #8 docs/vita-offline.md describes the new behavior and lists any remaining difference from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
