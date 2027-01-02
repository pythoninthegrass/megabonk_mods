---
id: TASK-084.05.53
title: Play a full Forest Tier 1 run in the Vita preview and compare it with the PC
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:49Z'
updated_date: '2027-01-02T02:03:55Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.44
  - TASK-084.05.41
  - TASK-094.03
  - TASK-084.05.42
  - TASK-084.05.38
  - TASK-084.05.43
  - TASK-084.05.33
  - TASK-084.05.35
  - TASK-084.05.45
  - TASK-084.05.46
  - TASK-084.05.47
  - TASK-084.05.48
  - TASK-084.05.49
  - TASK-084.05.50
  - TASK-084.05.51
  - TASK-084.05.52
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 17000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The finish line for the Forest Tier 1 slice: one character, one tier, played start to finish and compared with the pinned PC build. Run it after the other slice tasks.

**The run**
- Sir Oofie, Forest, Tier 1, on a fresh scratch profile in patched Vita3K.
- Controller input only, from the title screen through the boss, the portal and the results screen. `state.assisted` must read false at the end.
- On the PC, play the same character, map and tier on a disposable profile with no items or upgrades a fresh profile lacks. Never use a real save.
- The two builds do not share random streams, so the same seed does not give the same run. Compare rules, ranges and pacing, not individual events.

**Compare**, at the same run times: enemies alive and their kinds; enemy health, damage and speed; player level, gold and kills; hits needed to kill common enemies; miniboss, swarm and boss times; chest prices; shrine and object counts; boss fight length; run length. Take matching screenshots of the start, mid-run, a swarm, the boss and the results.

**Decided, do not reopen**
- This task measures and files; it does not fix. Put each difference in docs/vita-offline.md and propose bugs to the owner.
- 3D models, other characters, other tiers and maps, and the physical console are out of scope. Boxes and sprites are not a difference to report.
- Harness help is allowed for extra measurements, never in the played run. Label it.
- If the run cannot be won by normal play, that is a result. Record why instead of changing numbers.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 One Forest Tier 1 run as Sir Oofie is completed on controller input with assisted false, from a fresh profile, with screenshots
- [ ] #2 A second run ends in death and returns cleanly to the menu, and progress survives a relaunch
- [ ] #3 At least two PC runs of the same setup are measured, and a table compares them with the Vita runs for each item above
- [ ] #4 Every difference is either explained in docs/vita-offline.md or proposed to the owner as a bug
- [ ] #5 No crash, stall or save problem occurs, or each one is recorded with steps to repeat it
- [ ] #6 docs/vita-offline.md states how close the Forest Tier 1 run is to the PC and what remains
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
