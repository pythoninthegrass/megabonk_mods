// Behavior cited by Class.Method and RVA from the pinned PC build (Steam 21750826); OpenBonk files cross-check it.
#include "combat.h"

#include "content_tables.h"
#include "forest_progress.h"
#include "unlocks.h"

#include <assert.h>
#include <math.h>
#include <string.h>

enum { FAR_HP = 1000 };

static Combat game;

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 0.001f;
}

// A run holding only the named weapon, on flat ground with no spawns.
static void reset(WeaponKind kind)
{
    memset(&game, 0, sizeof game);
    combat_start_forest(&game, 495261);
    memset(&game.forest, 0, sizeof game.forest);
    memset(game.enemies, 0, sizeof game.enemies);
    game.live = 0;
    game.boss_defeated = true;
    game.player = (CombatVec){4, 4};
    game.upgrades.level[UPGRADE_SWORD] = 0;
    game.upgrades.level[upgrade_for_weapon(kind)] = 1;
    for (unsigned weapon = 0; weapon < WEAPON_COUNT; ++weapon)
        game.upgrades.weapon_flat[weapon][STAT_CRIT_CHANCE] = -10;
}

static void place(unsigned slot, float dx, float dz)
{
    game.enemies[slot] = (CombatEnemy){{game.player.x + dx, game.player.z + dz}, FAR_HP, COMBAT_ENEMY_NORMAL};
    game.forest_enemy_id[slot] = slot + 1;
    ++game.live;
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

static unsigned taken(unsigned slot)
{
    return FAR_HP - game.enemies[slot].hp;
}

static unsigned flying(void)
{
    unsigned count = 0;
    for (unsigned i = 0; i < COMBAT_SHOT_CAPACITY; ++i)
        count += game.shots[i].ticks_left != 0;
    return count;
}

static const CombatShot *shot(unsigned index)
{
    for (unsigned i = 0; i < COMBAT_SHOT_CAPACITY; ++i)
        if (game.shots[i].ticks_left && !index--)
            return &game.shots[i];
    return NULL;
}

// World units a 60 Hz tick: WeaponData speed is PC units per 0.02 s fixed step (ProjectileBase.StepMovement 0x42CBD0).
static float per_tick(float speed)
{
    return speed * 50 / COMBAT_HZ / COMBAT_PC_UNITS_PER_WORLD_UNIT;
}

// InventoryUtility.GetNumAvailableWeaponSlots 0x4200D0: 2 plus the shop's Weapons level, at most 4.
static void slots_are_two_and_the_shop_upgrade_raises_them_to_four(void)
{
    ForestProgress progress = {0};
    assert(unlock_weapon_slots(&progress) == 2);
    assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Weapons", 1));
    assert(unlock_weapon_slots(&progress) == 3);
    assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Weapons", 2));
    assert(unlock_weapon_slots(&progress) == 4);
    assert(forest_progress_set_value(&progress, PROGRESS_SHOP, "Weapons", 9));
    assert(unlock_weapon_slots(&progress) == 4);
    combat_start_forest(&game, 1);
    assert(game.upgrades.weapon_slots == 2 && game.weapon_count == 1 && game.weapons[0].kind == WEAPON_SWORD);
}

// Which unowned weapons level-up offers over many rolls, as a bit per WeaponKind.
static unsigned offered_new(const UpgradeState *state)
{
    unsigned seen = 0;
    UpgradeRng rng = {7};
    for (unsigned roll = 0; roll < 500; ++roll) {
        UpgradeOffer offers[UPGRADE_OFFERS];
        const unsigned count = upgrades_roll(state, &rng, 0, offers);
        for (unsigned i = 0; i < count; ++i) {
            const int kind = upgrade_weapon(offers[i].id);
            if (kind < 0 || state->level[offers[i].id])
                continue;
            assert(offers[i].rarity == RARITY_NEW && offers[i].modifier_count == 0);
            seen |= 1u << kind;
        }
    }
    return seen;
}

// InventoryUtility.GetRandomUpgrades 0x420EF0 and CanUnlockWeapons 0x41FF60.
static void unowned_weapons_are_offered_while_a_slot_is_free(void)
{
    const unsigned fire = 1u << WEAPON_FIRESTAFF, revolver = 1u << WEAPON_REVOLVER, dagger = 1u << WEAPON_DAGGER;
    ForestProgress progress = {0};
    combat_start_forest(&game, 1);
    game.upgrades.locked = unlock_locked_upgrades(&progress);
    // A new profile: the Revolver waits on its quest; the preview offers the Dagger despite its PC lock.
    assert(offered_new(&game.upgrades) == (fire | dagger));
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, "a_revolver", PROGRESS_QUEST_DONE));
    assert(forest_progress_set_value(&progress, PROGRESS_WEAPON, "Revolver", PROGRESS_OWNED));
    game.upgrades.locked = unlock_locked_upgrades(&progress);
    assert(offered_new(&game.upgrades) == (fire | revolver | dagger));
    game.upgrades.level[UPGRADE_FIRESTAFF] = 1;
    assert(offered_new(&game.upgrades) == 0);
    game.upgrades.weapon_slots = 4;
    assert(offered_new(&game.upgrades) == (revolver | dagger));
    game.upgrades.level[UPGRADE_REVOLVER] = game.upgrades.level[UPGRADE_WIRELESS_DAGGER] = 1;
    assert(offered_new(&game.upgrades) == 0);
    char effect[32];
    upgrades_describe(&(UpgradeOffer){.id = UPGRADE_FIRESTAFF}, effect, sizeof effect);
    assert(strcmp(effect, "New weapon") == 0);
}

static void a_chosen_weapon_takes_the_next_slot_and_fires_on_its_own_clock(void)
{
    reset(WEAPON_SWORD);
    game.upgrades.pc_level = 0;
    place(0, 1.5f, 0);
    game.offers[0] = (UpgradeOffer){.id = UPGRADE_FIRESTAFF};
    game.offer_count = 1;
    game.phase = COMBAT_UPGRADE;
    assert(combat_choose(&game, 0));
    assert(game.weapon_count == 2 && game.weapons[0].kind == WEAPON_SWORD && game.weapons[1].kind == WEAPON_FIRESTAFF);
    tick(1);
    assert(taken(0) == CONTENT_WEAPON_Sword_DAMAGE);
    assert(flying() == 1 && shot(0)->weapon == WEAPON_FIRESTAFF);
    assert(game.weapons[0].cooldown != game.weapons[1].cooldown);
}

// ProjectileMelee.TryInit 0x4EE5E0 puts a radius 5.25 zone spawnOffset.z = 2.5 ahead; CheckZone 0x4EDCA0 hits once.
static void the_sword_hits_a_zone_ahead_of_the_player_once_a_swing(void)
{
    reset(WEAPON_SWORD);
    const float ahead = 2.5f / COMBAT_PC_UNITS_PER_WORLD_UNIT, radius = 5.25f / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    place(0, 0.9f, 0);
    place(1, ahead + radius - 0.05f, 0);
    place(2, ahead + radius + 0.05f, 0);
    place(3, ahead - radius - 0.05f, 0);
    tick(1);
    assert(taken(0) == CONTENT_WEAPON_Sword_DAMAGE && taken(1) == CONTENT_WEAPON_Sword_DAMAGE);
    assert(!taken(2) && !taken(3) && !flying());
    tick(20);
    assert(taken(0) == CONTENT_WEAPON_Sword_DAMAGE);
}

// ProjectileBasic.TryInit 0x44AC00 aims once; six bullets a volley from WeaponData and WeaponUtility.GetBurstInterval.
static void revolver_bullets_fly_straight_in_a_burst(void)
{
    reset(WEAPON_REVOLVER);
    place(0, 8, 0);
    tick(1);
    assert(flying() == 1);
    const CombatVec start = shot(0)->position;
    game.enemies[0].position.z += 3;
    tick(3);
    assert(close_to(shot(0)->position.z, start.z));
    assert(close_to(shot(0)->position.x - start.x, 3 * per_tick(CONTENT_WEAPON_Revolver_PROJECTILE_SPEED)));
    game.enemies[0].position.z -= 3;
    tick(70);
    assert(game.run_stats[RUN_STAT_PROJECTILES] == CONTENT_WEAPON_Revolver_PROJECTILES);
}

static void a_bullet_hits_what_stands_in_its_line_and_stops(void)
{
    reset(WEAPON_REVOLVER);
    place(0, 4, 0);
    tick(1);
    game.enemies[0].position = (CombatVec){game.player.x, game.player.z + 9};
    place(1, 3, 0);
    tick(9);
    assert(taken(1) == CONTENT_WEAPON_Revolver_DAMAGE && !taken(0) && !flying());
}

// WeaponAttack.SpawnProjectile 0x4506F0 skips a shot with nothing in WeaponData.spawnProjectileRange.
static void revolver_and_dagger_wait_for_an_enemy_in_range(void)
{
    const float range = CONTENT_WEAPON_Revolver_SPAWN_RANGE / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    const WeaponKind kinds[] = {WEAPON_REVOLVER, WEAPON_DAGGER};
    for (unsigned i = 0; i < 2; ++i) {
        reset(kinds[i]);
        place(0, range + 0.2f, 0);
        tick(1);
        assert(!flying());
        reset(kinds[i]);
        place(0, range - 0.2f, 0);
        tick(1);
        assert(flying() == 1);
    }
}

// EnemyTargeting.GetEnemy 0x41CA60: the first bullet takes the targeted enemy, later ones mostly a random one.
static void later_bullets_of_a_volley_can_pick_another_enemy(void)
{
    reset(WEAPON_REVOLVER);
    place(0, 8, 0);
    place(1, 0, 12);
    tick(1);
    assert(close_to(shot(0)->direction.x, 1));
    bool other = false;
    for (unsigned i = 0; i < 70; ++i) {
        tick(1);
        for (unsigned s = 0; s < flying(); ++s)
            other |= close_to(shot(s)->direction.z, 1);
    }
    assert(other);
}

// ProjectileExploding.Hitscan 0x4EB100: radius 5, the struck enemy takes it all and the rest 0.75. No Burn is applied.
static void the_firestaff_fireball_explodes_on_contact_without_burning(void)
{
    const float radius = 5 / COMBAT_PC_UNITS_PER_WORLD_UNIT;
    reset(WEAPON_FIRESTAFF);
    place(0, 4, 0);
    place(1, 4, radius - 0.3f);
    place(2, 4, radius + 0.4f);
    tick(1);
    assert(flying() == 1 && close_to(shot(0)->direction.x, 1));
    const float x = shot(0)->position.x;
    tick(1);
    assert(close_to(shot(0)->position.x - x, per_tick(CONTENT_WEAPON_FireStaff_PROJECTILE_SPEED)));
    tick(40);
    assert(!flying());
    assert(taken(0) == CONTENT_WEAPON_FireStaff_DAMAGE);
    assert(taken(1) == (unsigned)roundf(CONTENT_WEAPON_FireStaff_DAMAGE * 0.75f));
    assert(!taken(2));
    const unsigned hp = game.enemies[0].hp;
    game.weapons[0].cooldown = 1000000;
    tick(5 * COMBAT_HZ);
    assert(game.enemies[0].hp == hp);
}

// ProjectileBluetooth.StepMovement 0x4E65D0 follows its target and HitTarget 0x4E6320 bounces once to another.
static void the_dagger_homes_and_bounces(void)
{
    reset(WEAPON_DAGGER);
    place(0, 3, 0);
    tick(1);
    assert(flying() == 1);
    game.enemies[0].position = (CombatVec){game.player.x, game.player.z + 3};
    place(1, -3, 0);
    tick(1);
    assert(shot(0)->position.z > game.player.z);
    tick(60);
    assert(taken(0) == CONTENT_WEAPON_BluetoothDagger_DAMAGE && taken(1) == CONTENT_WEAPON_BluetoothDagger_DAMAGE);
    assert(!flying());
}

// WeaponUtility.GetDamage 0x4354B0 reads the attacking weapon's own stats.
static void an_upgrade_changes_only_its_own_weapon(void)
{
    reset(WEAPON_SWORD);
    game.upgrades.level[UPGRADE_WIRELESS_DAGGER] = 1;
    UpgradeOffer offer = {.id = UPGRADE_SWORD, .rarity = RARITY_COMMON,
                          .modifiers = {{STAT_DAMAGE, MODIFY_FLAT, 5}}, .modifier_count = 1};
    upgrades_apply(&game.upgrades, &offer);
    assert(game.upgrades.weapon_flat[WEAPON_SWORD][STAT_DAMAGE] == 5);
    assert(game.upgrades.weapon_flat[WEAPON_DAGGER][STAT_DAMAGE] == 0);
}

// TrackStats counts the sword's and the Firestaff's kills by the damage source, whoever holds the weapon.
static void kill_counters_follow_the_weapon_not_the_character(void)
{
    reset(WEAPON_FIRESTAFF);
    place(0, 3, 0);
    game.enemies[0].hp = 1;
    tick(30);
    assert(!game.enemies[0].hp);
    assert(game.run_stats[RUN_STAT_FIRE_KILLS] == 1 && !game.run_stats[RUN_STAT_SWORD_KILLS]);
    assert(game.run_stats[RUN_STAT_SIR_OOFIE_KILLS] == 1);
}

int main(void)
{
    slots_are_two_and_the_shop_upgrade_raises_them_to_four();
    unowned_weapons_are_offered_while_a_slot_is_free();
    a_chosen_weapon_takes_the_next_slot_and_fires_on_its_own_clock();
    the_sword_hits_a_zone_ahead_of_the_player_once_a_swing();
    revolver_bullets_fly_straight_in_a_burst();
    a_bullet_hits_what_stands_in_its_line_and_stops();
    revolver_and_dagger_wait_for_an_enemy_in_range();
    later_bullets_of_a_volley_can_pick_another_enemy();
    the_firestaff_fireball_explodes_on_contact_without_burning();
    the_dagger_homes_and_bounces();
    an_upgrade_changes_only_its_own_weapon();
    kill_counters_follow_the_weapon_not_the_character();
}
