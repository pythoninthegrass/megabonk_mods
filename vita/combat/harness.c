#include "harness.h"

#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "harness_json.h"

enum { VERB_MAX = 64, NAME_MAX_LENGTH = 96, PATH_MAX_LENGTH = 512, SCAN_LIMIT = 64, ERROR_MAX = 128, LISTED_MAX = 8,
       STRING_ARG_MAX = 32 };

typedef struct {
    char *buf;
    size_t capacity, length;
    bool overflow;
} Out;

static void out_format(Out *out, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int n = vsnprintf(out->buf + out->length, out->capacity - out->length, format, args);
    va_end(args);
    if (n < 0 || (size_t)n >= out->capacity - out->length)
        out->overflow = true;
    else
        out->length += (size_t)n;
}

static void out_string(Out *out, const char *text)
{
    out_format(out, "\"");
    for (; *text; ++text) {
        unsigned char c = (unsigned char)*text;
        if (c == '"' || c == '\\')
            out_format(out, "\\%c", c);
        else if (c < 0x20 || c >= 0x7f)
            out_format(out, "?");
        else
            out_format(out, "%c", c);
    }
    out_format(out, "\"");
}


typedef struct {
    const char *text;
    size_t length;
} Args;

// Returns NULL on success after writing the result body, or the error text.
typedef const char *(*Handler)(const HarnessHost *host, const Args *args, Out *out, char *error);

static const char *bool_text(bool value)
{
    return value ? "true" : "false";
}

static void write_assisted(Out *out, const Combat *game)
{
    out_format(out, "\"assisted\":%s", bool_text(game->harness.assisted));
}

// The next encounter's position for interact type encounter, or null where the map has none.
static void write_encounter(Out *out, const Combat *game)
{
#ifdef COMBAT_OFFLINE
    CombatVec at;
    if (combat_next_encounter(game, &at)) {
        out_format(out, "\"encounter\":[%.2f,%.2f],", at.x, at.z);
        return;
    }
#else
    (void)game;
#endif
    out_format(out, "\"encounter\":null,");
}

static const char *enemy_name(CombatEnemyKind kind)
{
    static const char *const names[COMBAT_ENEMY_KIND_COUNT] = {
        [COMBAT_ENEMY_NORMAL] = "enemy",
        [COMBAT_ENEMY_BOSS] = "boss",
        [COMBAT_ENEMY_GHOST] = "ghost",
        [COMBAT_ENEMY_GREATER_GHOST] = "greater-ghost",
        [COMBAT_ENEMY_GHOST_PURPLE] = "ghost-purple",
        [COMBAT_ENEMY_GHOST_RED] = "ghost-red",
        [COMBAT_ENEMY_MUMMY] = "mummy",
        [COMBAT_ENEMY_SCORPION] = "scorpion",
        [COMBAT_ENEMY_SKELETON_KING] = "skeleton-king",
        [COMBAT_ENEMY_GHOSTHAM] = "ghostham",
        [COMBAT_ENEMY_ZOMBIE] = "zombie",
        [COMBAT_ENEMY_HEAD] = "head",
        [COMBAT_ENEMY_SKELETON] = "skeleton",
        [COMBAT_ENEMY_GHOUL] = "ghoul",
        [COMBAT_ENEMY_SKELETON_ARMORED] = "skeleton-armored",
        [COMBAT_ENEMY_OVERTIME_GHOST] = "overtime-ghost",
        [COMBAT_ENEMY_MINIBOSS_GOLEM_SAND] = "miniboss-golem-sand",
        [COMBAT_ENEMY_MINIBOSS_SCORPION] = "miniboss-scorpion",
        [COMBAT_ENEMY_GOBLIN_STRONG] = "enemy-strong",
    };
    return (unsigned)kind < COMBAT_ENEMY_KIND_COUNT && names[kind] ? names[kind] : "unknown";
}

static void write_enemy_counts(Out *out, const Combat *game)
{
    unsigned counts[COMBAT_ENEMY_KIND_COUNT] = {0};
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        const unsigned kind = game->enemies[i].kind;
        if (game->enemies[i].hp && kind < COMBAT_ENEMY_KIND_COUNT)
            ++counts[kind];
    }
    out_format(out, "\"enemyKinds\":{");
    const char *separator = "";
    for (unsigned kind = 0; kind < COMBAT_ENEMY_KIND_COUNT; ++kind) {
        if (!counts[kind])
            continue;
        out_format(out, "%s\"%s\":%u", separator, enemy_name(kind), counts[kind]);
        separator = ",";
    }
    out_format(out, "},");
}

#ifdef COMBAT_OFFLINE
static const char *const ALTAR_NAMES[ALTAR_KINDS] = {"magnet shrine", "moai shrine", "balance shrine", "cursed shrine"};

static void write_altars(Out *out, const Combat *game)
{
    out_format(out, "\"bossCurses\":%u,\"altars\":%u,\"nextAltar\":", game->boss_curses, game->altar_count);
    unsigned next = 0;
    while (next < game->altar_count && game->altars[next].used)
        ++next;
    if (next < game->altar_count)
        out_format(out, "{\"type\":\"%s\",\"position\":[%.2f,%.2f]},", ALTAR_NAMES[game->altars[next].kind],
                   game->altars[next].position.x, game->altars[next].position.z);
    else
        out_format(out, "null,");
}

static void write_shrines(Out *out, const Combat *game)
{
    out_format(out, "\"shrines\":%u,\"nextShrine\":", game->shrine_count);
    unsigned next = 0;
    while (next < game->shrine_count && game->shrines[next].completed)
        ++next;
    float charge = 0;
    for (unsigned i = 0; i < game->shrine_count; ++i)
        if (!game->shrines[i].completed)
            charge = fmaxf(charge, game->shrines[i].progress);
    if (next < game->shrine_count)
        out_format(out, "[%.2f,%.2f]", game->shrines[next].position.x, game->shrines[next].position.z);
    else
        out_format(out, "null");
    out_format(out, ",\"charge\":%.2f,\"shrineOffers\":", charge);
    if (game->phase != COMBAT_SHRINE) {
        out_format(out, "null,");
        return;
    }
    out_format(out, "[");
    for (unsigned i = 0; i < game->offer_count; ++i) {
        char reward[64];
        shrines_describe(game, i, reward, sizeof reward);
        out_format(out, i ? "," : "");
        out_string(out, reward);
    }
    out_format(out, "],");
}

static void write_pots(Out *out, const Combat *game)
{
    out_format(out, "\"pots\":%u,\"brokenPots\":%u,\"nextPot\":", game->pot_count, game->pots_broken);
    unsigned next = 0;
    while (next < game->pot_count && game->pots[next].broken)
        ++next;
    if (next < game->pot_count)
        out_format(out, "[%.2f,%.2f],", game->pots[next].position.x, game->pots[next].position.z);
    else
        out_format(out, "null,");
    out_format(out, "\"healthPickups\":[");
    const char *comma = "";
    for (unsigned i = 0; i < game->pot_count; ++i)
        if (game->pots[i].health_at) {
            out_format(out, "%s[%.2f,%.2f]", comma, game->pots[i].position.x, game->pots[i].position.z);
            comma = ",";
        }
    out_format(out, "],");
}

static void write_loot(Out *out, const Combat *game)
{
    out_format(out, "\"gold\":%u,\"chests\":%u,\"nextChest\":", (unsigned)game->gold, game->chest_count);
    unsigned next = 0;
    while (next < game->chest_count && game->chests[next].opened)
        ++next;
    if (next < game->chest_count)
        out_format(out, "[%.2f,%.2f]", game->chests[next].position.x, game->chests[next].position.z);
    else
        out_format(out, "null");
    out_format(out, ",\"offered\":");
    if (game->phase == COMBAT_CHEST)
        out_string(out, loot_item(game->offered_item)->name);
    else
        out_format(out, "null");
    out_format(out, ",\"items\":{");
    const char *separator = "";
    for (unsigned item = 0; item < ITEM_COUNT; ++item) {
        if (!game->items[item])
            continue;
        out_format(out, "%s\"%s\":%u", separator, loot_item(item)->name, game->items[item]);
        separator = ",";
    }
    out_format(out, "},");
}
#endif

static void write_state(Out *out, const Combat *game, const CombatView *view)
{
    out_format(out, "{\"screen\":%d,\"phase\":%d,\"tick\":%u,\"player\":{\"position\":[%.2f,%.2f]", (int)view->screen,
               (int)game->phase, game->ticks, game->player.x, game->player.z);
#ifdef COMBAT_OFFLINE
    out_format(out, ",\"height\":%.2f", game->player_height);
#endif
    out_format(out, "},");
#ifdef COMBAT_OFFLINE
    out_format(out, "\"paused\":%s,", bool_text(view->paused));
    out_format(out, "\"tier\":%u,\"stage\":%u,\"shield\":%u,", game->tier, game->stage, (unsigned)game->shield);
    if (game->desert_active) {
        const RenderDesertStats stats = render_desert_stats();
        out_format(out, "\"desertRender\":{\"billboards\":%u,\"scenery\":%u,\"terrainVertices\":%u,"
                        "\"waterVertices\":%u,\"texturedSurface\":%s},",
                   stats.billboards, stats.scenery, stats.terrain_vertices, stats.water_vertices,
                   bool_text(stats.textured_surface));
    }
#else
    out_format(out, "\"tier\":null,\"stage\":null,\"shield\":null,");
#endif
    out_format(out, "\"character\":");
    if (game->character)
        out_string(out, game->character->name);
    else
        out_format(out, "null");
    out_format(out, ",\"health\":%u,\"enemies\":%u,\"bossSpawned\":%s,\"bossDefeated\":%s,\"portalOpen\":%s,", game->health,
               game->live, bool_text(game->boss_spawned), bool_text(game->boss_defeated), bool_text(game->portal_open));
    out_format(out, "\"finalSwarm\":%s,\"finalArena\":%s,\"shrine\":[%.2f,%.2f],", bool_text(game->final_swarm),
               bool_text(game->final_boss), game->spawner.x, game->spawner.z);
#ifdef COMBAT_OFFLINE
    if (game->map == PROGRESS_MAP_GRAVEYARD) {
        const GraveyardCrypt *crypt = &game->crypt;
        const char *const areas[] = {"outdoor", "normal", "timed", "boss-room"};
        out_format(out, "\"crypt\":{\"area\":\"%s\",\"keys\":%u,\"trigger\":[%.2f,%.2f],"
                        "\"timerStarted\":%s,\"limitTicks\":%u,\"overtime\":%s,"
                        "\"bossArmorPercent\":%u,\"bossShields\":%u,\"gateOpen\":%s},",
                   areas[crypt->area], game->keys, crypt->trigger.x, crypt->trigger.z, bool_text(crypt->timer_started),
                   crypt->limit_ticks, bool_text(crypt->overtime_spawned), combat_crypt_armor(game),
                   combat_crypt_shields(game), bool_text(combat_crypt_gate_open(game)));
    }
#endif
#ifdef COMBAT_OFFLINE
    write_loot(out, game);
    write_shrines(out, game);
    write_altars(out, game);
    write_pots(out, game);
#endif
    write_encounter(out, game);
    write_enemy_counts(out, game);
    out_format(out, "\"invulnerable\":%s,\"spawns\":%s,\"frozen\":%s,", bool_text(game->harness.invulnerable),
               bool_text(!game->harness.spawns_off), bool_text(game->harness.frozen));
    write_assisted(out, game);
    out_format(out, "}");
}

static const char *handle_state(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    (void)args;
    (void)error;
    write_state(out, host->game, host->view);
    return NULL;
}

static const char *require_run(const HarnessHost *host)
{
    if (host->view->screen != SCREEN_RUN || !host->game->forest_active)
        return "no run: start a run first";
    return NULL;
}

// For the commands that change the run, which a paused run refuses.
static const char *require_live_run(const HarnessHost *host)
{
#ifdef COMBAT_OFFLINE
    if (host->view->paused)
        return "the run is paused";
#endif
    return require_run(host);
}

static const char *bad_field(char *error, const char *field, const char *requirement)
{
    snprintf(error, ERROR_MAX, "field '%s' must be %s", field, requirement);
    return error;
}

static const char *handle_teleport(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    Combat *game = host->game;
    double values[2];
    const bool has_position = json_has(args->text, args->length, "position");
    const bool has_cell = json_has(args->text, args->length, "cell");
    if (has_position == has_cell)
        return "give exactly one of 'position' (2 numbers, [x, z]) or 'cell' (2 integers, [cx, cz])";
    const char *key = has_position ? "position" : "cell";
    if (json_numbers(args->text, args->length, key, values, 2, has_cell) != FIELD_OK)
        return bad_field(error, key, has_position ? "an array of 2 numbers, [x, z]" : "an array of 2 integers, [cx, cz]");
    const char *refusal = require_live_run(host);
    if (refusal)
        return refusal;
    if (game->phase != COMBAT_PLAY) {
        snprintf(error, ERROR_MAX, "the player is not in play (phase %d)", (int)game->phase);
        return error;
    }
    CombatVec target = {(float)values[0], (float)values[1]};
#ifdef COMBAT_OFFLINE
    if (has_cell && game->desert_active)
        return "there are no cells on Desert: give 'position'";
#endif
    if (has_cell) {
        if (values[0] < 0 || values[0] >= FOREST_SIDE || values[1] < 0 || values[1] >= FOREST_SIDE) {
            snprintf(error, ERROR_MAX, "cell (%.0f,%.0f) is outside the map", values[0], values[1]);
            return error;
        }
        const int cell = (int)values[0] * FOREST_SIDE + (int)values[1];
        target = (CombatVec){forest_center_x(cell), forest_center_z(cell)};
    }
    if (!combat_harness_teleport(game, target)) {
        snprintf(error, ERROR_MAX, "position [%.2f,%.2f] is outside the map", target.x, target.z);
        return error;
    }
    game->harness.assisted = true;
#ifdef COMBAT_OFFLINE
    host->view->pitch_offset = 0;
#endif
    out_format(out, "{\"position\":[%.2f,%.2f],", game->player.x, game->player.z);
    const int cell = forest_cell(game->player.x, game->player.z);
    bool tiles = true;
#ifdef COMBAT_OFFLINE
    tiles = !game->desert_active;
#endif
    if (tiles)
        out_format(out, "\"cell\":[%d,%d],", cell / FOREST_SIDE, cell % FOREST_SIDE);
    else
        out_format(out, "\"cell\":null,");
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}

static void write_flag_result(Out *out, const Combat *game, const char *name, bool value)
{
    out_format(out, "{\"%s\":%s,", name, bool_text(value));
    write_assisted(out, game);
    out_format(out, "}");
}

static const char *set_invulnerable(const HarnessHost *host, Out *out, bool enabled)
{
    host->game->harness.invulnerable = enabled;
    host->game->harness.assisted |= enabled;
    write_flag_result(out, host->game, "invulnerable", enabled);
    return NULL;
}

static const char *handle_invulnerable(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    (void)args;
    (void)error;
    return set_invulnerable(host, out, true);
}

static const char *handle_vulnerable(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    (void)args;
    (void)error;
    return set_invulnerable(host, out, false);
}

// Stops the simulation clock so a staged frame holds still; rendering, teleports and the other commands keep working.
static const char *set_frozen(const HarnessHost *host, Out *out, bool frozen)
{
    const char *refusal = require_run(host);
    if (refusal)
        return refusal;
    host->game->harness.frozen = frozen;
    host->game->harness.assisted |= frozen;
    write_flag_result(out, host->game, "frozen", frozen);
    return NULL;
}

static const char *handle_freeze(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    (void)args;
    (void)error;
    return set_frozen(host, out, true);
}

static const char *handle_resume(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    (void)args;
    (void)error;
    return set_frozen(host, out, false);
}

static const char *handle_spawns(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    (void)error;
    bool enabled;
    if (json_bool(args->text, args->length, "enabled", &enabled) != FIELD_OK)
        return "missing boolean field 'enabled'";
    host->game->harness.spawns_off = !enabled;
    host->game->harness.assisted |= !enabled;
    write_flag_result(out, host->game, "spawns", enabled);
    return NULL;
}

typedef enum { KILL_NEAREST, KILL_ALL, KILL_BOSSES } KillTarget;
typedef struct {
    unsigned id, before, after;
    CombatEnemyKind kind;
} Victim;

static const char *const KILL_TARGETS[] = {"nearest", "all", "bosses"};

static float distance_squared(CombatVec a, CombatVec b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

// Marks the enemies the target names and returns how many.
static unsigned select_victims(const Combat *game, KillTarget target, bool selected[COMBAT_CAPACITY])
{
    unsigned count = 0, nearest = COMBAT_CAPACITY;
    memset(selected, 0, COMBAT_CAPACITY * sizeof *selected);
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        const CombatEnemy *enemy = &game->enemies[i];
        if (!enemy->hp)
            continue;
        if (target == KILL_ALL || (target == KILL_BOSSES && enemy->kind == COMBAT_ENEMY_BOSS)) {
            selected[i] = true;
            ++count;
        } else if (target == KILL_NEAREST &&
                   (nearest == COMBAT_CAPACITY ||
                    distance_squared(enemy->position, game->player) < distance_squared(game->enemies[nearest].position, game->player))) {
            nearest = i;
        }
    }
    if (nearest != COMBAT_CAPACITY) {
        selected[nearest] = true;
        count = 1;
    }
    return count;
}

static const char *handle_kill_enemies(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    Combat *game = host->game;
    char name[STRING_ARG_MAX];
    bool truncated;
    KillTarget target = KILL_ALL;
    bool known = false;
    if (json_string(args->text, args->length, "target", name, sizeof name, &truncated) == FIELD_OK && !truncated) {
        for (unsigned i = 0; i < sizeof KILL_TARGETS / sizeof *KILL_TARGETS; ++i) {
            if (!strcmp(name, KILL_TARGETS[i])) {
                target = (KillTarget)i;
                known = true;
            }
        }
    }
    if (!known)
        return bad_field(error, "target", "one of nearest, all, bosses");
    const char *refusal = require_live_run(host);
    if (refusal)
        return refusal;
    bool selected[COMBAT_CAPACITY];
    const unsigned found = select_victims(game, target, selected);
    Victim listed[LISTED_MAX];
    unsigned killed = 0, bosses = 0, count = 0;
    for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
        if (!selected[i])
            continue;
        const CombatEnemyKind kind = game->enemies[i].kind;
        const unsigned before = game->enemies[i].hp;
        combat_harness_kill_enemy(game, i);
        killed += !game->enemies[i].hp;
        bosses += kind == COMBAT_ENEMY_BOSS;
        if (count < LISTED_MAX)
            listed[count++] = (Victim){game->forest_enemy_id[i], before, game->enemies[i].hp, kind};
    }
    game->harness.assisted |= found > 0;
    out_format(out, "{\"target\":\"%s\",\"found\":%u,\"killed\":%u,\"bossesFound\":%u,\"stageBossDied\":%s,\"truncated\":%s,",
               KILL_TARGETS[target], found, killed, bosses, bool_text(game->boss_defeated), bool_text(found > count));
    write_assisted(out, game);
    out_format(out, ",\"enemies\":[");
    for (unsigned i = 0, at = 0; i < COMBAT_CAPACITY && at < count; ++i) {
        if (!selected[i])
            continue;
        const bool boss = listed[at].kind == COMBAT_ENEMY_BOSS;
        out_format(out, "%s{\"id\":%u,\"name\":\"%s\",\"boss\":%s,\"stageBoss\":%s,\"hpBefore\":%u,\"hpAfter\":%u}", at ? "," : "",
                   listed[at].id, enemy_name(listed[at].kind), bool_text(boss), bool_text(boss && !game->final_boss),
                   listed[at].before, listed[at].after);
        ++at;
    }
    out_format(out, "]}");
    return NULL;
}

typedef enum { INTERACT_NONE, INTERACT_SHRINE, INTERACT_FINAL_ARENA, INTERACT_PORTAL, INTERACT_VICTORY_EXIT,
    INTERACT_CRYPT_LEAVE, INTERACT_DUNGEON_DOOR } InteractKind;

static const char *const INTERACT_NAMES[] = {"", "shrine", "final-arena", "portal", "victory-exit", "crypt-leave", "dungeon-door"};

// The one thing the player could interact with right now, wherever they stand.
static InteractKind interactable(const Combat *game)
{
    if (game->phase != COMBAT_PLAY)
        return INTERACT_NONE;
#ifdef COMBAT_OFFLINE
    if (game->map == PROGRESS_MAP_GRAVEYARD) {
        switch (game->crypt.area) {
        case CRYPT_OUTDOOR: return INTERACT_DUNGEON_DOOR;
        case CRYPT_NORMAL:
        case CRYPT_TIMED: return INTERACT_CRYPT_LEAVE;
        case CRYPT_BOSS_ROOM: return game->portal_open ? INTERACT_VICTORY_EXIT : INTERACT_NONE;
        }
    }
    if (combat_has_final_portal(game))
        return INTERACT_FINAL_ARENA;
#endif
    if (!game->boss_spawned)
        return INTERACT_SHRINE;
    if (game->portal_open)
        return game->final_boss ? INTERACT_VICTORY_EXIT : INTERACT_PORTAL;
    return INTERACT_NONE;
}

// The shrine and the final-arena entrance share one range and one rule in combat_can_interact.
static bool can_interact(const Combat *game, InteractKind kind)
{
    return kind == INTERACT_PORTAL || kind == INTERACT_VICTORY_EXIT || kind == INTERACT_CRYPT_LEAVE ? combat_can_exit(game) : combat_can_interact(game);
}

static bool contains_ignoring_case(const char *text, const char *part)
{
    const size_t length = strlen(part);
    for (; *text; ++text) {
        size_t i = 0;
        while (i < length && text[i] && tolower((unsigned char)text[i]) == tolower((unsigned char)part[i]))
            ++i;
        if (i == length)
            return true;
    }
    return false;
}

static unsigned progress_signature(const Combat *game)
{
    unsigned signature = (unsigned)game->phase | (game->boss_spawned << 4) | (game->final_boss << 5);
#ifdef COMBAT_OFFLINE
    signature |= game->stage << 8 | (unsigned)game->fight_active << 6 | (unsigned)game->crypt.area << 16;
#endif
    return signature;
}

#ifdef COMBAT_OFFLINE
// A Graveyard coffin or Desert grave-chain step, which sits at its own position rather than the shrine's.
static const char *interact_encounter(const HarnessHost *host, const char *type, bool limited, double limit, Out *out, char *error)
{
    Combat *game = host->game;
    CombatVec at;
    const double distance = combat_next_encounter(game, &at) ? sqrt(distance_squared(at, game->player)) : -1;
    if (distance < 0 || (limited && distance > limit)) {
        snprintf(error, ERROR_MAX, "no interactable matched (type=%s, maxDistance=%s)", type, limited ? "limited" : "any");
        return error;
    }
    const bool allowed = game->phase == COMBAT_PLAY && distance <= 5;
    bool interacted = false;
    if (allowed) {
        const unsigned before = progress_signature(game);
        host->interact(host->view);
        interacted = progress_signature(game) != before;
        game->harness.assisted |= interacted;
    }
    out_format(out, "{\"interacted\":%s,", bool_text(interacted));
    if (!interacted)
        out_format(out, "\"reason\":\"the game refuses this interaction from here (out of range or not available)\",");
    out_format(out, "\"name\":\"encounter\",\"type\":\"encounter\",\"distance\":%.2f,\"prompt\":null,\"canInteract\":%s,", distance,
               bool_text(allowed));
    if (interacted)
        out_format(out, "\"result\":true,");
    out_format(out, "\"candidates\":1,");
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}
#endif

#ifdef COMBAT_OFFLINE
// The pressed shrine kind that type names, or ALTAR_KINDS.
static unsigned altar_named(const char *type)
{
    unsigned kind = 0;
    while (kind < ALTAR_KINDS && !contains_ignoring_case(ALTAR_NAMES[kind], type))
        ++kind;
    // "shrine" alone means the boss shrine.
    return contains_ignoring_case("shrine", type) ? ALTAR_KINDS : kind;
}

static const char *interact_altar(const HarnessHost *host, unsigned kind, Out *out)
{
    Combat *game = host->game;
    const int at = combat_nearby_altar(game);
    bool interacted = false;
    if (at >= 0 && game->altars[at].kind == (AltarKind)kind) {
        host->interact(host->view);
        interacted = game->altars[at].used;
        game->harness.assisted |= interacted;
    }
    out_format(out, "{\"interacted\":%s,", bool_text(interacted));
    if (!interacted)
        out_format(out, "\"reason\":\"no unused shrine of that type in reach\",");
    out_format(out, "\"name\":\"%s\",\"type\":\"shrine\",", ALTAR_NAMES[kind]);
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}

static const char *interact_pot(const HarnessHost *host, Out *out)
{
    Combat *game = host->game;
    bool interacted = false;
    if (combat_nearby_pot(game) >= 0) {
        const unsigned before = game->pots_broken;
        host->interact(host->view);
        interacted = game->pots_broken != before;
        game->harness.assisted |= interacted;
    }
    out_format(out, "{\"interacted\":%s,", bool_text(interacted));
    if (!interacted)
        out_format(out, "\"reason\":\"no pot in reach\",");
    out_format(out, "\"name\":\"pot\",\"type\":\"pot\",");
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}

static const char *interact_chest(const HarnessHost *host, Out *out)
{
    Combat *game = host->game;
    bool interacted = false;
    if (combat_nearby_chest(game) >= 0) {
        const unsigned before = progress_signature(game);
        host->interact(host->view);
        interacted = progress_signature(game) != before;
        game->harness.assisted |= interacted;
    }
    out_format(out, "{\"interacted\":%s,", bool_text(interacted));
    if (!interacted)
        out_format(out, "\"reason\":\"no chest in reach, or not enough gold\",");
    out_format(out, "\"name\":\"chest\",\"type\":\"chest\",");
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}
#endif

static const char *handle_interact(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    Combat *game = host->game;
    char type[STRING_ARG_MAX] = "";
    bool truncated = false, force = false, limited = false;
    double limit = 0;
    FieldStatus status = json_string(args->text, args->length, "type", type, sizeof type, &truncated);
    if (status == FIELD_BAD || truncated || (status == FIELD_OK && !*type))
        return bad_field(error, "type", "a non-empty string");
    const FieldStatus limit_status = json_number(args->text, args->length, "maxDistance", &limit);
    if (limit_status == FIELD_BAD || (limit_status == FIELD_OK && limit <= 0))
        return bad_field(error, "maxDistance", "a positive number");
    limited = limit_status == FIELD_OK;
    if (json_bool(args->text, args->length, "force", &force) == FIELD_BAD)
        return bad_field(error, "force", "a boolean");
    if (force)
        return "unsupported: force would skip the game's own interaction rules, which the preview never bypasses";
    const char *refusal = require_live_run(host);
    if (refusal)
        return refusal;
#ifdef COMBAT_OFFLINE
    if (*type && contains_ignoring_case("chest", type))
        return interact_chest(host, out);
    if (*type && contains_ignoring_case("pot", type))
        return interact_pot(host, out);
    if (*type && altar_named(type) < ALTAR_KINDS)
        return interact_altar(host, altar_named(type), out);
    if (*type && contains_ignoring_case("encounter", type))
        return interact_encounter(host, type, limited, limit, out, error);
#endif
    const InteractKind kind = interactable(game);
    const double distance = sqrt(distance_squared(game->spawner, game->player));
    if (kind == INTERACT_NONE || (*type && !contains_ignoring_case(INTERACT_NAMES[kind], type)) || (limited && distance > limit)) {
        snprintf(error, ERROR_MAX, "no interactable matched (type=%s, maxDistance=", *type ? type : "any");
        size_t used = strlen(error);
        if (limited)
            snprintf(error + used, ERROR_MAX - used, "%g)", limit);
        else
            snprintf(error + used, ERROR_MAX - used, "any)");
        return error;
    }
    const bool allowed = can_interact(game, kind);
    bool interacted = false;
    if (allowed) {
        const unsigned before = progress_signature(game);
        host->interact(host->view);
        interacted = progress_signature(game) != before;
        game->harness.assisted |= interacted;
    }
    out_format(out, "{\"interacted\":%s,", bool_text(interacted));
    if (!interacted)
        out_format(out, "\"reason\":\"the game refuses this interaction from here (out of range or not available)\",");
    out_format(out, "\"name\":\"%s\",\"type\":\"%s\",\"distance\":%.2f,\"prompt\":null,\"canInteract\":%s,", INTERACT_NAMES[kind],
               INTERACT_NAMES[kind], distance, bool_text(allowed));
    if (interacted)
        out_format(out, "\"result\":true,");
    out_format(out, "\"candidates\":1,");
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}

static const char *handle_dismiss_levelup(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    Combat *game = host->game;
    long choice = 0;
    if (json_integer(args->text, args->length, "choice", &choice) == FIELD_BAD || choice < 0)
        return bad_field(error, "choice", "a non-negative integer");
    const char *refusal = require_run(host);
    if (refusal)
        return refusal;
#ifdef COMBAT_OFFLINE
    // Choice 0 takes the chest's item and 1 leaves it.
    if (game->phase == COMBAT_CHEST) {
        if (choice > 1)
            return "choice is out of range; a chest offers take (0) or leave (1)";
        const char *item = loot_item(game->offered_item)->name;
        if (choice ? !combat_leave_item(game) : !combat_take_item(game))
            return "the game refused the choice";
        game->harness.assisted = true;
        out_format(out, "{\"dialogWasOpen\":true,\"chosen\":");
        out_string(out, item);
        out_format(out, ",");
        write_assisted(out, game);
        out_format(out, "}");
        return NULL;
    }
#endif
#ifdef COMBAT_OFFLINE
    if (game->phase == COMBAT_SHRINE) {
        if ((unsigned long)choice >= game->offer_count)
            return "choice is out of range for this shrine";
        char reward[64];
        shrines_describe(game, (unsigned)choice, reward, sizeof reward);
        if (!combat_choose(game, (unsigned)choice))
            return "the game refused the choice";
        game->harness.assisted = true;
        out_format(out, "{\"dialogWasOpen\":true,\"chosen\":");
        out_string(out, reward);
        out_format(out, ",");
        write_assisted(out, game);
        out_format(out, "}");
        return NULL;
    }
#endif
    if (game->phase != COMBAT_UPGRADE) {
        out_format(out, "{\"dialogWasOpen\":false,\"chosen\":null,");
        write_assisted(out, game);
        out_format(out, "}");
        return NULL;
    }
    if ((unsigned long)choice >= game->offer_count) {
        snprintf(error, ERROR_MAX, "choice %ld is out of range; the dialog offers %u upgrades", choice, game->offer_count);
        return error;
    }
    const char *chosen = upgrade_name(game->offers[choice].id);
    if (!combat_choose(game, (unsigned)choice))
        return "the game refused the choice";
    game->harness.assisted = true;
    out_format(out, "{\"dialogWasOpen\":true,\"chosen\":");
    out_string(out, chosen);
    out_format(out, ",");
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}

#ifdef COMBAT_OFFLINE
static bool names_match(const char *a, const char *b)
{
    for (;; ++a, ++b) {
        while (*a && !isalnum((unsigned char)*a))
            ++a;
        while (*b && !isalnum((unsigned char)*b))
            ++b;
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return false;
        if (!*a)
            return true;
    }
}

// Reaches a later stage through the game's own boss and portal steps, which is what a played route does.
static const char *advance_to_stage(const HarnessHost *host, unsigned stage, char *error)
{
    Combat *game = host->game;
    while (game->stage < stage) {
        const unsigned from = game->stage;
        if (!combat_harness_teleport(game, game->spawner))
            return "could not stand at the shrine to reach the stage";
        host->interact(host->view);
        for (unsigned i = 0; i < COMBAT_CAPACITY; ++i) {
            if (game->enemies[i].hp && game->enemies[i].kind == COMBAT_ENEMY_BOSS)
                combat_harness_kill_enemy(game, i);
        }
        host->interact(host->view);
        if (game->stage != from + 1) {
            snprintf(error, ERROR_MAX, "stopped at stage %u: the game would not leave stage %u", game->stage, from);
            return error;
        }
    }
    return NULL;
}
#endif

static const char *handle_load_level(const HarnessHost *host, const Args *args, Out *out, char *error)
{
    Combat *game = host->game;
    CombatView *view = host->view;
#ifdef COMBAT_OFFLINE
    static const char *const UNSUPPORTED[] = {"path"};
#else
    static const char *const UNSUPPORTED[] = {"path", "map"};
#endif
    for (unsigned i = 0; i < sizeof UNSUPPORTED / sizeof *UNSUPPORTED; ++i) {
        if (json_has(args->text, args->length, UNSUPPORTED[i])) {
            snprintf(error, ERROR_MAX, "unsupported field '%s': the preview has one Forest map and no level files", UNSUPPORTED[i]);
            return error;
        }
    }
    char name[STRING_ARG_MAX] = "";
    bool truncated = false;
    long tier = 0, stage = 0, seed = 0;
    const FieldStatus named = json_string(args->text, args->length, "character", name, sizeof name, &truncated);
    if (named == FIELD_BAD)
        return bad_field(error, "character", "a string");
    const FieldStatus tiered = json_integer(args->text, args->length, "tier", &tier);
    const FieldStatus staged = json_integer(args->text, args->length, "stageIndex", &stage);
    const FieldStatus seeded = json_integer(args->text, args->length, "seed", &seed);
    long map = 1;
    const FieldStatus mapped = json_integer(args->text, args->length, "map", &map);
    if (mapped == FIELD_BAD)
        return bad_field(error, "map", "an integer");
    if (tiered == FIELD_BAD)
        return bad_field(error, "tier", "an integer");
    if (staged == FIELD_BAD)
        return bad_field(error, "stageIndex", "an integer");
    if (seeded == FIELD_BAD)
        return bad_field(error, "seed", "an integer or null");
#ifdef COMBAT_OFFLINE
    unsigned character = view->character;
    if (tiered == FIELD_ABSENT)
        tier = view->tier;
    if (tier < 0 || tier > 2) {
        snprintf(error, ERROR_MAX, "unsupported tier %ld (the preview has tiers 0 to 2)", tier);
        return error;
    }
    if (stage < 0 || stage > tier) {
        snprintf(error, ERROR_MAX, "unsupported stage %ld for tier %ld (stages 0 to %ld)", stage, tier, tier);
        return error;
    }
    if (named == FIELD_OK) {
        for (character = 0; character < COMBAT_CHARACTER_COUNT; ++character) {
            if (!truncated && names_match(name, COMBAT_CHARACTERS[character]->name))
                break;
        }
        if (character == COMBAT_CHARACTER_COUNT) {
            snprintf(error, ERROR_MAX, "unsupported character '%s' (Sir Oofie, Fox or CL4NK)", name);
            return error;
        }
    }
    if (mapped == FIELD_OK) {
        // The PC's eMap numbers: Forest 1, Desert 2, Graveyard 8.
        if (map != 1 && map != 2 && map != 8) {
            snprintf(error, ERROR_MAX, "unsupported map %ld (Forest 1, Desert 2, Graveyard 8)", map);
            return error;
        }
        view->map = map == 1 ? PROGRESS_MAP_FOREST : map == 2 ? PROGRESS_MAP_DESERT : PROGRESS_MAP_GRAVEYARD;
    }
    view->character = character;
    view->tier = (unsigned)tier;
#else
    if (named == FIELD_OK || tier != 0 || stage != 0)
        return "unsupported: this build has one character and no tiers or stages";
#endif
    uint32_t seed_value = (uint32_t)seed;
    host->start_run(view, seeded == FIELD_OK ? &seed_value : NULL);
    game->harness.assisted = true;
#ifdef COMBAT_OFFLINE
    const char *failure = advance_to_stage(host, (unsigned)stage, error);
    if (failure)
        return failure;
#endif
    out_format(out, "{\"character\":");
    out_string(out, game->character->name);
#ifdef COMBAT_OFFLINE
    out_format(out, ",\"tier\":%u,\"stage\":%u", game->tier, game->stage);
#else
    out_format(out, ",\"tier\":null,\"stage\":null");
#endif
    out_format(out, ",\"seed\":%u,", game->forest_seed);
    write_assisted(out, game);
    out_format(out, "}");
    return NULL;
}

static const struct {
    const char *verb;
    Handler handler;
} COMMANDS[] = {
    {"state", handle_state},
    {"teleport", handle_teleport},
    {"invulnerable", handle_invulnerable},
    {"vulnerable", handle_vulnerable},
    {"spawns", handle_spawns},
    {"freeze", handle_freeze},
    {"resume", handle_resume},
    {"kill-enemies", handle_kill_enemies},
    {"interact", handle_interact},
    {"dismiss-levelup", handle_dismiss_levelup},
    {"load-level", handle_load_level},
};

static void write_failure(Out *out, const char *command, const char *error)
{
    out_format(out, "{\"command\":");
    out_string(out, command);
    out_format(out, ",\"ok\":false,\"error\":");
    out_string(out, error);
    out_format(out, "}");
}

static bool run_verb(const HarnessHost *host, const char *verb, bool truncated, const Args *args, Out *out)
{
    char message[ERROR_MAX + VERB_MAX];
    for (unsigned i = 0; !truncated && i < sizeof COMMANDS / sizeof *COMMANDS; ++i) {
        if (strcmp(verb, COMMANDS[i].verb))
            continue;
        const size_t mark = out->length;
        out_format(out, "{\"command\":\"%s\",\"ok\":true,\"result\":", verb);
        const char *error = COMMANDS[i].handler(host, args, out, message);
        if (!error) {
            out_format(out, "}");
            return !out->overflow;
        }
        out->length = mark;
        out->buf[mark] = 0;
        out->overflow = false;
        write_failure(out, verb, error);
        return false;
    }
    snprintf(message, sizeof message, "unknown command '%s'%s", verb, truncated ? "..." : "");
    write_failure(out, verb, message);
    return false;
}

bool harness_execute(const HarnessHost *host, const char *json, size_t length, char *out_buffer, size_t capacity)
{
    if (!out_buffer || !capacity)
        return false;
    Out out = {out_buffer, capacity, 0, false};
    char verb[VERB_MAX] = "", message[VERB_MAX + 48];
    bool truncated = false, ok = false;
    out_buffer[0] = 0;
    if (!json || length == 0) {
        write_failure(&out, "", "empty command");
    } else if (length > HARNESS_MAX_COMMAND) {
        snprintf(message, sizeof message, "command too large (limit %d bytes)", HARNESS_MAX_COMMAND);
        write_failure(&out, "", message);
    } else if (!json_validate(json, length)) {
        write_failure(&out, "", "malformed command: not a JSON object");
    } else if (json_string(json, length, "command", verb, sizeof verb, &truncated) != FIELD_OK) {
        write_failure(&out, "", "missing string field 'command'");
    } else {
        const Args args = {json, length};
        ok = run_verb(host, verb, truncated, &args, &out);
    }
    if (out.overflow) {
        out_buffer[0] = 0;
        out.length = 0;
        out.overflow = false;
        write_failure(&out, "", "result too large");
        ok = false;
    }
    return ok;
}

static bool join(char *path, const char *root, const char *folder, const char *name)
{
    int n = name ? snprintf(path, PATH_MAX_LENGTH, "%s/%s/%s", root, folder, name)
                 : snprintf(path, PATH_MAX_LENGTH, "%s/%s", root, folder);
    return n > 0 && n < PATH_MAX_LENGTH;
}

bool harness_open(const char *root)
{
    static const char *folders[] = {"commands", "processing", "done", "rejected", "results"};
    char path[PATH_MAX_LENGTH];
    if (strlen(root) >= PATH_MAX_LENGTH - NAME_MAX_LENGTH - 16)
        return false;
    mkdir(root, 0777);
    for (unsigned i = 0; i < sizeof folders / sizeof *folders; ++i) {
        if (!join(path, root, folders[i], NULL))
            return false;
        mkdir(path, 0777);
        struct stat info;
        if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode))
            return false;
    }
    return true;
}

static bool is_command_name(const char *name)
{
    size_t length = strlen(name);
    return length > 5 && length < NAME_MAX_LENGTH && !strcmp(name + length - 5, ".json") && name[0] != '.';
}

// Collects up to budget of the lowest-sorted command names from the first SCAN_LIMIT entries of the folder.
static unsigned collect_names(const char *root, char names[][NAME_MAX_LENGTH], unsigned budget)
{
    char path[PATH_MAX_LENGTH];
    unsigned count = 0, scanned = 0;
    if (!join(path, root, "commands", NULL))
        return 0;
    DIR *directory = opendir(path);
    if (!directory)
        return 0;
    for (struct dirent *entry; scanned < SCAN_LIMIT && (entry = readdir(directory)); ++scanned) {
        if (!is_command_name(entry->d_name))
            continue;
        unsigned at = count;
        while (at > 0 && strcmp(entry->d_name, names[at - 1]) < 0)
            --at;
        if (at >= budget)
            continue;
        unsigned last = count < budget ? count : budget - 1;
        for (unsigned i = last; i > at; --i)
            strcpy(names[i], names[i - 1]);
        strcpy(names[at], entry->d_name);
        if (count < budget)
            ++count;
    }
    closedir(directory);
    return count;
}

static bool write_result(const char *root, const char *name, const char *text)
{
    char path[PATH_MAX_LENGTH], pending[PATH_MAX_LENGTH];
    if (!join(path, root, "results", name) || snprintf(pending, sizeof pending, "%s.tmp", path) >= (int)sizeof pending)
        return false;
    FILE *file = fopen(pending, "wb");
    if (!file)
        return false;
    bool ok = fwrite(text, 1, strlen(text), file) == strlen(text);
    ok = fclose(file) == 0 && ok;
    return ok && rename(pending, path) == 0;
}

static bool answer(const char *root, const char *name, const HarnessHost *host)
{
    char from[PATH_MAX_LENGTH], processing[PATH_MAX_LENGTH], destination[PATH_MAX_LENGTH];
    char text[HARNESS_MAX_COMMAND + 1], result[HARNESS_MAX_RESULT];
    if (!join(from, root, "commands", name) || !join(processing, root, "processing", name) || rename(from, processing) != 0)
        return false;
    size_t length = 0;
    FILE *file = fopen(processing, "rb");
    if (file) {
        length = fread(text, 1, sizeof text, file);
        fclose(file);
    }
    bool ok = harness_execute(host, text, length, result, sizeof result);
    write_result(root, name, result);
    if (join(destination, root, ok ? "done" : "rejected", name))
        rename(processing, destination);
    return true;
}

unsigned harness_poll(const char *root, const HarnessHost *host)
{
    char names[HARNESS_POLL_BUDGET][NAME_MAX_LENGTH];
    unsigned count = collect_names(root, names, HARNESS_POLL_BUDGET), handled = 0;
    for (unsigned i = 0; i < count; ++i)
        handled += answer(root, names[i], host);
    return handled;
}
