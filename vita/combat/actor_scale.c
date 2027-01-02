#include "actor_scale.h"

#include <math.h>
#include <string.h>

// Heights are multiples of the player's sprite height, taken from PC Forest frames (see docs/vita-offline.md).
#define PLAYER_HEIGHT 1.35f
#define PLAYER_HALF_WIDTH 0.38f
// Fox is 4.4 PC units tall against Tony's 3.8; the aspect is the rendered billboard's.
#define FOX_HEIGHT_RATIO 1.13f
#define FOX_ASPECT 0.289f
#define NORMAL_HEIGHT_RATIO 1.0f
#define MUMMY_HEIGHT_RATIO 1.05f
#define MUMMY_ASPECT 0.227f
// Scorpions are as tall as the player; the width follows the art (201 by 256, tail raised).
#define SCORPION_HEIGHT_RATIO 1.0f
#define SCORPION_ASPECT 0.393f
// Ghost heights and lengths scale with the family's rendererScale (1.0, 1.15, 1.3, 1.5) from the plain ghost's 0.68 and 1.25.
#define GHOST_HEIGHT_RATIO 0.68f
// Lil Bark measures 5.8 on the PC; the preview's 20 degree start pitch crops that, so the boss is shorter.
#define BOSS_HEIGHT_RATIO 3.75f
#define GHOST_LENGTH_RATIO 1.25f
#define NORMAL_ASPECT 0.326f
#define BOSS_ASPECT 0.399f
// Calcium's Dad measures 4.5 and Ghostham 3.0 player heights; both take the boss's 0.83 framing factor (3.75 over 4.5).
#define SKELETON_KING_HEIGHT_RATIO 3.74f
#define SKELETON_KING_ASPECT 0.207f
#define GHOSTHAM_HEIGHT_RATIO 2.5f
#define GHOSTHAM_ASPECT 0.688f
// A graybox box as tall as a boss disappears whole at the near plane, so boxes stop at the old boss box's extent.
#define GRAYBOX_MAX_HEIGHT 3.2f
#define GRAYBOX_MAX_HALF_WIDTH 1.1f

static ActorSpriteSize sized(float height_ratio, float aspect)
{
    const float height = PLAYER_HEIGHT * height_ratio;
    return (ActorSpriteSize){height * aspect, height};
}

static ActorSpriteSize ghost(float renderer_scale)
{
    return (ActorSpriteSize){PLAYER_HEIGHT * GHOST_LENGTH_RATIO * renderer_scale / 2,
        PLAYER_HEIGHT * GHOST_HEIGHT_RATIO * renderer_scale};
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
        return ghost(1.0f);
    case COMBAT_ENEMY_GREATER_GHOST:
        return ghost(1.15f);
    case COMBAT_ENEMY_GHOST_PURPLE:
        return ghost(1.3f);
    case COMBAT_ENEMY_GHOST_RED:
        return ghost(1.5f);
    case COMBAT_ENEMY_MUMMY:
        return sized(MUMMY_HEIGHT_RATIO, MUMMY_ASPECT);
    case COMBAT_ENEMY_SCORPION:
        return sized(SCORPION_HEIGHT_RATIO, SCORPION_ASPECT);
    case COMBAT_ENEMY_SKELETON_KING:
        return sized(SKELETON_KING_HEIGHT_RATIO, SKELETON_KING_ASPECT);
    case COMBAT_ENEMY_GHOSTHAM:
        return sized(GHOSTHAM_HEIGHT_RATIO, GHOSTHAM_ASPECT);
    case COMBAT_ENEMY_ZOMBIE:
        return sized(1.25f, 0.33f);
    case COMBAT_ENEMY_HEAD:
        return sized(0.95f, 0.50f);
    case COMBAT_ENEMY_SKELETON:
        return sized(1.18f, 0.29f);
    case COMBAT_ENEMY_GHOUL:
        return sized(0.98f, 0.35f);
    case COMBAT_ENEMY_SKELETON_ARMORED:
        return sized(1.30f, 0.36f);
    case COMBAT_ENEMY_SLIME:
        return sized(0.67f, 0.68f);
    case COMBAT_ENEMY_BEE:
        return sized(0.75f, 0.55f);
    case COMBAT_ENEMY_BOOMER_SPIDER:
        return sized(0.86f, 0.50f);
    case COMBAT_ENEMY_GOLEM:
        return sized(1.50f, 0.39f);
    case COMBAT_ENEMY_GOBLIN_TANK:
        return sized(1.84f, 0.50f);
    case COMBAT_ENEMY_MINIBOSS_GOLEM:
        return sized(2.74f, 0.40f);
    case COMBAT_ENEMY_MINIBOSS_PIG:
        return sized(2.08f, 0.35f);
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

ActorSpriteSize actor_graybox_size_enemy(CombatEnemyKind kind)
{
    ActorSpriteSize size = actor_sprite_size_enemy(kind);
    size.height = fminf(size.height, GRAYBOX_MAX_HEIGHT);
    size.half_width = fminf(size.half_width, GRAYBOX_MAX_HALF_WIDTH);
    return size;
}
