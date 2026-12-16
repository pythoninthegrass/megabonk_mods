---
id: TASK-091
title: Spike alternatives to the file-queue harness channel for PC and Vita
status: To Do
assignee: []
created_date: '2026-12-16T19:33:23Z'
labels:
  - dev-harness
  - ps-vita
dependencies: []
references:
  - docs/vita-runtime.md#debug-command-channel
  - docs/development.md
  - src/megabonk_harness/run.py
priority: low
type: spike
ordinal: 391000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The PC harness (BepInEx plugin) and the Vita preview both take commands through a polled folder of JSON files, and vita_mcp and run.py each carry their own client for it (naming, tmp-then-rename write, result wait, cleanup). Compare the alternatives before the surface grows further: a localhost socket or HTTP endpoint in the game, a named pipe, extending the Vita3K control socket with a harness op, log-line replies, and a shared transport module with the file queue kept. Judge each on latency, server-pushed events (replacing log_wait polling), working across Wine, CrossOver and Proton prefixes and over SSH to the other boxes, real Vita hardware versus Vita3K, crash forensics, code and memory cost in the Il2Cpp and Vita builds, and duplicated client code. Measure the current round-trip latency on both platforms first so the comparison has a baseline. The output is a written recommendation in docs and, if a change is chosen, follow-up tasks; no implementation here.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Round-trip latency of the current file queue is measured on PC and on the Vita preview (Vita3K) and recorded
- [ ] #2 Each alternative is assessed against the listed criteria, with the constraints that rule it out or in on each platform
- [ ] #3 A written recommendation lives in docs, states whether to keep the file queue, and names the duplicated client code a shared module would remove
- [ ] #4 Follow-up tasks are proposed to the user, not created, if a change is recommended
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
