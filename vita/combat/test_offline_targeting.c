// EnemyTargeting of the pinned PC build (Steam 21750826); see "Target selection" in docs/vita-offline.md.
#include "combat.h"

#include "content_tables.h"

#include <assert.h>
#include <math.h>
#include <string.h>

enum { FAR_HP = 1000 };

static Combat game;

// A run holding only the named weapon, facing +x on flat ground with no spawns.
static void reset(WeaponKind kind)
{
    memset(&game, 0, sizeof game);
    combat_start_forest(&game, 495261);
    memset(&game.forest, 0, sizeof game.forest);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    game.boss_defeated = true;
    game.player = (CombatVec){28, 28};
    game.player_height = 0;
    game.facing = (CombatVec){1, 0};
    game.upgrades.level[UPGRADE_SWORD] = 0;
    game.upgrades.level[upgrade_for_weapon(kind)] = 1;
    for (unsigned weapon = 0; weapon < WEAPON_COUNT; ++weapon)
        game.upgrades.weapon_flat[weapon][STAT_CRIT_CHANCE] =
            -10.0099f - combat_weapon((WeaponKind)weapon)->crit_chance;
}

static void place_kind(unsigned slot, float dx, float dz, CombatEnemyKind kind)
{
    game.enemies[slot] = (CombatEnemy){{game.player.x + dx, game.player.z + dz}, FAR_HP, kind};
    game.forest_enemy_id[slot] = slot + 1;
    ++game.live;
}

static void place(unsigned slot, float dx, float dz)
{
    place_kind(slot, dx, dz, COMBAT_ENEMY_NORMAL);
}

// Enemies are held in place so each distance in a fixture is the distance the weapon sees.
static void tick(unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        CombatVec held[8];
        for (unsigned slot = 0; slot < 8; ++slot)
            held[slot] = game.enemies[slot].position;
        combat_tick(&game, (CombatInput){0});
        for (unsigned slot = 0; slot < 8; ++slot)
            game.enemies[slot].position = held[slot];
    }
}

// The slot a weapon's first shot points at, or -1 when nothing was fired.
static int first_target(void)
{
    tick(1);
    for (unsigned i = 0; i < COMBAT_SHOT_CAPACITY; ++i) {
        if (!game.shots[i].ticks_left)
            continue;
        if (game.shots[i].target != COMBAT_CAPACITY)
            return (int)game.shots[i].target;
        for (int slot = 0; slot < 8; ++slot) {
            const float dx = game.enemies[slot].position.x - game.player.x, dz = game.enemies[slot].position.z - game.player.z;
            const float length = hypotf(dx, dz);
            if (game.enemies[slot].hp && (dx * game.shots[i].direction.x + dz * game.shots[i].direction.z) / length > 0.9999f)
                return slot;
        }
    }
    return -1;
}

static const WeaponKind AIMED[] = {WEAPON_REVOLVER, WEAPON_DAGGER, WEAPON_FIRESTAFF, WEAPON_BONE, WEAPON_BOW};
enum { AIMED_COUNT = sizeof AIMED / sizeof AIMED[0] };

// GetSmartEnemy 0x41D200: 0.2 * facing + 1 / (1 + distance), so 0.24 ahead at 23 units against 0.10 beside at 8.7.
static void an_enemy_ahead_beats_a_nearer_one_to_the_side(void)
{
    for (unsigned i = 0; i < AIMED_COUNT; ++i) {
        reset(AIMED[i]);
        place(0, 0, 3);
        place(1, AIMED[i] == WEAPON_BOW ? 5 : 8, 0);
        assert(first_target() == 1);
        reset(AIMED[i]);
        game.facing = (CombatVec){0, 1};
        place(0, 0, 3);
        place(1, AIMED[i] == WEAPON_BOW ? 5 : 8, 0);
        assert(first_target() == 0);
    }
}

// The bonus of 2 needs a facing under 0.2 and a distance under 6 units.
static void a_close_enemy_behind_or_beside_the_player_comes_first(void)
{
    for (unsigned i = 0; i < AIMED_COUNT; ++i) {
        reset(AIMED[i]);
        place(0, 1, 0);
        place(1, -1.8f, 0);
        assert(first_target() == 1);
        reset(AIMED[i]);
        place(0, 1, 0);
        place(1, -2.2f, 0);
        assert(first_target() == 0);
        reset(AIMED[i]);
        place(0, 1, 0);
        place(1, 0.3f, 1.8f);
        assert(first_target() == 1);
        reset(AIMED[i]);
        place(0, 1, 0);
        place(1, 0.5f, 1.8f);
        assert(first_target() == 0);
    }
}

// Enemy.IsBoss 0x4AEA50 is any of the Boss, StageBoss, SummonerMiniboss and FinalBoss flags, for 0.5.
static void bosses_and_minibosses_gain_half_a_point(void)
{
    const CombatEnemyKind kinds[] = {COMBAT_ENEMY_BOSS, COMBAT_ENEMY_MINIBOSS_GOLEM, COMBAT_ENEMY_MINIBOSS_PIG};
    for (unsigned i = 0; i < 3; ++i) {
        reset(WEAPON_REVOLVER);
        place(0, 3, 0);
        place_kind(1, 0, 10, kinds[i]);
        assert(first_target() == 1);
    }
    reset(WEAPON_REVOLVER);
    place(0, 3, 0);
    place_kind(1, 0, 10, COMBAT_ENEMY_GOBLIN_TANK);
    assert(first_target() == 0);
    // A close enemy behind still comes before a boss.
    reset(WEAPON_REVOLVER);
    place_kind(0, 4, 0, COMBAT_ENEMY_BOSS);
    place(1, -1.5f, 0);
    assert(first_target() == 1);
}

// A raised cell between the player's cell and the one two over along +x.
static void raise_the_cell_ahead(void)
{
    const int cell = forest_cell(game.player.x + FOREST_TILE_WIDTH, game.player.z);
    game.forest.tiles[cell].height = 2;
}

// whatIsProjectileObstruction is the Ground and Object layers; every preview weapon has useVision set.
static void an_enemy_behind_raised_ground_is_skipped(void)
{
    for (unsigned i = 0; i < 4; ++i) {
        reset(AIMED[i]);
        place(0, 12.5f, 0);
        place(1, 0, 9);
        assert(first_target() == 0);
        reset(AIMED[i]);
        raise_the_cell_ahead();
        place(0, 12.5f, 0);
        place(1, 0, 9);
        assert(first_target() == 1);
        reset(AIMED[i]);
        raise_the_cell_ahead();
        place(0, 12.5f, 0);
        assert(first_target() == -1);
    }
    // Feet above the ridge see over it.
    reset(WEAPON_REVOLVER);
    raise_the_cell_ahead();
    game.forest.tiles[forest_cell(game.player.x, game.player.z)].height = 3;
    game.forest.tiles[forest_cell(game.player.x + 12.5f, game.player.z)].height = 3;
    game.player_height = 3 * FOREST_TILE_RISE;
    place(0, 12.5f, 0);
    assert(first_target() == 0);
}

// Only a higher score replaces the pick; the PC's order within a tie is the physics engine's.
static void ties_go_to_the_lowest_slot(void)
{
    for (unsigned i = 0; i < AIMED_COUNT; ++i) {
        reset(AIMED[i]);
        place(3, 3, 1);
        place(2, 3, -1);
        assert(first_target() == 2);
    }
}

static void with_nothing_in_reach_the_aim_is_kept(void)
{
    for (unsigned i = 0; i < AIMED_COUNT; ++i) {
        reset(AIMED[i]);
        place(0, 14, 0);
        const CombatVec aim = game.aim;
        assert(first_target() == -1);
        assert(game.aim.x == aim.x && game.aim.z == aim.z);
    }
    reset(WEAPON_SHOTGUN);
    place(0, 0, -8);
    tick(1);
    assert(game.cone.count && game.cone.center[0].x > game.player.x && game.cone.center[0].z == game.player.z);
}

// ProjectileShotgun.GetAttackDir 0x4F24B0 targets as a first shot, both blasts.
static void the_shotgun_takes_the_scored_enemy(void)
{
    reset(WEAPON_SHOTGUN);
    place(0, 0, 3);
    place(1, 5, 0);
    tick(1);
    assert(game.enemies[1].hp < FAR_HP && game.enemies[0].hp == FAR_HP);
}

// GetRandomEnemy 0x41CEC0 walks on from a random start to the first enemy in sight.
static void later_shots_never_pick_a_hidden_enemy(void)
{
    unsigned seen = 0;
    for (uint32_t seed = 1; seed < 20; ++seed) {
        reset(WEAPON_REVOLVER);
        game.offense_rng.state = seed * 2654435761u;
        raise_the_cell_ahead();
        place(0, 12.5f, 0);
        place(1, 0, 9);
        place(2, -9, 0);
        for (unsigned i = 0; i < 70; ++i) {
            tick(1);
            for (unsigned s = 0; s < COMBAT_SHOT_CAPACITY; ++s) {
                if (!game.shots[s].ticks_left)
                    continue;
                assert(game.shots[s].direction.x < 0.99f);
                seen |= game.shots[s].direction.z > 0.99f ? 1 : game.shots[s].direction.x < -0.99f ? 2 : 0;
            }
        }
    }
    assert(seen == 3);
}

// ProjectileBluetooth.FindMovementDirection 0x4E5EC0 retargets as a later shot, never the enemy just struck.
static void a_dagger_bounces_to_a_random_other_enemy(void)
{
    unsigned struck[3] = {0};
    for (uint32_t seed = 1; seed < 40; ++seed) {
        reset(WEAPON_DAGGER);
        game.offense_rng.state = seed * 2654435761u;
        place(0, 3, 0);
        tick(1);
        game.weapons[0].cooldown = 100000;
        place(1, 4, 0);
        place(2, 7, 0);
        tick(90);
        for (unsigned slot = 0; slot < 3; ++slot)
            struck[slot] += (FAR_HP - game.enemies[slot].hp) / CONTENT_WEAPON_BluetoothDagger_DAMAGE;
        assert(FAR_HP - game.enemies[0].hp == CONTENT_WEAPON_BluetoothDagger_DAMAGE);
    }
    assert(struck[1] && struck[2] && struck[1] + struck[2] == struck[0]);
}

// The Revolver is a ProjectileBasic like the Bone: FindMovementDirection 0x44A7F0 excludes no one.
static void a_bouncing_bullet_picks_any_enemy(void)
{
    bool other = false, wasted = false;
    for (uint32_t seed = 1; seed < 40; ++seed) {
        reset(WEAPON_REVOLVER);
        game.offense_rng.state = seed * 2654435761u;
        game.upgrades.weapon_flat[WEAPON_REVOLVER][STAT_PROJECTILE_BOUNCES] = 1;
        place(0, 4, 0);
        tick(1);
        game.weapons[0].pending = 0;
        game.weapons[0].cooldown = 100000;
        place(1, 4, 4);
        tick(120);
        assert(FAR_HP - game.enemies[0].hp == CONTENT_WEAPON_Revolver_DAMAGE);
        other |= game.enemies[1].hp < FAR_HP;
        wasted |= game.enemies[1].hp == FAR_HP;
    }
    assert(other && wasted);
}

// Before the first move the facing is away from the camera, as on entering a later stage.
static void a_run_starts_with_a_facing(void)
{
    combat_start_forest(&game, 495261);
    assert(game.facing.x == 0 && game.facing.z == -1);
}

int main(void)
{
    a_run_starts_with_a_facing();
    an_enemy_ahead_beats_a_nearer_one_to_the_side();
    a_close_enemy_behind_or_beside_the_player_comes_first();
    bosses_and_minibosses_gain_half_a_point();
    an_enemy_behind_raised_ground_is_skipped();
    ties_go_to_the_lowest_slot();
    with_nothing_in_reach_the_aim_is_kept();
    the_shotgun_takes_the_scored_enemy();
    later_shots_never_pick_a_hidden_enemy();
    a_dagger_bounces_to_a_random_other_enemy();
    a_bouncing_bullet_picks_any_enemy();
}
