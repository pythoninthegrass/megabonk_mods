---
id: TASK-084.05.01.02
title: Add a PNG decoder and textured-quad sprite renderer to the Vita graybox
status: Done
assignee: []
created_date: '2026-12-15T20:35:13Z'
updated_date: '2026-12-15T21:47:35Z'
labels:
  - ps-vita
  - vita-delivery
dependencies:
  - TASK-084.05.01.01
references:
  - vita/combat/render.c
  - .agents/skills/vita-port/references/port-types.md
documentation:
  - .agents/skills/vita-port/SKILL.md
parent_task_id: TASK-084.05.01
priority: medium
type: feature
ordinal: 376000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The graybox renderer in vita/combat/render.c draws flat quads only. Add a PNG decode path and a textured-quad upload/draw path that works on both the Vita renderer (vitaGL texture upload) and the desktop CTest fixture path. Choose a decoder available under the VitaSDK toolchain or vendor a permissively licensed one (stb_image is the usual choice); record the choice and its license. Account for Vita texture orientation (flipY) so sprites are not drawn upside down. Write the tests first: a known-PNG decode fixture and a UV/quad orientation check, both under ASan/UBSan. Prototype scope is one user-supplied sprite (for example Aegis.png) on screen, proving the path end to end before the loader and mapping tasks wire real slots.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A PNG decoder test passes on a known-image fixture under ASan/UBSan, and the decoder choice is recorded with its license
- [x] #2 The renderer draws a textured quad with correct orientation and flip handling, verified by a desktop fixture and by one sprite on screen in Vita3K
- [x] #3 With no texture loaded, the existing graybox quad renders unchanged
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Decoder: stb_image v2.34 (public domain), vendored at vita/combat/stb_image.h with STB_IMAGE_IMPLEMENTATION in sprite_assets.c, so host fixtures and the Vita build share one decode path. The SDK's GXM enum has no U8U8U8U8 name; SCE_GXM_TEXTURE_FORMAT_A8B8G8R8 (U8U8U8U8_ABGR) is the format whose little-endian memory order matches stb's R,G,B,A bytes, and the desktop side uses the matching SDL_PIXELFORMAT_ABGR8888. vertex() in render.c now shares its projection with sprite_project so the sprite billboard and the graybox boxes stay in sync. Vita3K evidence is sprite-run-early.png in the route.t3 harness directory: Fox palette pixels (orange 158,72,1; cyan 1,223,255) at x 475-485, y 251-262, directly above the screen center with the head above the body. The +3.5s capture caught the death panel because the graybox is lethal, so the early capture is the proof. The patched Vita3K logs recurring host-side EXC_BAD_ACCESS during these runs while the guest keeps advancing; the same crash count (4) occurs with the sprite file removed, so it is an emulator quirk, not a sprite regression. Newlib printf is not captured in the Vita3K log without a flush, so the load diagnostics route through vr_log via a sprite_log macro.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
vita/combat/sprite_assets.{h,c} add sprite_png_decode_rgba (stb_image) and sprite_project (the shared 960x544 projection). render.c uploads one prototype sprite at startup (desktop: MEGABONK_SPRITE env path with an SDL ABGR8888 texture; Vita: ux0:data/megabonk-vita-offline/sprites/fox.png with a vita2d_create_empty_texture_format A8B8G8R8 texture filled through vita2d_texture_get_datap) and draws the player as a screen-space billboard after the world and before the HUD, falling back to the graybox box when no texture loads. Tests were written first: tests/test_vita_sprite_assets.py compiles vita/combat/test_sprite_assets.c, which checks a known 2x2 RGBA decode, garbage and truncated rejection, and the projection formula; the fixture passes under ASan/UBSan. Desktop ctest, the offline pytest fixtures and the Vita VPK build (MBVK00009, 8 entries, 0 errors) are clean, and the Vita3K run shows the Fox sprite at the player position with correct orientation and colors.
<!-- SECTION:FINAL_SUMMARY:END -->