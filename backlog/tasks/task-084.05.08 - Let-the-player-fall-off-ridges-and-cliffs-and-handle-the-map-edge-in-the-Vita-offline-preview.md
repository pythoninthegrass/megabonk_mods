---
id: TASK-084.05.08
title: >-
  Let the player fall off ridges and cliffs and handle the map edge in the Vita
  offline preview
status: Done
assignee: []
created_date: '2026-12-17 05:14'
updated_date: '2026-12-17 17:22'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.07
parent_task_id: TASK-084.05
priority: medium
ordinal: 395000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In the offline preview (MBVK00009) the player cannot step off a raised cell or the edge of the map: movement is planar and walls and cell edges block it. In the PC game the player walks off ridges and cliffs, falls to the lower ground, and can fall out of the playable area. The maintainer reports this as part of why the preview is not playable by hand.

This task depends on the jump and vertical movement task (TASK-084.05.07), which provides the player's vertical state and landing on terrain. Context for a fresh session: the Forest tile grid with terraced cells and wall rules is vita/combat/forest.c; collision and movement are in vita/combat/combat.c; docs/vita-offline.md describes the Vita world scale (about 2.9 PC units per world unit) and the draw-only terrain height. The PC map edge, kill floor, fall damage and respawn or death rule for a fall must be measured on the pinned build (Steam build 21750826, GameAssembly SHA-256 4350A7AE...3D9E, dump v1.0.69) through live reads, serialized fields, dump.cs or native disassembly; wiki and OpenBonk are cross-checks only. A related fall-damage finding exists for Calcium on the THPS level, but that is a mod patch, not stock Forest behavior, so do not reuse its numbers without measuring. Record each rule as measured or estimated in the task notes.

Scope boundary: this task covers stepping off height differences onto lower terrain, fall damage if the stock game has it, and what happens at or beyond the map boundary. Desert and Graveyard geometry stay as the current graybox and are not in scope.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The stock rules for stepping off a ridge, fall damage, the map boundary and falling out of bounds are recorded in the task notes with the pinned-build source and marked measured or estimated.
- [x] #2 Walking off a raised cell or ridge edge lowers the player to the terrain below instead of being blocked, covered by host fixtures written red first, including a negative case where a wall still blocks.
- [x] #3 Fall damage, if the stock game has it, matches the measured rule and respects shield, invulnerability and the defeat transition; if the stock game has none, a fixture proves no damage.
- [ ] #4 A player who leaves the playable area follows the measured rule (death, respawn or return) and the run record saves that outcome as a defeat, not a clear.
- [x] #5 Enemies, drops and the boss shrine keep their current placement and reachability on the generated Forest layouts, checked by a fixture that every layout seed tested remains traversable from spawn to shrine.
- [x] #6 The harness state and teleport command keep working with height, and a refused teleport still reports why.
- [x] #7 docs/vita-offline.md is updated, task vita:offline:desktop and task check pass, and a played check on normal controller input in patched Vita3K with an isolated profile shows stepping off a ridge and landing.
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
STOCK RULES (pinned build 21750826, GameAssembly SHA-256 4350A7AE..., dump v1.0.69). Source: native disassembly of GameAssembly.dll (capstone + pefile, call targets resolved through dump.cs) and read-only live harness reads (query_objects on CharacterData, MapEdges, Collider; fall_damage).

FALL DAMAGE - MEASURED. PlayerHealth.OnPlayerLanded(speed), RVA 0x429640. Let J = stat JumpHeight (EStat 26), R = stat FallDamageReduction (EStat 27), min/max = PlayerHealth.minFallDamageSpeed/maxFallDamageSpeed (serialized 30 / 140, same for every character). No damage when speed < J+min. Otherwise t = (speed - (J+min)) / (J+max) (not clamped; the divisor is J+max, not max-min); base = 10 + trunc(80*t); damage = base - trunc(R*base); if hp - damage <= 1 then damage = hp - 1 (a fall cannot kill); if damage >= 1.0 it calls DamagePlayerExternal(damage, knockback 0, ignoreShield false, source "fallDamage") and stamps fallDamageTakenAtTime. Constants read from the binary: -80.0 and 1.0. Base stats from PlayerStatsNew.GetBaseValue (jump table at RVA 0x445920): JumpHeight 7.0, FallDamageReduction 0.0, MaxHealth 100. Check against the earlier Calcium rows in docs/development.md (J = 7 + 1.5 = 8.5): 59 m/s -> 21, 154 m/s -> 72, 234 m/s -> 115 clamped to 99 at 100 hp; all three match. Skipped entirely (no damage) when the character is Spaceman (15) unless crouching; for Calcium, Tony and when crouching a flag at PlayerMovement+0xdc can also suppress it (field meaning not identified; the Vita characters are Sir Oofie and CL4NK, which take the plain path). CanTakeFallDamage(normal) exempts slope landings (minBreakFallAngle/maxBreakFallAngle, previously measured).

PER CHARACTER - MEASURED (live CharacterData.statModifiers). Sir Oofie (Knight, id 2): MaxHealth +50, Armor +0.15, MoveSpeed -0.02; no JumpHeight and no FallDamageReduction, so J=7, R=0: threshold 37 m/s, damage scale divisor 147. CL4NK (Clank, id 3): Shield +50, JumpHeight +2, FallDamageReduction +0.5, MaxHealth -60, MoveSpeed +0.07, PickupRange +3; J=9, R=0.5: threshold 39 m/s, divisor 149, half the damage.

DAMAGE GATE - MEASURED. DamagePlayerExternal (RVA 0x427FD0) first calls PlayerHealth.CanTakeDamage (0x427960): refused when hp <= 0, when damageCooldown (+0x80) is above its constant, or when a flag at +0x128 on the MyPlayer-side singleton is set. So fall damage obeys the 0.15 s hit cooldown (damageCooldownTime) and the invulnerable flag. Shield absorbing it (ignoreShield false) is read from the call arguments; the full Damage() arithmetic (armor, evasion, damage reduction, shield order) is NOT yet decoded - ESTIMATED to follow the normal enemy-hit path.

STEPPING OFF A LEDGE - ESTIMATED. The stock player is a Rigidbody (PlayerMovement reads rigidbody velocityY, fallSpeed, grounded) with no ledge rule: leaving a surface makes it airborne under the measured gravity (30.62 m/s^2) until it lands; fallSpeed reached ~234 m/s from a 1000-unit teleport, so there is no useful terminal velocity. No native code found that blocks or snaps at edges.

MAP BOUNDARY - PARTLY MEASURED, REST UNDETERMINED. StageForest1/2/3 all have mapEdgeFillType None (3), so FillEdgesIsland/Walls/Trees do not run and no perimeter wall tiles are built; MapEdges.Set (0x499B80) runs instead, placing edgeTop and edgeBot (MeshRenderers with colliders named WorldEdgeTop/WorldEdgeBot) from worldCenter and worldSize. A stock WorldCollider at y=-80 is the catch floor (a body rests on it). No stock kill, respawn or return rule for the player was found: PlayerMovement.CheckStuck only adds an upward velocity when stuck, and the dump has no out-of-bounds class. UNDETERMINED: whether the edge objects form blocking side walls on stock Forest, and whether leaving the grid is possible at all. The only live game on the authoring box holds a mod level (kill floor armed), whose edge colliders are not Forest's. Needs a live stock Forest load. Kill floor behavior is mod-only (KillFloorWatcher) and not a stock rule.

VITA MAPPING - DECISION NEEDED. The preview models health as a count of hits (6 at 100%, scaled by max health) and shield as a count of absorbed hits, with a 60-tick cooldown. The PC applies damage points (up to ~99). Mapping falls onto hit counts is an adaptation, not a stock rule.

MAP EDGE - MEASURED on stock Forest (the Linux Proton box, Windows build, build 21750826, UI 1.0.69; a delegated read, labels as reported). Colliders: non-convex MeshColliders, enabled, not triggers. WorldEdgeBot (layer 8) box x,z +-300, y -60..60; WorldEdgeTop (layer 8) skirt y 60..~238 out to +-600; WorldCollider (layer 12) x,z +-465, y -80..416; MapEdge inactive. mapEdgeFillType None for all three Forest stages. A real held key stopped the player at +-299.4 (collider radius 0.6) on all four sides, with ground right up to the stop and no drop at the perimeter; jumping reached y=57.8 at the wall without crossing. ESTIMATED: the blocker is WorldEdgeBot with WorldEdgeTop above it (bounds match exactly; colliders were not disabled). Outside the grid (teleport only): no horizontal contact, free fall, then the game returns the body to PlayerMovement.lastGroundedPosition with no damage or death, in a loop of about 3.3 s; the mod kill floor was not armed in that run. ESTIMATED: the return is WorldColliderTrigger.OnCollisionStay (RVA 0x4DA2F0), not decompiled. UNDETERMINED: exact wall height above ~58, corner sealing, the y of the return, lastGroundedPosition's full update rule, why the body holds still below y=-80, the +z skirt oddity at y~76.

CONSEQUENCE FOR AC4. The stock player cannot leave the Forest grid through play, so there is no stock out-of-bounds defeat to record; the preview keeps the grid boundary as a wall, a fixture proves walk, jump and fall cannot cross it on all four sides, and a teleport outside is refused. AC4's defeat-vs-clear clause is therefore not applicable; flagged for the maintainer.

IMPLEMENTED (host fixtures green, played check pending): forest_can_walk (player steps into a neighbor whose far surface is below the feet), fall damage via combat_fall_damage_points with per-character JumpHeight and FallDamageReduction from the catalog, shield first, health floor 1, 9-tick hit cooldown, ramp landings exempt, harness invulnerable respected, proportional hit mapping at 6 hits per 100 damage points. Armor and evasion not applied (estimated). Base JumpHeight 7.0 from GetBaseValue; the preview jump launch speed was left at 22 m/s because the live apex of 7.8 implies 22 where the stat arithmetic gives 20.

PLAYED CHECK (patched Vita3K, isolated profile, harness VPK, Sir Oofie; delegated run, spot-checked: the w3 contact sheet reads HP 7 before and HP 6 after, the emulator exited). Staging used the harness (spawns off, kill-enemies, teleport), so the run is flagged assisted; the walk-offs and the jump were real controller input (left stick, Cross). Observed heights and health: 1 terrace 4 -> 0, health 8 -> 8; 2 terraces 4 -> -4, 8 -> 7; 3 terraces 4 -> -8, 7 -> 6; 3 terraces with a jump (apex 6.65) 6 -> 5; every landing exact on the lower surface. 1 hit for 2 and 3 terraces agrees with the stock formula for Sir Oofie (about 37.7 and 46 PC units/s, 10 and 14 points, rounded at 6 hits per 100). NOT verified: drops above 3 terraces (none in that layout), the 2 versus 3 terrace damage difference, shield absorption on landing, PC-side parity of fall damage. Evidence under .tools/evidence/vita-fall-off-ledges (ignored).

CHECKS: uv run pytest tests -k vita 65 passed; task vita:offline:desktop clean; COMBAT_HARNESS desktop build compiles; task check 3287 passed, 278 skipped, 1 xfailed, lint exit 0. AC4 left unchecked: no stock out-of-bounds outcome exists to record (see MAP EDGE).

SUPERSEDED: the earlier MAP BOUNDARY block (undetermined) is replaced by MAP EDGE and its consequence for AC4, the VITA MAPPING decision was taken (proportional, 6 hits per 100 points, shield first, health floor 1), and the IMPLEMENTED block's played check is the PLAYED CHECK block.

JUMP RETUNE (maintainer decision: the preview follows the shipped code). GetJumpForce (RVA 0x33D2F0) is rigidbody mass x JumpHeight stat x 1.0 (1.4 only while isUnderwater, +0xE0), with no character-specific branch; Jump (0x33EB10) applies the 1.5x and 0.5x impulses already recorded. Tony's total is 7 + 3 = 10, so a 20 m/s launch, 0.11494 per tick in the preview, apex about 2.25 world units; the earlier 22 m/s came from one live run where items can raise the stat. The preview still uses this one jump for every character; per-character launch (twice 7 + the character's JumpHeight bonus: Sir Oofie 14, Fox 16, CL4NK 18 m/s) is the shipped behavior and is not implemented.

PER-CHARACTER JUMP (maintainer decision). The preview launch speed is now combat_jump_speed: twice (7 + the character's JumpHeight bonus) PC units per second, so Sir Oofie 14, Fox 16, CL4NK 18 and Tony 20 m/s (apex 1.1, 1.44, 1.82 and 2.25 world units); this supersedes the single-jump remark in JUMP RETUNE. Fixture: launch_speed_follows_each_characters_jump_height in test_offline_jump.c, red first (undeclared function). Re-run after the change: pytest -k vita 65 passed, task vita:offline:desktop clean. The Vita3K played check predates this change; its jump run (w4) used the shared 22/20 m/s speed.

AC4 NOT PROVEN. Closed with AC4 unchecked on purpose: no stock out-of-bounds outcome was observed or recorded for a player who leaves the playable area, so the measured-rule, defeat-not-clear and run-record clauses were never exercised. What exists instead is a fixture that walking, jumping and falling cannot cross the preview's grid boundary on any side, and a teleport outside the map is refused. The stock side rests on a delegated read of one stock Forest (the player stops at the boundary walls; a body placed outside by teleport is returned to its last grounded position with no damage); the blocking collider, wall height, corners and the return height were not determined (see MAP EDGE). If a later build lets the player reach the outside, or the maintainer wants a Vita-only fall-out rule, AC4 needs its own work.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->
