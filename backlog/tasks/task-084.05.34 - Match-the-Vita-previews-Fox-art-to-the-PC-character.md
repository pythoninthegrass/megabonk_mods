---
id: TASK-084.05.34
title: Match the Vita preview's Fox art to the PC character
status: To Do
assignee: []
created_date: '2026-12-29T06:30:14Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: low
type: enhancement
ordinal: 423000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The Fox sprite is rendered from the game's FoxWizard model in its bind pose with the default blue skin: arms out, no staff. The PC run-start frame shows a dark skin and a held staff. It also reads about 10 percent short (0.18 of the frame against 0.203, with the PC frame at pitch 0 and the preview at 20). The art is produced by task vita:offline:sprites from the user's own install and stays under ignored .tools/ paths.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The rendered Fox sprite uses the skin and pose the PC shows at run start, including the held staff
- [ ] #2 The renderer tests cover the change and are written red first
- [ ] #3 A patched Vita3K run-start frame is compared against a PC frame for appearance and height, and docs/vita-offline.md is updated
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
