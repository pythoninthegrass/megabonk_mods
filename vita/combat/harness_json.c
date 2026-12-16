#include "harness_json.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { NEST_MAX = 8, NUMBER_MAX = 32, KEY_MAX = 16 };

typedef struct {
    const char *p, *end;
} Scan;

typedef struct {
    bool found;
    const char *start, *end;
} Field;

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

// Walks the one top-level object; when key is given, field gets the last value stored under it.
static bool scan_object(const char *text, size_t length, const char *key, Field *field)
{
    Scan s = {text, text + length};
    *field = (Field){0};
    skip_space(&s);
    if (s.p >= s.end || *s.p++ != '{')
        return false;
    skip_space(&s);
    if (s.p < s.end && *s.p == '}') {
        ++s.p;
    } else {
        for (;;) {
            char name[KEY_MAX];
            bool name_truncated = false;
            skip_space(&s);
            if (!read_string(&s, name, sizeof name, &name_truncated))
                return false;
            skip_space(&s);
            if (s.p >= s.end || *s.p++ != ':')
                return false;
            skip_space(&s);
            const char *start = s.p;
            if (!skip_value(&s))
                return false;
            if (key && !name_truncated && !strcmp(name, key))
                *field = (Field){true, start, s.p};
            skip_space(&s);
            if (s.p >= s.end)
                return false;
            if (*s.p == ',') {
                ++s.p;
                continue;
            }
            if (*s.p++ == '}')
                break;
            return false;
        }
    }
    skip_space(&s);
    return s.p == s.end;
}

static bool is_null(const Field *field)
{
    return field->end - field->start == 4 && !memcmp(field->start, "null", 4);
}

static FieldStatus lookup(const char *text, size_t length, const char *key, Field *field)
{
    if (!scan_object(text, length, key, field) || !field->found || is_null(field))
        return FIELD_ABSENT;
    return FIELD_OK;
}

bool json_validate(const char *text, size_t length)
{
    Field field;
    return scan_object(text, length, NULL, &field);
}

bool json_has(const char *text, size_t length, const char *key)
{
    Field field;
    return scan_object(text, length, key, &field) && field.found;
}

FieldStatus json_string(const char *text, size_t length, const char *key, char *out, size_t size, bool *truncated)
{
    Field field;
    if (lookup(text, length, key, &field) == FIELD_ABSENT)
        return FIELD_ABSENT;
    Scan s = {field.start, field.end};
    *truncated = false;
    return read_string(&s, out, size, truncated) ? FIELD_OK : FIELD_BAD;
}

FieldStatus json_bool(const char *text, size_t length, const char *key, bool *out)
{
    Field field;
    if (lookup(text, length, key, &field) == FIELD_ABSENT)
        return FIELD_ABSENT;
    const size_t n = (size_t)(field.end - field.start);
    if (n == 4 && !memcmp(field.start, "true", 4))
        *out = true;
    else if (n == 5 && !memcmp(field.start, "false", 5))
        *out = false;
    else
        return FIELD_BAD;
    return FIELD_OK;
}

// Parses one JSON number token that ends at end; hex, infinity and nan spellings are refused.
static bool parse_number(const char *start, const char *end, double *out)
{
    char token[NUMBER_MAX];
    const size_t n = (size_t)(end - start);
    if (!n || n >= sizeof token || !(*start == '-' || (*start >= '0' && *start <= '9')))
        return false;
    for (size_t i = 0; i < n; ++i) {
        if (!strchr("0123456789+-.eE", start[i]))
            return false;
        token[i] = start[i];
    }
    token[n] = 0;
    char *stop;
    const double value = strtod(token, &stop);
    if (*stop || !isfinite(value))
        return false;
    *out = value;
    return true;
}

FieldStatus json_number(const char *text, size_t length, const char *key, double *out)
{
    Field field;
    if (lookup(text, length, key, &field) == FIELD_ABSENT)
        return FIELD_ABSENT;
    return parse_number(field.start, field.end, out) ? FIELD_OK : FIELD_BAD;
}

static bool whole_number(double value, long *out)
{
    if (value != floor(value) || value < (double)INT_MIN || value > (double)INT_MAX)
        return false;
    *out = (long)value;
    return true;
}

FieldStatus json_integer(const char *text, size_t length, const char *key, long *out)
{
    double value;
    FieldStatus status = json_number(text, length, key, &value);
    if (status != FIELD_OK)
        return status;
    return whole_number(value, out) ? FIELD_OK : FIELD_BAD;
}

FieldStatus json_numbers(const char *text, size_t length, const char *key, double *out, unsigned count, bool integers)
{
    Field field;
    if (lookup(text, length, key, &field) == FIELD_ABSENT)
        return FIELD_ABSENT;
    Scan s = {field.start, field.end};
    if (*s.p++ != '[')
        return FIELD_BAD;
    for (unsigned i = 0; i < count; ++i) {
        skip_space(&s);
        const char *start = s.p;
        while (s.p < s.end && *s.p != ',' && *s.p != ']' && *s.p != ' ' && *s.p != '\t' && *s.p != '\r' && *s.p != '\n')
            ++s.p;
        long whole;
        if (!parse_number(start, s.p, &out[i]) || (integers && !whole_number(out[i], &whole)))
            return FIELD_BAD;
        skip_space(&s);
        if (s.p >= s.end || *s.p++ != (i + 1 < count ? ',' : ']'))
            return FIELD_BAD;
    }
    return s.p == s.end ? FIELD_OK : FIELD_BAD;
}
