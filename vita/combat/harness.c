#include "harness.h"

#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

enum { VERB_MAX = 64, NAME_MAX_LENGTH = 96, PATH_MAX_LENGTH = 512, SCAN_LIMIT = 64, NEST_MAX = 8 };

typedef enum { PARSE_OK, PARSE_MALFORMED, PARSE_NO_COMMAND } ParseStatus;

typedef struct {
    const char *p, *end;
} Scan;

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

static void skip_space(Scan *s)
{
    while (s->p < s->end && (*s->p == ' ' || *s->p == '\t' || *s->p == '\r' || *s->p == '\n'))
        ++s->p;
}

// Reads a string at the opening quote into dest (when given), keeping at most size - 1 characters; any \u escape becomes '?'.
static bool read_string(Scan *s, char *dest, size_t size, bool *truncated)
{
    size_t length = 0;
    if (s->p >= s->end || *s->p != '"')
        return false;
    ++s->p;
    while (s->p < s->end) {
        unsigned char c = (unsigned char)*s->p++;
        char decoded = (char)c;
        if (c == '"') {
            if (dest)
                dest[length] = 0;
            return true;
        }
        if (c < 0x20)
            return false;
        if (c == '\\') {
            if (s->p >= s->end)
                return false;
            char escape = *s->p++;
            if (escape == 'u') {
                for (unsigned i = 0; i < 4; ++i) {
                    if (s->p >= s->end || !strchr("0123456789abcdefABCDEF", *s->p) || !*s->p)
                        return false;
                    ++s->p;
                }
                decoded = '?';
            } else if (strchr("\"\\/", escape)) {
                decoded = escape;
            } else if (strchr("bfnrt", escape)) {
                decoded = '?';
            } else {
                return false;
            }
        }
        if (dest && length + 1 < size)
            dest[length++] = decoded;
        else if (truncated)
            *truncated = true;
    }
    return false;
}

static bool skip_value(Scan *s)
{
    char stack[NEST_MAX];
    unsigned depth = 0;
    skip_space(s);
    if (s->p >= s->end)
        return false;
    if (*s->p == '"')
        return read_string(s, NULL, 0, NULL);
    if (*s->p != '{' && *s->p != '[') {
        const char *start = s->p;
        while (s->p < s->end && strchr("-+.0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ", *s->p) && *s->p)
            ++s->p;
        return s->p > start;
    }
    while (s->p < s->end) {
        char c = *s->p;
        if (c == '"') {
            if (!read_string(s, NULL, 0, NULL))
                return false;
            continue;
        }
        ++s->p;
        if (c == '{' || c == '[') {
            if (depth == NEST_MAX)
                return false;
            stack[depth++] = c == '{' ? '}' : ']';
        } else if (c == '}' || c == ']') {
            if (!depth || stack[--depth] != c)
                return false;
            if (!depth)
                return true;
        }
    }
    return false;
}

static ParseStatus parse_command(const char *json, size_t length, char *verb, size_t verb_size, bool *verb_truncated)
{
    Scan s = {json, json + length};
    bool found = false;
    skip_space(&s);
    if (s.p >= s.end || *s.p++ != '{')
        return PARSE_MALFORMED;
    skip_space(&s);
    if (s.p < s.end && *s.p == '}') {
        ++s.p;
    } else {
        for (;;) {
            char key[16];
            bool key_truncated = false;
            skip_space(&s);
            if (!read_string(&s, key, sizeof key, &key_truncated))
                return PARSE_MALFORMED;
            skip_space(&s);
            if (s.p >= s.end || *s.p++ != ':')
                return PARSE_MALFORMED;
            skip_space(&s);
            if (!key_truncated && !strcmp(key, "command") && s.p < s.end && *s.p == '"') {
                *verb_truncated = false;
                if (!read_string(&s, verb, verb_size, verb_truncated))
                    return PARSE_MALFORMED;
                found = true;
            } else {
                if (!key_truncated && !strcmp(key, "command"))
                    found = false;
                if (!skip_value(&s))
                    return PARSE_MALFORMED;
            }
            skip_space(&s);
            if (s.p >= s.end)
                return PARSE_MALFORMED;
            if (*s.p == ',') {
                ++s.p;
                continue;
            }
            if (*s.p++ == '}')
                break;
            return PARSE_MALFORMED;
        }
    }
    skip_space(&s);
    if (s.p != s.end)
        return PARSE_MALFORMED;
    return found ? PARSE_OK : PARSE_NO_COMMAND;
}

static const char *bool_text(bool value)
{
    return value ? "true" : "false";
}

static void write_state(Out *out, const Combat *game, const CombatView *view)
{
    out_format(out, "{\"screen\":%d,\"phase\":%d,\"tick\":%u,\"player\":{\"position\":[%.2f,%.2f]},", (int)view->screen,
               (int)game->phase, game->ticks, game->player.x, game->player.z);
#ifdef COMBAT_OFFLINE
    out_format(out, "\"tier\":%u,\"stage\":%u,\"shield\":%u,", game->tier, game->stage, game->shield);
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
    out_format(out, "\"finalSwarm\":%s,\"finalArena\":%s,\"shrine\":[%.2f,%.2f]}", bool_text(game->final_swarm),
               bool_text(game->final_boss), game->spawner.x, game->spawner.z);
}

static void write_failure(Out *out, const char *command, const char *error)
{
    out_format(out, "{\"command\":");
    out_string(out, command);
    out_format(out, ",\"ok\":false,\"error\":");
    out_string(out, error);
    out_format(out, "}");
}

bool harness_execute(const Combat *game, const CombatView *view, const char *json, size_t length, char *out_buffer, size_t capacity)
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
    } else {
        ParseStatus status = parse_command(json, length, verb, sizeof verb, &truncated);
        if (status == PARSE_MALFORMED) {
            write_failure(&out, "", "malformed command: not a JSON object");
        } else if (status == PARSE_NO_COMMAND) {
            write_failure(&out, "", "missing string field 'command'");
        } else if (!truncated && !strcmp(verb, "state")) {
            out_format(&out, "{\"command\":\"state\",\"ok\":true,\"result\":");
            write_state(&out, game, view);
            out_format(&out, "}");
            ok = !out.overflow;
        } else {
            snprintf(message, sizeof message, "unknown command '%s'%s", verb, truncated ? "..." : "");
            write_failure(&out, verb, message);
        }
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

static bool answer(const char *root, const char *name, const Combat *game, const CombatView *view)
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
    bool ok = harness_execute(game, view, text, length, result, sizeof result);
    write_result(root, name, result);
    if (join(destination, root, ok ? "done" : "rejected", name))
        rename(processing, destination);
    return true;
}

unsigned harness_poll(const char *root, const Combat *game, const CombatView *view)
{
    char names[HARNESS_POLL_BUDGET][NAME_MAX_LENGTH];
    unsigned count = collect_names(root, names, HARNESS_POLL_BUDGET), handled = 0;
    for (unsigned i = 0; i < count; ++i)
        handled += answer(root, names[i], game, view);
    return handled;
}
