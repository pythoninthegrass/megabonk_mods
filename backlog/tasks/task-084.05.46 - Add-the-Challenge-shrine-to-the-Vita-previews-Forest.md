---
id: TASK-084.05.46
title: Add the Challenge shrine to the Vita preview's Forest
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:46Z'
updated_date: '2027-01-02T02:03:52Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.44
  - TASK-084.05.41
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 7000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Challenge shrine is missing because the preview had no elites and no credit-card summoner. TASK-084.05.41 adds both.

**Already known** (docs/vita-offline.md, "Pressed shrines")
- It is one of the kinds in the 14 pressed-shrine draws a stage. Its draw already happens and leaves nothing, so filling it in must not change the other shrines' counts.
- Using it starts a wave of enemies, half of the time elites. Killing the wave gives a free chest.
- Native entry points: `InteractableShrineChallenge.Interact` 0x4CE250, `EnemyDied` 0x4CDFE0, and the `ChallengeSummoner` class.

**Still to establish**: the wave's credits, size and timing, where it spawns, what happens if the stage ends first, and where the chest appears.

**Decided, do not reopen**
- Forest only for now. Desert and Graveyard keep leaving nothing.
- Add it as another altar kind beside the existing ones (`ALTAR_NAMES` in `harness.c`, `combat_nearby_altar`), with the same post look in its own color.
- Reuse the spawning economy from TASK-084.05.41 and the existing free-chest code. Do not write a second summoner.

Establish unknown PC values from the pinned build's native code or a measured PC run, and record the source. If sources disagree or a value cannot be found, stop and ask instead of guessing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The wave, elite chance and reward rules are recorded with their source from the pinned build
- [ ] #2 Host fixtures are written red first and stay green under ASan and UBSan
- [ ] #3 Fixtures cover the normal and elite wave, the chest after the last kill and not before, one use per shrine, and unchanged counts for the other shrines
- [ ] #4 Harness interact accepts challenge as a type and state reports the wave's remaining enemies
- [ ] #5 The Forest-only, combat, profile and benchmark builds are unchanged
- [ ] #6 A patched Vita3K run on a scratch profile shows it working, with harness-assisted steps labeled
- [ ] #7 docs/vita-offline.md describes the new behavior and lists any remaining difference from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
