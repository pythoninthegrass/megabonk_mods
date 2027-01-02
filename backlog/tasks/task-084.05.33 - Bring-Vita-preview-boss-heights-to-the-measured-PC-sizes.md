---
id: TASK-084.05.33
title: Bring Vita preview boss heights to the measured PC sizes
status: In Progress
assignee: []
created_date: '2026-12-29T06:30:11Z'
updated_date: '2027-01-02T02:01:15Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: low
type: enhancement
ordinal: 11000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The stage and final-arena bosses share one height of 3.75 times the player, against PC measurements of 4.5 (Lil Bark), 5.7 (Pharaoh) and 4.7 (Ghost King, estimated). The minibosses take the same reduction factor.

The reduction was deliberate: at the preview's start pitch of 20 a PC-sized boss puts its head above the frame at the PC separation, and even 3.75 crops when the boss stands on a terrace above the player. The maintainer has since decided to draw bosses at PC size and accept that they crop at the top of the frame. The camera does not change. The existing fixture requires the shared boss to stay uncropped, so that requirement is superseded. EntStage3's PC size has not been measured.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Each boss draws at its measured PC height and the camera is unchanged, with cropping at the top of the frame accepted
- [ ] #2 Minibosses draw at their measured PC heights without a graybox box reaching the near plane whole
- [ ] #3 Actor scale fixtures are updated red first and replace the uncropped-boss requirement
- [ ] #4 A patched Vita3K frame of each boss with art staged is checked and docs/vita-offline.md records the cropping
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
