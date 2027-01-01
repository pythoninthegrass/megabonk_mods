---
id: TASK-084.05.25
title: Use the PC contact-damage cadence in the Vita preview
status: Done
assignee: []
created_date: '2026-12-28T06:22:47Z'
updated_date: '2027-01-01T20:14:20Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.15
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: medium
type: enhancement
ordinal: 419000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview lets contact damage hit the player once per second in total. The pinned v1.0.69 build instead gives each enemy its own 0.3 s attack cooldown (MyPlayer constructor, RVA 0x4B78F0, applied in OnCollisionStay, RVA 0x4B5280), and PlayerHealth.Damage (RVA 0x428220) refuses a hit only during a short shared window after an "Enemy" source hit (0.15 s set, refused while more than 0.1 s remains). A crowd is therefore much more dangerous on PC. With health and damage now in PC units, adopting the cadence raises difficulty sharply, so the maintainer needs to see the effect before it is accepted.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Host fixtures show each touching enemy hits on its own 0.3 s cooldown, a damaging hit blocks all contact for the observed 0.18 s with the native shared window applied to every damage source, and refused hits still use the enemy's cooldown
- [x] #2 The effect on survival time per playable character is measured and accepted by the maintainer
- [x] #3 Forest-only, combat, profile and benchmark builds keep their behavior
- [x] #4 docs/vita-offline.md describes the cadence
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
1. Work in a dedicated worktree on feat/vita-contact-cadence from main (84cf450).
2. Establish from the pinned v1.0.69 build: cooldown start and reset, the shared window's sources, interaction with shield, armor, evasion and on-hit effects, boss and projectile differences, and pause behavior. Report a table with sources. Stop and ask if the build contradicts the description or a value cannot be established. (Done; waiting on the maintainer, see notes.)
3. Write failing host fixtures first: single-enemy cadence, several touching enemies, window edges at the preview tick rate, refused hits, pooled enemy reuse, lethal hit, and unchanged Forest-only, combat, profile and benchmark behavior. State tick rounding and its error. No save format change.
4. Implement the smallest change that passes.
5. Measure survival time per playable character before and after with the same seeds and scripted behavior; show the numbers and wait for acceptance without tuning.
6. Verify with focused tests, vita:offline:desktop, vita:forest:desktop, vita:combat:desktop, vita:offline, a patched Vita3K crowd check on a scratch profile (harness build) and task check. PCH-2000 stays deferred.
7. Update docs/vita-offline.md, record results here, commit on the branch; merge and push wait for review.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Static findings from the pinned GameAssembly.dll (SHA-256 4350a7ae...3d9e), before any code or test change. Work is stopped for a maintainer decision because the build contradicts the description.

- MyPlayer..ctor 0x4B78F0: enemyAttackCooldown = 0.3.
- MyPlayer.OnCollisionStay 0x4B5280: gates are teleporting, MyTime.paused and the Enemy layer. The cooldown is keyed by the enemy GameObject, allowed when stored time <= MyTime.time, and stamped before DamagePlayer, so a refused or evaded hit still consumes it. Only expiry removes an entry (no reset on leaving contact or pool reuse).
- PlayerHealth.CanTakeDamage 0x427960 and Damage 0x428220: refused while damageCooldown > 0.1, before evasion, retaliation or shield. Only damageSource "Enemy" sets it, to 0.15 * DamageCooldownMultiplier (base 1, PlayerStatsNew.GetBaseValue 0x445920), after a hit that was not evaded. It refuses every source. Tick 0x429D60 subtracts MyTime.fixedDeltaTime.
- MyPlayer.OnDamage 0x4B5950 (subscribed in TryInit): any damaging hit with knockback > 0 calls Physics.IgnoreLayerCollision(Player, Enemy) for 0.15 s, restored by FixedUpdate 0x4B4F20. EnemyData.GetKnockback 0x383BE0 returns 3 for every enemy, so every damaging contact hit blocks all contact for 0.15 s. Enemy projectiles and area attacks that pass knockback > 0 do the same.
- Pause: MyTime.Pause 0x3E5B20 sets Physics simulationMode to Script and fixedDeltaTime reads 0, so both timers freeze. TimeManager fixed timestep is 0.02 s.
- Not established statically (engine behavior): whether the other OnCollisionStay callbacks of the same physics step still fire after the layer is ignored, and the Enter-before-Stay delay when collisions are restored.

OpenBonk differs from native in one place: native CanTakeDamage and OnCollisionStay test isTeleporting, and the isInvincible flag set by OnDamage is not read there; the layer ignore is what blocks contact.

Maintainer decision (2027-01-01): port the build's behavior (per-enemy cooldown consumed on refused hits, shared window, 0.15 s contact block after a damaging hit) and reword criterion 1 to match. Confirm the same-step callback behavior on a PC install by logging hit times before implementing. Player knockback on hit is out of scope, tracked as TASK-084.05.38.

PC measurement (pinned build under Wine, about 115 fps, temporary logging plugin since removed; 20 spawned enemies made unkillable, player body pinned and health topped up; logs in .tools/evidence/vita-contact-cadence/). Confirmed: after the first hit of a physics step, other touching enemies still get their callback, are refused and lose their cooldown (223 refused attempts in 815, none applied). Evaded hits open no window and no block. The block is longer than its 0.15 s constant: the next contact callback follows a damaging hit by 0.18 s (9 physics steps) in 572 of 585 cases, the rest 0.08 to 0.16 s. A dense crowd landed 5.5 hits per second. Open question: 9 preview ticks (the constant) or 11 (the observed 0.18 s).

Maintainer decision (2027-01-01): the preview's contact block is the observed 0.18 s (11 ticks at 60 Hz), not the 0.15 s constant.

Implemented on feat/vita-contact-cadence (offline build only): 18 tick cooldown per enemy slot, 9 tick window refusing while over 6 ticks, 11 tick contact block. Falls no longer start their own cooldown. No save format change. PC rounding: 0.3 s = 18 ticks exact; block 11 ticks = 0.183 s vs observed 0.18 s; window opens after 0.05 s vs 0.06 s on PC.

Verified: focused host fixtures, vita:offline:desktop, vita:forest:desktop, vita:combat:desktop, vita:offline, task check, and a patched Vita3K crowd run on a scratch harness profile. PCH-2000 deferred.

Survival seconds, median before -> after (200 seeds each, host build, cap 1200 s; behaviors stand / circle / flee). Forest: Sir Oofie 38.7->21.2, 350.9->197.4, 47.5->37.4; Fox 8.5->4.1, 140.9->128.7, 36.0->24.6; CL4NK 4.1->2.5, 661.2->614.2, 149.5->89.2. Desert: Sir Oofie 187.1->184.4, 1200->1200, 1200->1200; Fox 16.3->5.3, 210.1->210.1, 665.7->647.5; CL4NK 6.3->3.9, 654.5->654.0, 1199.8->1067.8. Nothing was tuned. Driver and CSVs are in .tools/evidence/vita-contact-cadence/. Criterion 2 waits for the maintainer's acceptance.

Noticed, unchanged: on PC an evaded hit still runs Retaliate, while the preview returns before it.

The maintainer accepted the measured survival effect (2027-01-01).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The Vita offline preview uses the PC contact-damage cadence: each enemy attacks on its own 0.3 s cooldown, a damaging hit blocks contact for 0.18 s, and the shared window refuses every source. Other builds and the save format are unchanged. The maintainer accepted the survival effect. Player knockback is tracked as TASK-084.05.38. Awaiting review; not merged or pushed.
<!-- SECTION:FINAL_SUMMARY:END -->
