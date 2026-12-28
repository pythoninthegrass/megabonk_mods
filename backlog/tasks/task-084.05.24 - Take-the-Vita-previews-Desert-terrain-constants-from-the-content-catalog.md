---
id: TASK-084.05.24
title: Take the Vita preview's Desert terrain constants from the content catalog
status: To Do
assignee: []
created_date: '2026-12-28T00:34:57Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.13
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: low
type: chore
ordinal: 418000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline preview's gameplay tables are generated from the compiled content catalog, but vita/combat/desert.c still writes the Desert terrain constants by hand, so a game update could change them without anything failing.

What the catalog held when this was filed (pinned v1.0.69), under catalog.maps.Desert: the map scale for all three stages; noise scale, persistence, lacunarity and octaves for Stages 1 and 3; the height multiplier for Stage 1. It had no noise settings for Stage 2 and no height curve. Those stay written by hand unless they can be sourced from the pinned build; do not invent values.

Constraints: TASK-084.05.13 (dependency) provides the generated headers under ignored .tools/vita-offline/. The Desert terrain test (tests/test_vita_desert.py) builds without the generated tables, so it runs without the data checkout; the maintainer chose for other catalog-free builds to keep literals guarded by a drift test. The preview's terrain matches PC captures within 0.001 PC units, and that must not regress.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The offline preview takes each Desert terrain constant the catalog provides from the generated tables
- [ ] #2 The Desert terrain test still builds and runs without the data checkout, and a test fails if a literal it relies on differs from the catalog
- [ ] #3 Each Desert terrain constant still written by hand is listed in docs/vita-offline.md with the reason the catalog cannot supply it
- [ ] #4 Terrain heights for all three stages are unchanged for the same seeds
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
