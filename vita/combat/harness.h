#ifndef COMBAT_HARNESS_H
#define COMBAT_HARNESS_H

#include <stdbool.h>
#include <stddef.h>

#include "render.h"

enum { HARNESS_MAX_COMMAND = 512, HARNESS_MAX_RESULT = 1024, HARNESS_POLL_BUDGET = 4 };

// Runs one command and writes its result JSON; returns false when the result is an error.
bool harness_execute(const Combat *game, const CombatView *view, const char *json, size_t length, char *out, size_t capacity);
// Creates the queue folders under root.
bool harness_open(const char *root);
// Answers up to HARNESS_POLL_BUDGET queued commands and returns how many it moved out of commands/.
unsigned harness_poll(const char *root, const Combat *game, const CombatView *view);

#endif
