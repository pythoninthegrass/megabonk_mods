---
id: TASK-086.03.23
title: Make the Mountain Pass keyed foliage cards cut instead of painting black
status: To Do
assignee: []
created_date: '2026-12-01T22:03:00Z'
labels:
  - kf1
  - textures
dependencies:
  - TASK-086.03.22
documentation:
  - docs/kf1-mountain-pass.md#why-keyed-sheets-drew-black
  - docs/kf1-mountain-pass.md#which-quads-the-terrain-is-allowed-to-draw
modified_files:
  - scripts/kf1_mountain_pass.py
  - unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs
  - tests/test_kf1_mountain_pass.py
  - tests/test_kf1_pack.py
  - docs/kf1-mountain-pass.md
parent_task_id: TASK-086.03
priority: medium
type: bug
ordinal: 345000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Static-mesh sheets that the export declares `OPAQUE` still paint their keyed background as a flat black rectangle, because nothing in the pipeline discards those texels. The fault is the same one "Why keyed sheets drew black" in docs/kf1-mountain-pass.md documents for the multiplying blends, but that fix only reaches surfaces the export already declares `MASK`, so these sheets are untouched.

Measured state:
- `WyreTex.Statics.FoliageBTex` exports `OPAQUE` while its texture carries a real alpha key, mean 132 over the texels that read as the standing black card. It is one of the two diffuse slots of `WyreStatics.Forest.WyreMiddleFoliage`, the fir decoration card (see the fallback slot map in `scripts/kf1_mountain_pass.py`), so it scatters across the terrain by the thousands.
- The card is now obvious at the `trader` pose's lower left, and was already visible in the frame corners of `exterior` before the terrain visibility filter removed the grass cards that stood on unmarked quads over it. docs/kf1-mountain-pass.md records both under its TODO list.
- The keyed machinery exists and is the right shape: `color_key()` measures a texture's flat border color and `keyed_texture()` bakes a transparent PNG for the builder to import, but `color_key()` gates on the material being `MASK`, and `Kf1MountainPassPack.UsesAlpha` only asks Unity to keep alpha for surfaces that already cut. An `OPAQUE` declaration therefore reaches neither.

What to decide before writing code: which exported sheets are actually affected, measured rather than guessed. A census over every static-mesh material the converter emits, of declared `alphaMode` against its diffuse texture's alpha statistics (share of texels under a cutoff, mean alpha, flat border share), names the candidates and, more importantly, names the ones that must not change. The wreck and the bus have genuinely dark interior texels; that is why the existing key test is a border-ring test and any promotion from `OPAQUE` needs a gate at least as strict.

Open questions the census should settle: whether the fix belongs in the converter (promote the material's `alphaMode` to `MASK` when the texture proves a key, so `color_key` and the builder's clip both apply) or in the builder (import and clip anyway), and whether the fir card's two slots resolve through their own material sources or only through the fallback map, since the doc says both textures "resolve masked and two-sided" while the export line says `OPAQUE`.

Scope: static-mesh sheets only. Terrain layers, the valley fog sheets, the horizon rings and the sky dome all have their own blend contract documented in docs/kf1-mountain-pass.md and are not in scope.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A census, kept in a sampler that the task names, lists every static-mesh material the converter emits with a declared alphaMode against its diffuse texture's alpha statistics, and separates the sheets whose texture proves a key from the solid sheets that merely have dark texels
- [ ] #2 Every sheet the census proves keyed cuts its background in a capture: no flat black rectangle over the ground at the trader pose's lower left or the exterior pose's frame corners
- [ ] #3 Sheets that must stay solid do: the wreck, the bus and any other census-negative surface keep the pixel count they have today, pinned by a test that names at least one such surface
- [ ] #4 Tests cover the promotion decision, including a texture that is opaque throughout and a texture whose dark region is interior rather than border, so an unrelated sheet cannot silently become translucent
- [ ] #5 The port/native comparison does not regress: the 18-row pose table's ground rows stay within the tolerance docs/kf1-mountain-pass.md records for them, and the near field at lake (deck and pier) is unchanged
- [ ] #6 docs/kf1-mountain-pass.md records which sheets were promoted and the measured share of near-black pixels before and after, and the TODO entry for the foliage card is removed rather than left stale
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
