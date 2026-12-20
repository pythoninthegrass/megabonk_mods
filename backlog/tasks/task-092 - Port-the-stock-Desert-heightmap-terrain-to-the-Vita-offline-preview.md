---
id: TASK-092
title: Port the stock Desert heightmap terrain to the Vita offline preview
status: To Do
assignee: []
created_date: '2026-12-20 01:13'
updated_date: '2026-12-20 01:47'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
parent_task_id: TASK-084.05
priority: medium
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Desert currently runs on the Forest tile grid with a higher ramp chance and a sand palette. The stock map is MapGenerator.GenerateMap (RVA 0x509EA0) over GeneratePerlinNoiseMap (0x50A1F0): noise scale 100/100/40 (stages 1 to 3), 2 octaves, persistance 0.4/0.4/0.5, lacunarity 3.0, per-stage scale 1.0/1.1/1.2, a terrain mesh 960 times the stage scale units square with relief up to 50.4/55.4/60.5 units. The preview's movement, camera, enemy routing and cell-edge rule all assume tiles, so a heightfield needs its own surface lookup, collision and render path within the Vita CPU projection budget. Game-derived data stays in ignored .tools/.

Measured since the first draft (see docs/vita-offline.md, Desert edge and terrain paragraphs): the generator builds a 241 by 241 vertex grid (mapChunkSize 241), scales the mesh to (4s, 8s, 4s), and each vertex height is heightCurve.Evaluate(noise) times heightMultiplier (11); useFalloff is false on TerrainDesert, so no falloff is applied. The seed is the run's map seed (the asset's own seed field is not read). The height curve is four keys (time, value, tangent in and out): (0.00126, 0.000966, 1.8899), (0.07179, 0.10134, 0.11407), (0.33453, 0.11087, 0.11798), (0.83125, 0.57267, -0.005949), ClampForever, unweighted. Unity's PerlinNoise itself is engine code and is not reproduced or tested yet, so the tolerance against a PC capture (AC2) still needs a way to get matching noise.

Edge behavior, changed from the first draft: the ground ends at 480 times the stage scale, not a fixed 481. Walked live: about 481 on the east, north and south edges and -482 on the west edge of stage 1, and about 577 on stage 3; stage 2's collider extent is 528 (read, not walked). Corners are square (each axis ends at the same limit). There is no wall: a body past the edge falls and is returned to its last grounded position about 2 seconds later, with no damage, and walks off again if the push continues. On the sampled seed a steep rise near x -430 to -455 stopped the walk on part of the west side before the edge, a slope and not a wall.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The generator's height curve, multiplier, falloff and seed use are read from the pinned build and recorded as measured or estimated.
- [ ] #2 A host-tested heightfield reproduces the stock Desert surface for the recorded stage seeds within a stated tolerance against a PC capture.
- [ ] #3 Player movement, enemy routing, jumps and the fall-and-return edge rule run on the heightfield with fixtures written red first; Forest still uses the tile grid unchanged.
- [ ] #4 Desert Tiers 1 to 3 load the heightfield at the stock per-stage scales and stay within the Vita frame budget in Vita3K, with the numbers recorded.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
