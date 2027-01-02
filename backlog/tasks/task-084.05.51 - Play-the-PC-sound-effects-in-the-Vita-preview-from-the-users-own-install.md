---
id: TASK-084.05.51
title: Play the PC sound effects in the Vita preview from the user's own install
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:49Z'
updated_date: '2027-01-02T02:03:54Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies: []
documentation:
  - docs/vita-offline.md
  - docs/music.md
  - docs/vita-runtime.md
parent_task_id: TASK-084.05
priority: medium
type: feature
ordinal: 15000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The preview is silent. This adds the audio path and the sound effects; music is a separate task that builds on it.

**Already known**
- The pinned runtime has a mixer in `.tools/vita-runtime/include/vr/vr_audio.h`: `vr_audio_init`, `vr_sound_load_wav`, `vr_audio_play`, voices with volume, pan and pitch, and streaming. Nothing in the preview calls it.
- The game keeps its audio as Unity clips. Sound effects go through `AudioManager`, apart from music (docs/music.md).
- User art already follows the needed pattern: a local step writes files outside Git, and the app falls back if they are missing (`task vita:offline:sprites`, `asset_loader.c`).

**First step**: prove that the offline build can link the runtime's audio on Vita and desktop and play one generated tone in patched Vita3K. If it cannot, stop and report before extracting anything.

**Scope**: weapon swing and shot, enemy hit and death, player hit and death, XP and gold pickup, level-up, chest, shrine, pot, boss spawn, portal and menu sounds.

**Decided, do not reopen**
- Audio comes only from the user's own install. It never enters Git or the VPK.
- Convert to WAV on the host, so the Vita does no decoding for effects.
- Missing or bad files mean silence, never a failure.
- The simulation must not depend on audio. Raise events from it and play them in the frame loop.
- Limit how many copies of one sound play at once, so 240 enemies do not use up the voices.
- A fixed volume is fine here. Volume settings belong to the music task.

Establish unknown PC values from the pinned build's native code or a measured PC run, and record the source. If sources disagree or a value cannot be found, stop and ask instead of guessing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The offline build links the runtime audio and plays a generated tone in patched Vita3K, recorded before other work
- [ ] #2 A local task extracts the listed sounds from the user's install, and a table records which PC clip each event uses and how that was found
- [ ] #3 Host fixtures, written red first, cover event to sound mapping, the limit on repeats, and missing or damaged files
- [ ] #4 A seeded run gives the same game state with audio on and off
- [ ] #5 No audio file is tracked in Git or present in a VPK, and a check enforces it
- [ ] #6 Memory use and the frame-time cost with 240 enemies are recorded
- [ ] #7 The Forest-only, combat, profile and benchmark builds are unchanged
- [ ] #8 A patched Vita3K run on a scratch profile shows it working, with harness-assisted steps labeled
- [ ] #9 docs/vita-offline.md describes the new behavior and lists any remaining difference from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
