#ifndef COMBAT_INTERNAL_H
#define COMBAT_INTERNAL_H

#include "combat.h"

// What combat.c does for the triggered items.
void combat_hit_enemy(Combat *game, unsigned target, unsigned damage);
void combat_knock(Combat *game, unsigned slot, CombatVec direction, float knockback);
unsigned combat_item_damage(Combat *game, float base, float proc_coefficient);
void combat_refresh_items(Combat *game, bool sample);
void combat_collect_all_xp(Combat *game);
void combat_collect_pickups(Combat *game);
void combat_drop_orb(Combat *game, CombatVec position, unsigned value);
void combat_heal(Combat *game, float amount);
void combat_gain_xp(Combat *game, int amount);
// A random reachable spot clear of the start, the portal and the encounters.
bool combat_open_spot(const Combat *game, UpgradeRng *rng, CombatVec *at);
bool combat_in_press_reach(const Combat *game, CombatVec at);

// The items' hooks, in the order PlayerHealth.Damage raises them.
void triggers_acquired(Combat *game, unsigned item);
void triggers_tick(Combat *game);
void triggers_damage_called(Combat *game);
void triggers_evaded(Combat *game);
bool triggers_time_frozen(const Combat *game);
bool triggers_immune(const Combat *game);
bool triggers_reflect(Combat *game, unsigned attacker, float damage);
void triggers_survive(Combat *game);
void triggers_damaged(Combat *game);
void triggers_killed(Combat *game, unsigned slot);
void triggers_hurt(Combat *game, unsigned slot);
bool triggers_held(const Combat *game, unsigned slot);
// One of the player's hits: the damage, then the on-hit items its proc coefficient lets answer.
void combat_proc_hit(Combat *game, unsigned slot, unsigned damage, float proc_coefficient, float knockback);
float triggers_strike(Combat *game);

// The stock number of charge shrines for the map and the Beacons held, at random spots.
void combat_place_shrines(Combat *game);
// Within a PC-unit distance of the player, in three dimensions.
bool combat_within_reach(const Combat *game, CombatVec at, float radius);
void shrines_tick(Combat *game);
void shrines_choose(Combat *game, unsigned choice);
// The pressed shrines' spawn, and the press that pays the one in reach.
void combat_place_altars(Combat *game);
bool shrines_press(Combat *game);
// Adds one Chaos Tome stat at a level of the given rarity.
void shrines_chaos(Combat *game, UpgradeRarity rarity);
void pots_place(Combat *game);
bool pots_press(Combat *game);
void pots_collect_health(Combat *game);
void pots_killed(Combat *game, CombatVec at);
bool pots_take_luck_drop(Combat *game);

// The ground's height under a point, in world units.
float combat_surface(const Combat *game, CombatVec at);
// Any of the PC's boss flags: stage and final bosses, minibosses and the special fights.
bool combat_is_boss(const Combat *game, unsigned slot);
// The enemy a volley's index-th shot takes from a point at the given feet height, or COMBAT_CAPACITY with none in sight.
unsigned targeting_pick(Combat *game, CombatVec from, float feet, float range, unsigned index, unsigned exclude);

// Whether the run's enemies take the PC's Tier 1 scaling; every other run keeps the table's stats.
bool scaling_active(const Combat *game);
// A spawn's health in whole points, a hit's damage and a speed in PC units a second, from the table's value and spawn flags.
float scaling_health(const Combat *game, float base, unsigned flags);
float scaling_damage(const Combat *game, float base, unsigned flags);
float scaling_speed(const Combat *game, float base, unsigned flags);

// Puts a kind at its starting health in a free slot; false when the field is full or spawning is off.
bool combat_spawn(Combat *game, CombatEnemyKind kind, unsigned flags);
void spawning_start(Combat *game);
// PC units a second, or 0 for a kind no map buys.
float spawning_speed(CombatEnemyKind kind);
// The stage second's swarm and card draw; miniboss is whether one is due this second.
void spawning_timeline(Combat *game, bool miniboss);
void spawning_tick(Combat *game);
void spawning_crypt(Combat *game);

#endif
