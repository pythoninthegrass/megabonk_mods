---
id: TASK-086.03.15
title: Hide the stock sea planes on the Mountain Pass level
status: To Do
assignee: []
created_date: '2026-11-30T23:20:00Z'
labels:
  - kf1
  - level
dependencies:
  - TASK-086.03.14
parent_task_id: TASK-086.03
priority: medium
ordinal: 319000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The game's own sea planes (Water at Y -129, half-width 25000 m; Water and Underwater at Y 6, half-width 2952 m) are part of the stock scene and show as a flat cyan band under the horizon in the six Mountain Pass poses wherever the KF1 terrain sits lower than they do. The mod does not hide them on a custom level, so this needs a mod-side change scoped to levels that declare the kf1 pack (or a level flag), with stock maps and the HUD unchanged. Found while measuring the sky dome; see docs/kf1-mountain-pass.md, "Outstanding differences by view under the KF1 shader".
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Sea planes are hidden on the Mountain Pass level only, with a failing test written first for the scoping rule.
- [ ] #2 A stock map renders its water unchanged with the rebuilt mod (shader-report or material-dump and a captured frame as evidence).
- [ ] #3 The six poses are re-shot with editor mode off and the cyan band under the horizon is gone; the upper and middle region luma and mean color are re-measured against the guest-native frames.
- [ ] #4 docs/kf1-mountain-pass.md drops the sea-plane gap and records the mechanism; no ripped assets, bundles or screenshots are committed.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
