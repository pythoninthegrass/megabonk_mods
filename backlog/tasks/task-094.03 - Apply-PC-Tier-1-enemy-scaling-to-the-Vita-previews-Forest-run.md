---
id: TASK-094.03
title: Apply PC Tier 1 enemy scaling to the Vita preview's Forest run
status: In Progress
assignee: []
created_date: '2027-01-02T01:55:35Z'
updated_date: '2027-01-02T02:01:14Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.41
  - TASK-084.05.44
references:
  - TASK-094.02
  - TASK-084.05.41
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-094
priority: high
type: feature
ordinal: 3000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Split out of TASK-094.02 by the owner, who lifted its "wait for full parity" gate for Forest Tier 1 only. Third task of the Forest Tier 1 slice, after TASK-084.05.41.

The preview uses unscaled base stats, so Forest Tier 1 enemies and the stage boss differ from the PC in health, damage and speed, and do not get harder during a run.

**Already known** (static reading of the pinned GameAssembly; RVAs are in TASK-094.02). Tier 1 has one stage, index 0, where the per-stage additions are 0. The preview has no Difficulty stat, so that term is 0. That leaves:
- Health: base x 0.8 x (1 + time term), then elite and boss factors. The extra x2.5 and x5 boss factors apply only to later stages.
- Damage: base x 0.75 x (1 + time term), elite x1.5.
- Speed: base x 0.85 x (1 + time term), then a cap.

**Still to establish**: the time terms in `CombatScaling` (health RVA 0x46F6B0, damage 0x46F320, speed 0x46FAB0), the speed cap, the elite and boss health factors, and whether the PC keeps fractional health. The last one matters because a Goblin becomes 5.6 HP and the preview stores enemy HP as an unsigned integer.

**Where it goes in `vita/combat/combat.c`**: spawn HP comes from `ENEMY_BASE`, `TIMELINE_MINIBOSS_STATS` and `boss_hp`; hit damage from `contact_damage`. Put the scaling in one function per stat that every path calls. Forest's boss walks at a graybox speed today; give it Ent1's table speed, scaled.

**Live check.** Use the PC harness on a disposable profile, never a real save: `load` with map 1, tier 0 and a seed; `invulnerable`; `spawn_enemy`; then `query_objects Enemy`. `perf timescale` reaches later run times sooner. A wanted value may not be readable this way; say so instead of inferring it. On the Vita, the `enemies` command from TASK-084.05.44 reads the scaled values back.

**Decided, do not reopen**: only Forest Tier 1 changes. Forest Tiers 2 and 3, Desert and Graveyard stay with TASK-094.02. If Tier 1 turns out unwinnable with the correct numbers, report it to the owner; do not tune the numbers.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The Tier 1 health, damage and speed factors, the time-based terms, the speed cap and the elite and boss factors are confirmed from the pinned build's native code, with the source of each recorded in docs/vita-offline.md
- [ ] #2 Live PC readings of at least one ordinary Forest enemy and the Forest Tier 1 boss, at two or more run times, are compared with the formulas on a disposable profile, and any value that could not be read live is listed as such
- [ ] #3 Host fixtures written red first cover ordinary, elite and boss health, damage and speed at the start of a Forest Tier 1 run and at later run times
- [ ] #4 Forest Tier 1 enemies and the stage boss in the offline preview use the scaled values
- [ ] #5 Forest Tiers 2 and 3, Desert, Graveyard, and the Forest-only, combat, profile and benchmark builds keep their current enemy stats
- [ ] #6 A patched Vita3K run on a scratch profile plays Forest Tier 1 through the stage boss with the scaled values, with any harness-assisted step labeled
- [ ] #7 docs/vita-offline.md states the Forest Tier 1 formulas and which tiers and maps still use unscaled stats
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
