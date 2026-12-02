---
id: TASK-086.03.19
title: Lift the level's key light to the KF2 Mountain Pass tone
status: To Do
assignee: []
created_date: '2026-12-01T16:55:00Z'
updated_date: '2026-12-02T06:49:00Z'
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
- [x] #1 The KF2 walk-through frames carry a recorded tone target: mean luma, p5, p50, p95, share of pixels below luma 24 and above 160, and saturation, measured over the lower frame band with the HUD band dropped
- [x] #2 A development harness verb sets the KF1 material key-light properties at runtime, so probe captures need no pack rebuild
- [ ] #3 The ambient floor, sun strength and shadowed share are chosen by measuring probe captures against the KF2 target rather than by eye
- [x] #4 The chosen constants are asserted in tests, and the pose-by-pose tone comparison against both references is documented
- [x] #5 The custom zone fog, its color and its range are unchanged by this task
- [x] #6 Stock materials and stock maps are unaffected
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Comments

<!-- COMMENTS:BEGIN -->
created: 2026-12-01T19:18:00Z

---

Re-measured against the current build: six poses, editor mode off, `.tools/kf1/lighting/kf1shader-weights/`, with a repeat capture agreeing to 0.001 on every ratio. The KF2 target re-derived from `tools/kf2_mountain_pass_frames/` reproduces `KF2_TONE_TARGET` to 0.3 on every statistic over 114 frames, so the constant is not stale.

---

created: 2026-12-01T19:18:00Z

---

Against that target the port scores 68.5 and KF1's own frames 61.4. In the world band the port's median luma is 57.1 where KF2 sits at 47.3 and KF1 native at 46.6; 0.6% of the port's pixels fall under luma 24 against KF2's 13.5%; saturation is 22.8 against 47.5. Three poses are at parity or below (`lake` +0.1, `trader` -1.5, `road` -6.5) and three are 18 to 32 luma hot (`interior`, `spawn`, `exterior`), and all three hot poses are ground where the original's lightmass bake holds a shadow pool - luma 27 to 30 under the wreck against the port's 58 to 71.

---

created: 2026-12-01T19:18:00Z

---

So lifting the key light moves the level away from both references, not toward them: the port is already 11 luma above KF2's mean and 11 above KF1's. The constants stand, and AC3 stays open because the valley-floor fog will move the tone again. The fog's own cost is local: within eight RGB units of the world fog color sits 0.2 to 7.9% of the port's world band, deleting those pixels shifts the median by at most 2.0 luma and raises `interior`, and the on-fog pixels are desaturated. Thinning the fog would take depth and leave exposure as it is.

---

created: 2026-12-02T06:49:00Z

---

Manual Mountain Pass playtest: the playable area still looks too dark, and brightness and saturation differ from both KF1 and KF2. Both reference games also show patches of sun through the clouds that break up the lighting. During the existing tone comparison, check the localized sunlit patches separately from the aggregate luma and saturation metrics.

---
<!-- COMMENTS:END -->
