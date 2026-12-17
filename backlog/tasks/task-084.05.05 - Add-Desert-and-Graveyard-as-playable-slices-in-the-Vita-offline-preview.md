---
id: TASK-084.05.05
title: Add Desert and Graveyard as playable slices in the Vita offline preview
status: In Progress
assignee: []
created_date: '2026-12-17 02:32'
updated_date: '2026-12-17 03:02'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.03
parent_task_id: TASK-084.05
priority: medium
ordinal: 392000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Extend the offline preview (MBVK00009) beyond Forest with Desert, then Graveyard, as separate progression slices: own geometry, stage transitions with carry-over, enemy pools and timelines, boss, and unlock gates. Stage, boss and gate behavior must be confirmed against the pinned build (Steam build 21750826, GameAssembly SHA-256 4350A7AE...3D9E, dump v1.0.69) through serialized fields, dump.cs signatures or native disassembly at resolved RVAs before it is implemented; the wiki and OpenBonk are cross-checks only. Desert is a ProceduralMesh map, unlike the tile-grid Forest generator in vita/combat/forest.c, so its generator needs and the graybox approach are decided with the maintainer before geometry work. Presentation-only actor sizes in vita/combat/actor_scale.c stay independent of movement, hitboxes, ranges and spawning. Game-derived art, dumps, saves, screenshots and evidence stay in ignored .tools/.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Desert and Graveyard stage generation, enemy pools, timelines and bosses are recorded in the task notes with ids and values pinned to the pinned build, each marked measured or estimated.
- [ ] #2 Host fixtures cover the stock unlock predicates with positive and negative cases: Forest Tier 1-3 and Desert Tier 1-3 prior-tier gates, Desert via CL4NK entering Forest stage 2 on Tier 2, Graveyard via the Desert Tier 2 Calcium grave/statue encounter.
- [ ] #3 Desert Tiers 1-3 play as 1-3 stages with their own geometry, pool and timeline, stage-to-stage carry-over, boss, and a saved clear versus defeat result, covered by host fixtures written red first.
- [ ] #4 Graveyard plays as one stage with Tier 3 scaling and its boss, with host fixtures for load, boss and clear versus defeat saves.
- [ ] #5 The extended save record keeps legacy MFR1/MFR2 records readable and persists Desert and Graveyard flags; cross-load fixtures pass.
- [ ] #6 A played route on normal controller input in patched Vita3K with an isolated profile reaches Desert and Graveyard, with relaunch save evidence kept in .tools/.
- [ ] #7 docs/vita-offline.md is updated, task vita:offline:desktop and task check pass.
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
2026-12-16 research pass 1 (data checkout game_data.json at the pinned snapshot plus dump v1.0.69; static reads, nothing played yet). MEASURED from serialized data: map order Desert (unlockOrder 1, ProceduralMesh, 3 stages), Forest (0, Tiles, 3 stages), Graveyard (2, Tiles, 1 stage); all stageDuration 600 on the map row. Desert stage timelines: stage time 600/540/480 s, start enemy Mummy, check interval 60 s; events per stage are miniboss (Golem, Pig), swarm Mummy, swarm Scorpion, miniboss (Golem, Pig) at minutes 3/4/7/8, 2/3/6/7 and 1.5/2.5/4/5; stage miniboss pool MinibossGolemSand and MinibossScorpion. Desert procedural mesh: noise scale 40, 2 octaves, persistance 0.5, lacunarity 3.0, seed 257 on stage 3 (proceduralMapScale 1.0/1.1/1.2 for stages 1-3); MapGenerator.GenerateMap(MapData, StageData, seed=105) RVA 0x509EA0, GeneratePerlinNoiseMap RVA 0x50A1F0. Graveyard (Tiles): one stage, 960 s, start enemy Ghost, 8 events (miniboss at 3/7/10/13 min with empty enemy lists, swarms Ghost 4, GreaterGhost 8, GhostPurple 11, GhostRed 14), miniboss pool CalciumDad and Ghostham, grid size 19, scale 20, tileWidth 2, tileHeight 1, scaledTileWidth 40, scaledTileHeight 20, Gaussian bias. Gates MEASURED from the quest table: a_desert 'Teleport to the 2nd stage on Forest Tier 2 as CL4NK' rewards Map Desert; a_graveyard 'As Calcium on Desert Tier 2, summon and defeat the undead boss' rewards Map Graveyard. InteractableDesertGrave (TypeDefIndex 4763, Interact RVA 0x4C9770, SpawnEnemy RVA 0x4C9D10, OnEnemyDied RVA 0x4C9960) holds an EnemyData, speed and size multipliers; which EnemyData the prefab serializes is NOT yet read. NOT yet confirmed: the Desert and Graveyard stage-boss pool, what the grave summons and whether that is the a_graveyard completion trigger, Spooky Steve at the crypt, whether Desert stages carry per-map shrines/spawn objects that matter, and Desert tier-gate behavior beyond the generic prior-tier rule. Qwen is extracting enemy rows to .tools/desert-graveyard/enemies.md as a mechanical table.

2026-12-16 maintainer confirmation (not independently measured yet): InteractableDesertGrave summons a miniboss like Calcium's dad, and defeating it awards a key. Whether the key and that kill complete a_graveyard is still to be read from the pinned build. Decisions: Desert geometry uses option B (Forest tile grid as a graybox, tuned toward Desert) first; the stock heightmap generator stays an open follow-up. Red gate fixtures come first.

2026-12-16 maintainer confirmation (unmeasured): the a_graveyard 'As Calcium' text is an in-game joke, so any character completes the Desert Tier 2 grave encounter; the keys the grave miniboss drops unlock the mausoleum that leads to the final boss. The preview models the gate with a character-independent predicate (fixture red first, then green). The key's exact use in the pinned build, and whether the mausoleum belongs to Desert or Graveyard, are still to be read from native code.
<!-- SECTION:NOTES:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
- [ ] #5 Desert and Graveyard actor scale measured on the PC under TASK-084.05.04's method; its acceptance criteria are left for the maintainer to check
<!-- DOD:END -->
