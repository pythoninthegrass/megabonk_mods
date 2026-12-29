#include "asset_loader.h"

#include "sprite_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(COMBAT_RUNTIME) && !defined(COMBAT_DESKTOP)
#include <vr/vr_platform.h>
#define asset_log(...) vr_log(VR_LOG_INFO, __VA_ARGS__)
#else
#define asset_log(...) printf(__VA_ARGS__)
#endif

#ifndef COMBAT_OFFLINE
static SpriteTexture g_table[ASSET_SPRITE_CAPACITY];
static int g_count;
#endif

// Bounded copy for fixed-size slot/file buffers; avoids snprintf format-truncation
// warnings when the source may not be provably NUL-terminated.
static void copy_str(char *dst, size_t cap, const char *src)
{
    size_t i = 0;
    while (i + 1 < cap && src[i]) {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

static bool skip_ws(const char **p, const char *end)
{
    while (*p < end) {
        const char c = **p;
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
            break;
        ++*p;
    }
    return *p < end;
}

// Parse a JSON string, copying at most cap-1 chars into out (NUL-terminated).
// out may be NULL to skip the value. Returns false on an unterminated string.
static bool parse_string(const char **p, const char *end, char *out, size_t cap)
{
    if (*p >= end || **p != '"')
        return false;
    ++*p;
    size_t n = 0;
    while (*p < end) {
        const unsigned char c = (unsigned char)**p;
        if (c == '"') {
            ++*p;
            if (out && cap)
                out[n < cap - 1 ? n : cap - 1] = '\0';
            return true;
        }
        if (c == '\\') {
            ++*p;
            if (*p >= end)
                return false;
            const char e = **p;
            ++*p;
            char dec = e;
            bool emit = true;
            if (e == 'n')
                dec = '\n';
            else if (e == 't')
                dec = '\t';
            else if (e == 'r')
                dec = '\r';
            else if (e == 'b')
                dec = '\b';
            else if (e == 'f')
                dec = '\f';
            else if (e == 'u') {
                for (int k = 0; k < 4; ++k) {
                    if (*p >= end)
                        return false;
                    ++*p;
                }
                emit = false;
            }
            if (emit && out && n + 1 < cap)
                out[n++] = dec;
            continue;
        }
        if (out && n + 1 < cap)
            out[n++] = (char)c;
        ++*p;
    }
    return false;
}

// Skip any JSON value (string, number, object, array, literal) without copying.
static bool skip_value(const char **p, const char *end)
{
    if (!skip_ws(p, end) || *p >= end)
        return false;
    const char c = **p;
    if (c == '"')
        return parse_string(p, end, NULL, 0);
    if (c == '{' || c == '[') {
        const char close = (c == '{') ? '}' : ']';
        ++*p;
        if (!skip_ws(p, end))
            return false;
        if (*p < end && **p == close) {
            ++*p;
            return true;
        }
        bool first = true;
        for (;;) {
            if (!skip_ws(p, end) || *p >= end)
                return false;
            if (!first) {
                if (**p != ',')
                    return false;
                ++*p;
                if (!skip_ws(p, end))
                    return false;
            }
            first = false;
            if (c == '{') {
                char key[32];
                if (!parse_string(p, end, key, sizeof(key)))
                    return false;
                if (!skip_ws(p, end) || *p >= end || **p != ':')
                    return false;
                ++*p;
            }
            if (!skip_value(p, end))
                return false;
            if (!skip_ws(p, end) || *p >= end)
                return false;
            if (**p == close) {
                ++*p;
                return true;
            }
        }
    }
    while (*p < end) {
        const char d = **p;
        if (d == ',' || d == '}' || d == ']' || d == ' ' || d == '\t' || d == '\n' || d == '\r')
            break;
        ++*p;
    }
    return true;
}

// Parse one slot object, appending it to entries when both slot and file are present.
static bool parse_slot_object(const char **p, const char *end, AssetEntry *entries, int *count, int capacity)
{
    if (!skip_ws(p, end) || *p >= end || **p != '{')
        return false;
    ++*p;
    char slot[ASSET_SLOT_LEN] = {0};
    char file[ASSET_SLOT_LEN] = {0};
    bool first = true;
    for (;;) {
        if (!skip_ws(p, end) || *p >= end)
            return false;
        if (**p == '}') {
            ++*p;
            break;
        }
        if (!first) {
            if (**p != ',')
                return false;
            ++*p;
            if (!skip_ws(p, end))
                return false;
        }
        first = false;
        char key[32];
        if (!parse_string(p, end, key, sizeof(key)))
            return false;
        if (!skip_ws(p, end) || *p >= end || **p != ':')
            return false;
        ++*p;
        if (!skip_ws(p, end))
            return false;
        if (strcmp(key, "slot") == 0) {
            if (!parse_string(p, end, slot, sizeof(slot)))
                return false;
        } else if (strcmp(key, "file") == 0) {
            if (!parse_string(p, end, file, sizeof(file)))
                return false;
        } else if (!skip_value(p, end)) {
            return false;
        }
    }
    if (slot[0] && file[0] && *count < capacity) {
        copy_str(entries[*count].slot, sizeof(entries[*count].slot), slot);
        copy_str(entries[*count].file, sizeof(entries[*count].file), file);
        ++*count;
    }
    return true;
}

int asset_parse_manifest(const char *json, size_t len, AssetEntry *entries, int capacity)
{
    if (!json || !entries || capacity <= 0)
        return 0;
    const char *p = json;
    const char *end = json + len;
    if (!skip_ws(&p, end) || p >= end || *p != '{')
        return 0;
    ++p;
    int count = 0;
    bool first = true;
    for (;;) {
        if (!skip_ws(&p, end) || p >= end)
            return 0;
        if (*p == '}') {
            ++p;
            break;
        }
        if (!first) {
            if (*p != ',')
                return 0;
            ++p;
            if (!skip_ws(&p, end))
                return 0;
        }
        first = false;
        char key[32];
        if (!parse_string(&p, end, key, sizeof(key)))
            return 0;
        if (!skip_ws(&p, end) || p >= end || *p != ':')
            return 0;
        ++p;
        if (strcmp(key, "slots") == 0) {
            if (!skip_ws(&p, end) || p >= end || *p != '[')
                return 0;
            ++p;
            bool arr_first = true;
            for (;;) {
                if (!skip_ws(&p, end) || p >= end)
                    return 0;
                if (*p == ']') {
                    ++p;
                    break;
                }
                if (!arr_first) {
                    if (*p != ',')
                        return 0;
                    ++p;
                    if (!skip_ws(&p, end))
                        return 0;
                }
                arr_first = false;
                if (!parse_slot_object(&p, end, entries, &count, capacity))
                    return 0;
            }
        } else if (!skip_value(&p, end)) {
            return 0;
        }
    }
    return count;
}

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;
    fseek(file, 0, SEEK_END);
    const long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (length <= 0) {
        fclose(file);
        return NULL;
    }
    unsigned char *data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return data;
}

bool asset_decode_file(const char *path, SpriteTexture *out)
{
    size_t size = 0;
    unsigned char *data = read_file(path, &size);
    if (!data)
        return false;
    unsigned width = 0, height = 0;
    unsigned char *pixels = NULL;
    const bool ok = sprite_png_decode_rgba(data, size, &width, &height, &pixels);
    free(data);
    if (!ok)
        return false;
    out->slot[0] = '\0';
    out->width = width;
    out->height = height;
    out->pixels = pixels;
    return true;
}

#ifdef COMBAT_OFFLINE
int asset_loader_stream(const char *dir, AssetWanted wanted, AssetUpload upload, void *context)
{
    if (!dir)
        return 0;
    char manifest_path[512];
    snprintf(manifest_path, sizeof(manifest_path), "%s/%s", dir, ASSET_MANIFEST_NAME);
    size_t size = 0;
    unsigned char *data = read_file(manifest_path, &size);
    if (!data) {
        asset_log("asset: no manifest at %s, staying graybox\n", manifest_path);
        return 0;
    }
    static AssetEntry entries[ASSET_SPRITE_CAPACITY];
    const int count = asset_parse_manifest((const char *)data, size, entries, ASSET_SPRITE_CAPACITY);
    free(data);
    if (count <= 0) {
        asset_log("asset: manifest empty or malformed at %s, staying graybox\n", manifest_path);
        return 0;
    }
    int loaded = 0;
    for (int i = 0; i < count; ++i) {
        if (!wanted(entries[i].slot, context))
            continue;
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, entries[i].file);
        SpriteTexture tex;
        if (!asset_decode_file(path, &tex)) {
            asset_log("asset: missing or undecodable %s (slot %s), skipped\n", path, entries[i].slot);
            continue;
        }
        copy_str(tex.slot, sizeof(tex.slot), entries[i].slot);
        upload(&tex, context);
        free(tex.pixels);
        ++loaded;
    }
    asset_log("asset: loaded %d sprites from %s\n", loaded, dir);
    return loaded;
}
#else
int asset_loader_load(const char *dir)
{
    g_count = 0;
    if (!dir)
        return 0;
    char manifest_path[512];
    snprintf(manifest_path, sizeof(manifest_path), "%s/%s", dir, ASSET_MANIFEST_NAME);
    size_t size = 0;
    unsigned char *data = read_file(manifest_path, &size);
    if (!data) {
        asset_log("asset: no manifest at %s, staying graybox\n", manifest_path);
        return 0;
    }
    AssetEntry entries[ASSET_SPRITE_CAPACITY];
    const int count = asset_parse_manifest((const char *)data, size, entries, ASSET_SPRITE_CAPACITY);
    free(data);
    if (count <= 0) {
        asset_log("asset: manifest empty or malformed at %s, staying graybox\n", manifest_path);
        return 0;
    }
    int loaded = 0;
    for (int i = 0; i < count; ++i) {
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, entries[i].file);
        SpriteTexture tex;
        if (!asset_decode_file(path, &tex)) {
            asset_log("asset: missing or undecodable %s (slot %s), skipped\n", path, entries[i].slot);
            continue;
        }
        copy_str(g_table[loaded].slot, sizeof(g_table[loaded].slot), entries[i].slot);
        g_table[loaded].width = tex.width;
        g_table[loaded].height = tex.height;
        g_table[loaded].pixels = tex.pixels;
        ++loaded;
    }
    g_count = loaded;
    asset_log("asset: loaded %d of %d sprites from %s\n", loaded, count, dir);
    return loaded;
}

const SpriteTexture *asset_loader_find(const char *slot)
{
    if (!slot)
        return NULL;
    for (int i = 0; i < g_count; ++i) {
        if (strcmp(g_table[i].slot, slot) == 0)
            return &g_table[i];
    }
    return NULL;
}

void asset_loader_free(void)
{
    for (int i = 0; i < g_count; ++i) {
        free(g_table[i].pixels);
        g_table[i].pixels = NULL;
    }
    g_count = 0;
}
#endif
