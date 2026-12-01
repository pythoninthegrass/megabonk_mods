---
id: TASK-086.03.19
title: Lift the level's key light to the KF2 Mountain Pass tone
status: To Do
assignee: []
created_date: '2026-12-01T16:55:00Z'
labels:
  - kf1
  - lighting
dependencies: []
references:
  - tools/kf2_mountain_pass_frames/
  - .tools/kf1/lighting/
  - scripts/kf1_lighting.py
documentation:
  - docs/kf1-mountain-pass.md
modified_files:
  - scripts/kf1_lighting.py
  - tests/test_kf1_lighting.py
  - docs/kf1-mountain-pass.md
  - src/MegabonkLevels.Mod/harness_command.cs
  - scripts/run.py
parent_task_id: TASK-086.03
priority: medium
type: feature
ordinal: 341000
---

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The KF2 walk-through frames carry a recorded tone target: mean luma, p5, p50, p95, share of pixels below luma 24 and above 160, and saturation, measured over the lower frame band with the HUD band dropped
- [ ] #2 A development harness verb sets the KF1 material key-light properties at runtime, so probe captures need no pack rebuild
- [ ] #3 The ambient floor, sun strength and shadowed share are chosen by measuring probe captures against the KF2 target rather than by eye
- [ ] #4 The chosen constants are asserted in tests, and the pose-by-pose tone comparison against both references is documented
- [ ] #5 The custom zone fog, its color and its range are unchanged by this task
- [ ] #6 Stock materials and stock maps are unaffected
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
