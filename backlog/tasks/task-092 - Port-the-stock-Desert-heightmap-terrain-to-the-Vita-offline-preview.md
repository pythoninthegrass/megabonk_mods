---
id: TASK-092
title: Port the stock Desert heightmap terrain to the Vita offline preview
status: Done
assignee: []
created_date: '2026-12-20T01:13:00Z'
updated_date: '2026-12-27T04:04:37Z'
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
- [x] #1 The generator's height curve, multiplier, falloff and seed use are read from the pinned build and recorded as measured or estimated.
- [x] #2 A host-tested heightfield reproduces the stock Desert surface for the recorded stage seeds within a stated tolerance against a PC capture.
- [x] #3 Player movement, enemy routing, jumps and the fall-and-return edge rule run on the heightfield with fixtures written red first; Forest still uses the tile grid unchanged.
- [x] #4 Desert Tiers 1 to 3 load the heightfield at the stock per-stage scales and stay within the Vita frame budget in Vita3K, with the numbers recorded.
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
Gate first: no movement or render work until a host implementation matches the stock surface.

1. Read the exact algorithm from the pinned build (21750826): Noise.GenerateNoiseMap (GameAssembly RVA 0x51CED0), ConsistentRandom.Next (0x4F8790), MeshGenerator.GenerateTerrainMesh (0x51C920), and the native PerlinNoise behind UnityEngine.Mathf in UnityPlayer.dll.
2. Capture. Add an opt-in dump to the existing terrain seed measurement (MEGABONK_DEV + MEGABONK_DEV_TERRAIN_SEED) that writes the noise grid passed to GenerateTerrainMesh and the final mesh vertices to files in the game folder. TDD on the pure format code. Run it in an APFS clone of the Wine prefix with Saves removed and the Steam stub; hash every real save file before and after. Seeds: at least two fitting seeds and one held out until the implementation is frozen, on stages 1 to 3 (MEGABONK_DEV_STAGE_OVERRIDE, currentStage checked). Outputs stay under ignored .tools/task092/.
3. Host reproduction: C heightfield generator (vita/combat/desert.c). Compare all 241x241 vertices per capture; report max and mean error in noise units and mesh units. Tolerance target stated before the held-out run: float-rounding level (max error <= 0.001 mesh units). If it does not match, stop and report with options. No approximate surface or baked capture without approval. No PC values committed without asking.
4. List what movement, jumps, fall damage, enemy routing, spawning, camera and renderer need on a heightfield; record it here before changing them.
5. Fixtures red first: surface lookup, grounding and slopes, jump and landing, edge fall-and-return (about 2 s, no damage), enemy routing, spawning, encounter placement and chain completion. Forest unchanged, shown by the existing fixtures. Graveyard unchanged.
6. Renderer within the CPU projection budget; frame time for Tiers 1 to 3 (mean and worst) in an isolated Vita3K profile against the docs/vita-combat.md bounds.
7. task check, desktop build, both VPK builds, docs/vita-offline.md, evidence and criteria.

Scope check after step 3: if steps 4 to 6 are too large for one task, propose subtasks and ask before creating them.

Step 4, what each system needs on a heightfield (Vita units are PC / 2.9, Vita z = -PC z, origin at the map center; extent is +/-480*s PC).

- Surface: triangle interpolation with the game's diagonal; slope from the triangle normal.
- Movement: a step is refused when the target surface is more than the step length above the feet (45 degrees, PlayerMovement.maxSlopeAngle read live). A grounded player sticks to descents up to 45 degrees; steeper drops go airborne.
- Jumps: unchanged launch and gravity, landing on the heightfield.
- Fall damage: stock exempts landings while onRamp, set when the contact normal is over 1.0 degree from vertical (native OnCollisionStay).
- Edge: no wall; past +/-480*s the player falls and returns to the last grounded position 120 ticks after leaving the ground, no damage.
- Enemy routing: no tiles; straight chase over any slope, clamped inside the edge (estimate).
- Spawning: ring around the player, clamped inside. Start at the center (PC spawn, one live sample). Boss shrine on a seeded point reachable from the start.
- Encounters: grave row and statue at the measured PC x/z (one sample), shifted to reachable ground if needed; reachability by flood fill on walkable vertex edges.
- Camera: follow the player height; pull the eye in above the terrain (the stock sphere cast), Desert only.
- Renderer: blocks with distance-based vertex stride, stitched edges, drawn far to near; sprites and effects sit on the surface. Sprites are not occluded by hills.
- Harness: teleport by position; no tile cell on Desert.
- The desert maze style in forest.c becomes unused; it is left in place pending approval to delete.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Gate passed (2026-12-26). Algorithm read from build 21750826: Noise.GenerateNoiseMap draws two ConsistentRandom.Next(-100000, 100000) per octave, stores noise[x, y], normalizes by its own min/max; GenerateTerrainMesh puts vertex (x - 120, curve(noise) * 11, 120 - y) with the diagonal from (x, y) to (x+1, y+1), LOD 0 (58081 vertices). Mathf.PerlinNoise (UnityPlayer.dll) is Ken Perlin's improved noise of |x|, |y| with his reference permutation, then (n + 0.69) / 1.483.

Captures: throwaway APFS clone of the Wine prefix, Saves removed, Steam stub, BepInEx paths repaired; real save files hash identically before and after. Stages 1-3 at seeds 424242, 1234567 and 1955031377 (the last held out until the code was frozen). Data under ignored .tools/task092/captures/.

Result (tolerance 0.001 PC units, set before comparing): noise grid max error 0 on all nine; mesh height max 0.000227 / 0.00025 / 0.000273 PC units for stages 1 / 2 / 3, mean 0.00012-0.00015. The height residual is probably the curve keys being recorded to 4-5 digits (estimate, not checked).

Movement, falls, edge, enemies, spawning, encounters, camera and renderer now run on the heightfield (rules and their measured/estimated basis in docs/vita-offline.md). Fixtures: test_offline_heightfield.c was red first as a compile failure; each behavior was then broken in turn to confirm its assertion fails, and the spawn assertion was tightened when one break survived. Forest fixtures pass unchanged; Graveyard code is unchanged. The Desert assertions in test_offline_desert.c and test_offline_grave.c that required the old tile grid were replaced with heightfield equivalents.

Verification (2026-12-26): task check passes under the mise-pinned toolchain (deno 2.9.8; a newer deno on PATH fails site lint in an untouched file); offline desktop fixtures pass; all eight VPK variants and the harness build package. The offline link now sets __sce_headroom, because the code segment had grown to where vita-elf-create could not fit its metadata. The non-offline Forest desktop fixture does not compile on main (an offline-only field outside its guard, predating this task); it passes with that line guarded.

Vita3K, isolated profile, harness build, assisted, at most 60 live enemies, about 90 s per run: Desert p95 24.3 to 24.5 ms and p99 24.8 to 25.0 ms on every tier and stage (and a 7 minute run), Forest comparison p95 23.4 ms. p95 is under the 33.3 ms limit; 2 to 26 intervals per run exceeded it, worst single interval 520.9 ms (Forest comparison 137.8 ms), cause not traced. Hardware frame time and map generation time on the device are unmeasured. No played (unassisted) Desert route was run. Default Vita3K profile and real PC saves hash identically before and after.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Desert in the Vita offline preview now generates the stock 241x241 heightfield (matching PC captures within 0.001 PC units) and plays on it: movement, jumps, fall damage, edge fall-and-return, enemies, spawning, encounter placement, camera and a distance-detailed renderer. Forest keeps the tile grid. Verified on host fixtures and in Vita3K only; hardware performance and a played route remain untested.
<!-- SECTION:FINAL_SUMMARY:END -->
