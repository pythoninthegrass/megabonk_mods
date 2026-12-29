#ifndef SPRITE_PROBE_VITA_H
#define SPRITE_PROBE_VITA_H

#include "sprite_probe.h"

// Call after render_init, which the probe's textures and v-sync setting need.
void sprite_probe_init(void);
const ProbeConfig *sprite_probe_config(void);
// True once at the start of each step, when a live scene must restart.
bool sprite_probe_take_restart(void);

void sprite_probe_submit_begin(void);
void sprite_probe_draw(void);
void sprite_probe_submit_end(void);
void sprite_probe_frame_end(void);

// Implemented by the renderer.
void render_probe_textures(unsigned count);
void render_probe_sprites(unsigned count, unsigned size, unsigned textures, bool textured);

#endif
