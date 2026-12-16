---
id: TASK-090.02
title: >-
  Add gameplay commands to the Vita harness: teleport, invulnerable, spawns,
  kill, interact, offers, level load
status: To Do
assignee: []
created_date: '2026-12-16T18:35:28Z'
updated_date: '2026-12-16T18:35:39Z'
labels:
  - ps-vita
  - dev-harness
dependencies:
  - TASK-090.01
parent_task_id: TASK-090
ordinal: 387000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Framing captures, terrain checks and final-arena inspection need the player at a chosen place and alive, and verification runs need a chosen character, tier and stage without replaying earlier stages. These are the non-editor PC harness commands that make the same checks cheap on both platforms.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Teleport, invulnerable, spawns on or off, kill enemies or bosses, and interact (shrine, portal, final-arena entrance, victory exit) work in the preview through the command channel and return the PC result shape.
- [ ] #2 Dismissing a level-up panel and loading a run for a given character, tier and stage work; a stage or tier the preview lacks returns an explicit unsupported error.
- [ ] #3 Each command uses the game's own rules and state transitions, so a teleport or interact that the game would refuse is refused and reported.
- [ ] #4 Host tests written first cover each command against the desktop build, including refusal cases, and pass under the sanitizer configuration used for the offline fixtures.
- [ ] #5 Simulation, save and movement behavior is unchanged when no command is sent.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
