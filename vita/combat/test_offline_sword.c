#include "combat.h"

#include "content_tables.h"

#include <assert.h>
#include <string.h>

static void check_character_comes_from_catalog(void)
{
    const CombatWeapon *sword = &COMBAT_SIR_OOFIE.weapon;
    assert(COMBAT_SIR_OOFIE.max_health_flat == CONTENT_CHARACTER_SirOofie_MAX_HEALTH_FLAT);
    assert(COMBAT_SIR_OOFIE.move_speed_addition == CONTENT_CHARACTER_SirOofie_MOVE_SPEED_ADDITION);
    assert(sword->damage == CONTENT_WEAPON_Sword_DAMAGE && sword->knockback == CONTENT_WEAPON_Sword_KNOCKBACK);
    assert(sword->attack_duration == CONTENT_WEAPON_Sword_ATTACK_DURATION);
    assert(sword->end_cooldown == CONTENT_WEAPON_Sword_END_COOLDOWN);
    assert(sword->projectiles == CONTENT_WEAPON_Sword_PROJECTILES);
}

static Combat sword_game(void)
{
    Combat game = {0};
    combat_start_forest(&game, 495261);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    return game;
}

static void place(Combat *game, unsigned slot, float dx, float dz, unsigned hp)
{
    game->enemies[slot] = (CombatEnemy){{game->player.x + dx, game->player.z + dz}, hp, COMBAT_ENEMY_NORMAL};
    ++game->live;
}

static void sword_aims_at_the_nearest_enemy_whatever_the_input(void)
{
    Combat game = sword_game();
    place(&game, 0, 0, -1.2f, 30);
    place(&game, 1, 0, 0.9f, 30);
    combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.aim.x == 0 && game.aim.z == 1);
    assert(game.enemies[1].hp < 30 && game.enemies[0].hp == 30);
}

static void sword_ties_go_to_the_lowest_slot(void)
{
    Combat game = sword_game();
    // In contact, so neither walks and the distances stay equal.
    place(&game, 3, 0.5f, 0, 30);
    place(&game, 2, -0.5f, 0, 30);
    combat_tick(&game, (CombatInput){0});
    assert(game.aim.x == -1 && game.aim.z == 0);
}

static void sword_keeps_the_move_aim_with_nothing_in_reach(void)
{
    Combat game = sword_game();
    place(&game, 0, 9.0f, 0, 30);
    combat_tick(&game, (CombatInput){.aim = {0, 1}});
    assert(game.aim.x == 0 && game.aim.z == 1);
    assert(game.enemies[0].hp == 30);
}

static void tony_hit_scan_aims_at_the_nearest_enemy_in_range(void)
{
    Combat game = {0};
    combat_start(&game);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 2;
    game.player = (CombatVec){0, 0};
    game.enemies[0] = (CombatEnemy){{12, 0}, 5, COMBAT_ENEMY_NORMAL};
    game.enemies[1] = (CombatEnemy){{0, -6}, 5, COMBAT_ENEMY_NORMAL};
    game.cooldown = 0;
    combat_tick(&game, (CombatInput){.aim = {1, 0}});
    assert(game.aim.x == 0 && game.aim.z == -1);
    assert(game.enemies[1].hp < 5 && game.enemies[0].hp == 5);
}

int main(void)
{
    sword_aims_at_the_nearest_enemy_whatever_the_input();
    sword_ties_go_to_the_lowest_slot();
    sword_keeps_the_move_aim_with_nothing_in_reach();
    tony_hit_scan_aims_at_the_nearest_enemy_in_range();
    check_character_comes_from_catalog();
    Combat game = {0};
    combat_start_forest(&game, 495261);
    assert(strcmp(game.character->name, "Sir Oofie") == 0);
    assert(strcmp(game.character->weapon.name, "Sword") == 0);
    assert(game.health == 150);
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
    assert(game.weapons[0].cooldown == 75);
    assert(game.shot_ticks == 30);

    combat_tick(&game, input);
    assert(game.enemies[0].hp == 19);
    assert(game.weapons[0].cooldown == 74);
    assert(game.shot_ticks == 29);
}
