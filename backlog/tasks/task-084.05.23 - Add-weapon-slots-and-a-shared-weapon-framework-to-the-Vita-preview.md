---
id: TASK-084.05.23
title: Add weapon slots and a shared weapon framework to the Vita preview
status: To Do
assignee: []
created_date: '2026-12-27T21:22:12Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.13
  - TASK-084.05.16
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 417000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A run has only the character's starting weapon, and every weapon except the Sword behaves as a homing, bouncing dagger, so the Firestaff has no burst or burn and the Revolver is not a gun. The other 26 weapons, and the characters that start with them, depend on a framework with slots and per-weapon behavior. Behavior is readable from the pinned build and OpenBonk, which is a reconstruction and needs checking against native code.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A run has two weapon slots, or four with the shop upgrade, and level-up offers include unowned weapons while a slot is free
- [ ] #2 Sword, Firestaff, Revolver and Wireless Dagger run through the framework with their own behavior, including the Firestaff burst and burn and straight Revolver shots
- [ ] #3 Each weapon's behavior fixtures cite the native or OpenBonk source
- [ ] #4 A host stress fixture with four weapons and 240 enemies records tick time
- [ ] #5 A short patched Vita3K check plays a run with two weapons
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
