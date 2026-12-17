#include "actor_scale.h"

#include <string.h>

// Heights are multiples of the player's sprite height, taken from PC Forest frames (see docs/vita-offline.md).
#define PLAYER_HEIGHT 1.35f
#define PLAYER_HALF_WIDTH 0.38f
// Fox is 4.4 PC units tall against Tony's 3.8; the aspect is the rendered billboard's.
#define FOX_HEIGHT_RATIO 1.13f
#define FOX_ASPECT 0.289f
#define NORMAL_HEIGHT_RATIO 1.0f
#define GHOST_HEIGHT_RATIO 0.55f
// Lil Bark measures 5.8 on the PC; the preview's 20 degree start pitch crops that, so the boss is shorter.
#define BOSS_HEIGHT_RATIO 3.75f
#define GHOST_LENGTH_RATIO 2.5f
#define NORMAL_ASPECT 0.326f
#define BOSS_ASPECT 0.399f

static ActorSpriteSize sized(float height_ratio, float aspect)
{
    const float height = PLAYER_HEIGHT * height_ratio;
    return (ActorSpriteSize){height * aspect, height};
}

ActorSpriteSize actor_sprite_size_player(void)
{
    return (ActorSpriteSize){PLAYER_HALF_WIDTH, PLAYER_HEIGHT};
}

ActorSpriteSize actor_sprite_size_enemy(CombatEnemyKind kind)
{
    switch (kind) {
    case COMBAT_ENEMY_BOSS:
        return sized(BOSS_HEIGHT_RATIO, BOSS_ASPECT);
    case COMBAT_ENEMY_GHOST:
    case COMBAT_ENEMY_GREATER_GHOST:
    case COMBAT_ENEMY_GHOST_PURPLE:
    case COMBAT_ENEMY_GHOST_RED:
        return (ActorSpriteSize){PLAYER_HEIGHT * GHOST_LENGTH_RATIO / 2, PLAYER_HEIGHT * GHOST_HEIGHT_RATIO};
    case COMBAT_ENEMY_NORMAL:
    default:
        return sized(NORMAL_HEIGHT_RATIO, NORMAL_ASPECT);
    }
}

ActorSpriteSize actor_sprite_size_character(const char *name)
{
    if (name && strcmp(name, "Fox") == 0)
        return sized(FOX_HEIGHT_RATIO, FOX_ASPECT);
    return actor_sprite_size_player();
}
