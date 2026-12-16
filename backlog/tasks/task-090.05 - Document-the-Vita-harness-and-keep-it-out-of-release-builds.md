---
id: TASK-090.05
title: Document the Vita harness and keep it out of release builds
status: To Do
assignee: []
created_date: '2026-12-16T18:35:38Z'
updated_date: '2026-12-16T18:35:40Z'
labels:
  - ps-vita
  - dev-harness
dependencies:
  - TASK-090.01
parent_task_id: TASK-090
ordinal: 390000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A debug command path in a game that ships as a VPK is a risk if it leaks into a release, and the assisted versus played distinction only holds if people can find it in the docs. This pins both down.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A build check inspects release and shipping VPK variants and fails when harness symbols or the command directory path are present; it passes on current release builds.
- [ ] #2 The development guide documents enabling the Vita harness, the profile layout, the command list with PC parity status, and the assisted versus played evidence rule.
- [ ] #3 The offline guide's verification procedure refers to the harness for framing and regression checks and keeps the requirement for a played route on normal input.
- [ ] #4 task check and the offline desktop fixtures pass.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
