#ifndef COMBAT_ACTOR_SCALE_H
#define COMBAT_ACTOR_SCALE_H

#include "combat.h"

// Presentation-only sprite extents in Vita world units; hitboxes and ranges do not read them.
typedef struct { float half_width, height; } ActorSpriteSize;

ActorSpriteSize actor_sprite_size_player(void);
ActorSpriteSize actor_sprite_size_character(const char *name);
ActorSpriteSize actor_sprite_size_enemy(CombatEnemyKind kind);

#endif
