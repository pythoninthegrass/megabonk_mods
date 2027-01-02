---
id: TASK-084.05.52
title: Play Forest and boss music with volume settings in the Vita preview
status: In Progress
assignee: []
created_date: '2027-01-02T02:03:49Z'
updated_date: '2027-01-02T02:03:55Z'
labels:
  - ps-vita
  - vita-delivery
  - pc-fidelity
dependencies:
  - TASK-084.05.51
documentation:
  - docs/vita-offline.md
  - docs/music.md
parent_task_id: TASK-084.05
priority: low
type: feature
ordinal: 16000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Adds music on top of the audio path and extraction step from the sound-effects task.

**Already known** (docs/music.md)
- One track plays at a time. A track can have an intro that plays once before its loop.
- A stage picks from the map's `musicTracks` in rotation. About 15% of the time it picks the character's theme song or another track instead.
- `MapData.bossTrack` plays on the final boss stage. Whether an ordinary stage boss changes the music is not recorded there.
- The runtime can stream through `vr_audio_play_stream` in `vr_audio.h`.

**Still to establish**: what plays in the menus, during the stage boss, the final swarm, a pause and on death, and which tracks Forest lists.

**Decided, do not reopen**
- Stream from files made from the user's own install; never load a whole track. Nothing enters Git or the VPK.
- Choose the format by measuring: start with uncompressed or ADPCM data, and add a decoder only if the files are too large to be practical.
- Pick tracks with a separate random stream, so music never changes a seeded run.
- Music and sound-effect volumes go on the pause panel and persist. This needs a save change: describe it and ask the owner before making it.
- The jukebox, Boombox item and custom music are out of scope.

Establish unknown PC values from the pinned build's native code or a measured PC run, and record the source. If sources disagree or a value cannot be found, stop and ask instead of guessing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Track choice and the music changes during a Forest Tier 1 run are recorded with their source from the pinned build
- [ ] #2 Host fixtures, written red first, cover the intro to loop change, rotation, the theme-song chance and missing files
- [ ] #3 Forest plays its tracks with no gap at the loop, and menus, boss, pause and death follow the PC
- [ ] #4 Music and sound-effect volumes can be changed and survive a relaunch, and older saves still load
- [ ] #5 CPU and memory cost while streaming with 240 enemies are recorded
- [ ] #6 No audio file is tracked in Git or present in a VPK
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
