---
id: DRAFT-004
title: Port the stock Desert heightmap terrain to the Vita offline preview
status: Draft
assignee: []
created_date: '2026-12-20 01:13'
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
Desert currently runs on the Forest tile grid with a higher ramp chance and a sand palette. The stock map is MapGenerator.GenerateMap (RVA 0x509EA0) over GeneratePerlinNoiseMap (0x50A1F0): noise scale 40, 2 octaves, persistence 0.5, lacunarity 3.0, per-stage scale 1.0/1.1/1.2, a terrain mesh about 960 units square with relief up to about 50 units. The preview's movement, camera, enemy routing and cell-edge rule all assume tiles, so a heightfield needs its own surface lookup, collision and render path within the Vita CPU projection budget. Read the height curve, multiplier and falloff from native code first. Measured edge behavior to reproduce: ground ends at about 481 units, no wall, a body past it falls and is returned to its last grounded position every 2 to 3 seconds with no damage. Game-derived data stays in ignored .tools/.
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
