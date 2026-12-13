#include "combat.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    Combat game = {0};
    combat_start_forest(&game, 495261);
    assert(strcmp(game.character->name, "Sir Oofie") == 0);
    assert(strcmp(game.character->weapon.name, "Sword") == 0);
    assert(game.health == 9);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 3;
    game.enemies[0] = (CombatEnemy){{game.player.x + 1.0f, game.player.z}, 30, COMBAT_ENEMY_NORMAL};
    game.enemies[1] = (CombatEnemy){{game.player.x + 0.9f, game.player.z + 0.4f}, 30, COMBAT_ENEMY_NORMAL};
    game.enemies[2] = (CombatEnemy){{game.player.x - 2.0f, game.player.z}, 30, COMBAT_ENEMY_NORMAL};
    CombatInput input = {.aim = {1, 0}};

    combat_tick(&game, input);
    assert(game.enemies[0].hp == 19);
    assert(game.enemies[1].hp == 19);
    assert(game.enemies[2].hp == 30);
    assert(game.cooldown == 75);
    assert(game.shot_ticks == 30);

    combat_tick(&game, input);
    assert(game.enemies[0].hp == 19);
    assert(game.cooldown == 74);
    assert(game.shot_ticks == 29);
}
