#ifndef COMBAT_HARNESS_JSON_H
#define COMBAT_HARNESS_JSON_H

#include <stdbool.h>
#include <stddef.h>

// A missing key or a null value is FIELD_ABSENT; a present value of the wrong type or out of range is FIELD_BAD.
typedef enum { FIELD_ABSENT, FIELD_OK, FIELD_BAD } FieldStatus;

// True when text is one well-formed JSON object nested at most eight deep.
bool json_validate(const char *text, size_t length);
// True when the top-level object has the key, whatever its value.
bool json_has(const char *text, size_t length, const char *key);
// Reads a string, keeping at most size - 1 characters and setting truncated when more were present.
FieldStatus json_string(const char *text, size_t length, const char *key, char *out, size_t size, bool *truncated);
FieldStatus json_bool(const char *text, size_t length, const char *key, bool *out);
// Reads a finite number.
FieldStatus json_number(const char *text, size_t length, const char *key, double *out);
// Reads a whole number that fits in 32 bits.
FieldStatus json_integer(const char *text, size_t length, const char *key, long *out);
// Reads an array of exactly count finite numbers, whole numbers only when integers is set.
FieldStatus json_numbers(const char *text, size_t length, const char *key, double *out, unsigned count, bool integers);

#endif
