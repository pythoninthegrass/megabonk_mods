// Offensive stats and the stock XP curve, with expected values traced to the pinned build.
#include "test_offline_util.h"

#include <math.h>
#include <string.h>

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-4f;
}

static Combat start(const CombatCharacter *character)
{
    static Combat game;
    combat_start_slice(&game, 495261, character, PROGRESS_MAP_FOREST, 0);
    return game;
}

static void clear_enemies(Combat *game)
{
    for (unsigned slot = 0; slot < COMBAT_CAPACITY; ++slot)
        game->enemies[slot].hp = 0;
    game->live = 0;
}

// An enemy in slot 0 this far from the player along x, with the weapon idle; within 0.6 it holds still.
static void stand(Combat *game, CombatEnemyKind kind, float distance)
{
    clear_enemies(game);
    game->enemies[0] = (CombatEnemy){{game->player.x + distance, game->player.z}, 100000, kind};
    game->live = 1;
    game->knockback[0] = (CombatVec){0, 0};
    game->weapons[0].cooldown = 1000;
}

// One volley on the next tick at the enemy in slot 0.
static void attack(Combat *game)
{
    game->weapons[0].cooldown = game->weapons[0].pending = game->weapons[0].wait = 0;
    combat_tick(game, (CombatInput){0});
}

static void choose(Combat *game, UpgradeId id, UpgradeStat stat, UpgradeModify type, float value)
{
    game->phase = COMBAT_UPGRADE;
    game->offers[0] = (UpgradeOffer){.id = id, .modifiers = {{stat, type, value}}, .modifier_count = 1};
    game->offer_count = 1;
    assert(combat_choose(game, 0));
}

static void drop_at_player(Combat *game, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        game->drops[i] = (CombatDrop){.position = game->player, .active = true};
}

// XpUtility.Init: table[1] = 7, then RoundToInt of a running float sum of powf(i, 1.065) * 1.065 * 5 + 5.
static void xp_table_matches_xp_utility(void)
{
    static const unsigned level[] = {0, 1, 2, 3, 4, 5, 10, 14, 20, 30, 50, 100, 199};
    static const unsigned total[] = {0, 7, 23, 45, 74, 108, 377, 711, 1415, 3142, 8732, 35642, 145795};
    for (unsigned i = 0; i < sizeof level / sizeof *level; ++i)
        assert(combat_xp_table(level[i]) == total[i]);
}

// PlayerXp starts at PC level 0, which the preview shows as level 1.
static void levels_cost_the_table_differences(void)
{
    Combat game = start(&COMBAT_FOX);
    assert(game.level == 1 && combat_xp_to_next(&game) == 7);
    drop_at_player(&game, 6);
    clear_enemies(&game);
    combat_tick(&game, (CombatInput){0});
    assert(game.phase == COMBAT_PLAY && game.xp == 6);
    drop_at_player(&game, 1);
    combat_tick(&game, (CombatInput){0});
    assert(game.phase == COMBAT_UPGRADE && combat_choose(&game, 0));
    assert(game.level == 2 && game.xp == 0 && combat_xp_to_next(&game) == 16);
}

// EncounterWindows.OnLevelUp queues one reward per level gained.
static void surplus_xp_carries_over_and_levels_again(void)
{
    Combat game = start(&COMBAT_FOX);
    clear_enemies(&game);
    game.xp = 30;
    drop_at_player(&game, 1);
    combat_tick(&game, (CombatInput){0});
    assert(game.phase == COMBAT_UPGRADE && combat_choose(&game, 0));
    assert(game.phase == COMBAT_UPGRADE && game.level == 2 && game.xp == 24);
    assert(combat_choose(&game, 0));
    assert(game.phase == COMBAT_PLAY && game.level == 3 && game.xp == 8);
}

static void a_collect_all_grants_several_levels_in_a_row(void)
{
    Combat game = start(&COMBAT_FOX);
    game.player = game.spawner;
    assert(combat_interact(&game));
    const unsigned boss = find_slot(&game, COMBAT_ENEMY_BOSS);
    assert(boss < COMBAT_CAPACITY);
    for (unsigned i = 0; i < 50; ++i)
        game.drops[i] = (CombatDrop){.position = {game.player.x + 30, game.player.z}, .active = true};
    defeat_slot(&game, boss);
    // 50 XP pays levels 1, 2 and 3 (45 in total) before the run resumes.
    for (unsigned level = 1; level <= 3; ++level) {
        assert(game.phase == COMBAT_UPGRADE && game.level == level);
        assert(combat_choose(&game, 0));
    }
    assert(game.phase == COMBAT_PLAY && game.level == 4 && game.xp == 5);
}

// PlayerHealth.OnLevelUp gets the PC level, one less than the preview shows.
static void max_health_grows_by_the_pc_level(void)
{
    Combat game = start(&COMBAT_FOX);
    choose(&game, UPGRADE_TOME_SILVER, STAT_SILVER, MODIFY_ADDITION, 0.12f);
    assert(game.level == 2 && game.max_health == 101);
}

static void xp_is_banked_while_the_drop_array_is_full(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i)
        game.drops[i] = (CombatDrop){.position = {game.player.x + 30, game.player.z}, .active = true};
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    game.enemies[0].hp = 1;
    attack(&game);
    assert(!game.enemies[0].hp && game.xp == 0);
    drop_at_player(&game, 1);
    combat_tick(&game, (CombatInput){0});
    assert(game.xp == 2);
}

// DamageUtility.GetCritDamageMultiplier.
static void crit_tiers(void)
{
    assert(combat_crit_multiplier(0, 0.5f) == 1);
    assert(combat_crit_multiplier(0.01f, 0.5f) == 1);
    assert(combat_crit_multiplier(0.01f, 0.005f) == 2);
    assert(combat_crit_multiplier(1.5f, 0.6f) == 2);
    assert(combat_crit_multiplier(1.5f, 0.4f) == 4);
    assert(combat_crit_multiplier(2, 0.5f) == 4);
    assert(close_to(combat_crit_multiplier(3.2f, 0.1f), 9));
}

// GetDamageContainer: damage * (player + weapon CritDamage) * the crit multiplier.
static void a_certain_crit_doubles_the_hit(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    game.upgrades.weapon_flat[WEAPON_SWORD][STAT_CRIT_CHANCE] = 0.99f;
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    attack(&game);
    assert(game.enemies[0].hp == 100000 - 22);
    game.upgrades.weapon_flat[WEAPON_SWORD][STAT_CRIT_DAMAGE] = 0.5f;
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    attack(&game);
    assert(game.enemies[0].hp == 100000 - 33);
}

static void the_precision_tome_raises_crit_chance(void)
{
    Combat game = start(&COMBAT_CL4NK);
    assert(close_to(combat_crit_chance(&game), 0.06f));
    choose(&game, UPGRADE_TOME_PRECISION, STAT_CRIT_CHANCE, MODIFY_FLAT, 0.07f);
    assert(close_to(combat_crit_chance(&game), 0.13f));
}

// A projectile held still this far from its target, for one tick.
static bool projectile_reaches(Combat *game, float distance)
{
    stand(game, COMBAT_ENEMY_NORMAL, 0.5f);
    game->shots[0] = (CombatShot){.position = {game->enemies[0].position.x - distance, game->enemies[0].position.z},
                                  .direction = {1, 0}, .weapon = game->character->weapon.kind,
                                  .target = COMBAT_CAPACITY, .ticks_left = 10};
    combat_tick(game, (CombatInput){0});
    return game->enemies[0].hp < 100000;
}

// ProjectileBase.Set: radius * (1 + (size - 1) * WeaponAttack.projectileSizeMultiplier).
static void size_widens_projectile_hits(void)
{
    Combat game = start(&COMBAT_CL4NK);
    assert(!projectile_reaches(&game, 0.45f));
    choose(&game, UPGRADE_TOME_SIZE, STAT_SIZE, MODIFY_ADDITION, 0.2f);
    assert(projectile_reaches(&game, 0.45f) && !projectile_reaches(&game, 0.51f));
    game = start(&COMBAT_FOX);
    choose(&game, UPGRADE_TOME_SIZE, STAT_SIZE, MODIFY_ADDITION, 1);
    assert(projectile_reaches(&game, 0.45f) && !projectile_reaches(&game, 0.47f));
    // Revolver maxSizeMultiplier is 4.
    game = start(&COMBAT_CL4NK);
    choose(&game, UPGRADE_TOME_SIZE, STAT_SIZE, MODIFY_ADDITION, 9);
    assert(projectile_reaches(&game, 1.55f) && !projectile_reaches(&game, 1.65f));
}

static void size_widens_the_sword(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    choose(&game, UPGRADE_TOME_SIZE, STAT_SIZE, MODIFY_ADDITION, 1);
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    attack(&game);
    assert(close_to(game.sword_radius, 2 * 5.25f / COMBAT_PC_UNITS_PER_WORLD_UNIT));
}

// WeaponUtility duration: weapon * player, capped at maxDuration.
static void duration_sets_projectile_life(void)
{
    Combat game = start(&COMBAT_CL4NK);
    game.upgrades.weapon_addition[WEAPON_REVOLVER][STAT_DURATION] = 0.5f;
    stand(&game, COMBAT_ENEMY_NORMAL, 5);
    attack(&game);
    const unsigned life = (unsigned)ceilf(fminf(COMBAT_CL4NK.weapon.attack_duration * 1.5f,
                                                COMBAT_CL4NK.weapon.max_duration) * COMBAT_HZ);
    assert(game.shots[0].ticks_left == life - 1);
    game = start(&COMBAT_SIR_OOFIE);
    game.upgrades.weapon_addition[WEAPON_SWORD][STAT_DURATION] = 0.5f;
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    attack(&game);
    assert(game.shot_ticks == 30);
}

static void projectile_count_is_truncated(void)
{
    Combat game = start(&COMBAT_FOX);
    game.upgrades.weapon_flat[WEAPON_FIRESTAFF][STAT_PROJECTILES] = 1.2f;
    stand(&game, COMBAT_ENEMY_NORMAL, 5);
    attack(&game);
    assert(game.weapons[0].pending == 1);
}

// Knockback(dir, k) adds (weapon * player - resistance), at most 5, times 10 PC units per second.
static float knocked(const CombatCharacter *character, CombatEnemyKind kind, float extra_weapon_addition)
{
    Combat game = start(character);
    game.upgrades.weapon_addition[character->weapon.kind][STAT_KNOCKBACK] = extra_weapon_addition;
    stand(&game, kind, 0.5f);
    attack(&game);
    return game.knockback[0].x;
}

static void sword_knockback_pushes_away_from_the_player(void)
{
    assert(close_to(knocked(&COMBAT_SIR_OOFIE, COMBAT_ENEMY_NORMAL, 0), 20));
    assert(close_to(knocked(&COMBAT_SIR_OOFIE, COMBAT_ENEMY_NORMAL, 4), 50));
    // CalciumDad resists 4.
    assert(knocked(&COMBAT_SIR_OOFIE, COMBAT_ENEMY_SKELETON_KING, 0) == 0);
    // Miniboss knockback stops at 2.25: CalciumDad with 2 * 5 - 4.
    assert(close_to(knocked(&COMBAT_SIR_OOFIE, COMBAT_ENEMY_SKELETON_KING, 4), 22.5f));
}

static void the_knockback_tome_pushes_harder(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    choose(&game, UPGRADE_TOME_KNOCKBACK, STAT_KNOCKBACK, MODIFY_ADDITION, 0.2f);
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    attack(&game);
    assert(close_to(game.knockback[0].x, 24));
}

// A boss takes a new impulse only while its knockback speed squared is at most speed squared + 2.25 squared.
static void a_boss_in_flight_ignores_more_knockback(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    game.upgrades.weapon_addition[WEAPON_SWORD][STAT_KNOCKBACK] = 4;
    stand(&game, COMBAT_ENEMY_SKELETON_KING, 0.5f);
    attack(&game);
    game.enemies[0].position = (CombatVec){game.player.x + 0.5f, game.player.z};
    attack(&game);
    assert(close_to(game.knockback[0].x, 22.5f * (1 - 2.5f / 60)));
}

// MyFixedUpdate: velocity lerps to zero at 2.5 a second and stops at 1 unit a second.
static void knockback_moves_the_enemy_and_decays(void)
{
    Combat game = start(&COMBAT_SIR_OOFIE);
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    game.knockback[0] = (CombatVec){20, 0};
    const float from = game.enemies[0].position.x;
    combat_tick(&game, (CombatInput){0});
    assert(close_to(game.enemies[0].position.x - from, 20 * (1 - 2.5f / 60) / 60 / COMBAT_PC_UNITS_PER_WORLD_UNIT));
    for (unsigned i = 1; i < 69; ++i)
        combat_tick(&game, (CombatInput){0});
    assert(game.knockback[0].x > 1);
    for (unsigned i = 0; i < 2; ++i)
        combat_tick(&game, (CombatInput){0});
    assert(game.knockback[0].x == 0 && game.knockback[0].z == 0);
}

static void a_projectile_pushes_along_its_flight(void)
{
    Combat game = start(&COMBAT_TONY_MCZOOM);
    stand(&game, COMBAT_ENEMY_NORMAL, 0.5f);
    game.shots[0] = (CombatShot){.position = {game.enemies[0].position.x, game.enemies[0].position.z - 0.3f},
                                     .target = 0, .target_id = game.forest_enemy_id[0], .ticks_left = 10};
    combat_tick(&game, (CombatInput){0});
    // Dagger knockback 0.4 is 4 units a second.
    assert(close_to(game.knockback[0].z, 4) && close_to(game.knockback[0].x, 0));
}

// Precision's flat crit chance shows as a percentage.
static void offers_carry_crit(void)
{
    UpgradeState state;
    upgrades_init(&state);
    state.level[UPGRADE_WIRELESS_DAGGER] = 0;
    state.level[UPGRADE_REVOLVER] = 1;
    unsigned seen = 0;
    for (uint32_t seed = 1; seed < 4000; ++seed) {
        UpgradeRng rng = {seed};
        UpgradeOffer offers[UPGRADE_OFFERS];
        const unsigned count = upgrades_roll(&state, &rng, 0, offers);
        for (unsigned i = 0; i < count; ++i) {
            seen |= offers[i].id == UPGRADE_TOME_PRECISION ? 1u : offers[i].id == UPGRADE_TOME_KNOCKBACK ? 2u
                    : offers[i].id == UPGRADE_TOME_SIZE ? 4u : 0;
            for (unsigned m = 0; offers[i].id == UPGRADE_REVOLVER && m < offers[i].modifier_count; ++m)
                seen |= offers[i].modifiers[m].stat == STAT_CRIT_CHANCE ? 8u
                        : offers[i].modifiers[m].stat == STAT_CRIT_DAMAGE ? 16u : 0;
        }
    }
    assert(seen == 31);
    char text[64];
    const UpgradeOffer precision = {.id = UPGRADE_TOME_PRECISION,
        .modifiers = {{STAT_CRIT_CHANCE, MODIFY_FLAT, 0.07f}}, .modifier_count = 1};
    upgrades_describe(&precision, text, sizeof text);
    assert(!strcmp(text, "+7% Crit Chance"));
    const UpgradeOffer damage = {.id = UPGRADE_REVOLVER,
        .modifiers = {{STAT_CRIT_DAMAGE, MODIFY_FLAT, 0.2f}}, .modifier_count = 1};
    upgrades_describe(&damage, text, sizeof text);
    assert(!strcmp(text, "+20% Crit Damage"));
}

int main(void)
{
    xp_table_matches_xp_utility();
    levels_cost_the_table_differences();
    surplus_xp_carries_over_and_levels_again();
    a_collect_all_grants_several_levels_in_a_row();
    max_health_grows_by_the_pc_level();
    xp_is_banked_while_the_drop_array_is_full();
    crit_tiers();
    a_certain_crit_doubles_the_hit();
    the_precision_tome_raises_crit_chance();
    size_widens_projectile_hits();
    size_widens_the_sword();
    duration_sets_projectile_life();
    projectile_count_is_truncated();
    sword_knockback_pushes_away_from_the_player();
    the_knockback_tome_pushes_harder();
    a_boss_in_flight_ignores_more_knockback();
    knockback_moves_the_enemy_and_decays();
    a_projectile_pushes_along_its_flight();
    offers_carry_crit();
}
