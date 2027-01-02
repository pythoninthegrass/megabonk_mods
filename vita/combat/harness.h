#ifndef COMBAT_HARNESS_H
#define COMBAT_HARNESS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "render.h"

#ifndef COMBAT_FOREST_RUN
#error "the harness drives the Forest run"
#endif

enum { HARNESS_MAX_COMMAND = 512, HARNESS_MAX_RESULT = 2048, HARNESS_POLL_BUDGET = 4 };

// The game and view the harness drives, plus the two run-lifecycle steps that live in the main loop.
typedef struct {
    Combat *game;
    CombatView *view;
    // Starts a run for view->character and view->tier on the run screen; a null seed lets the game pick its own.
    void (*start_run)(CombatView *view, const uint32_t *seed);
    // Does what the interact button does: interact with the shrine, else take the portal.
    void (*interact)(CombatView *view);
} HarnessHost;

// Runs one command and writes its result JSON; returns false when the result is an error.
bool harness_execute(const HarnessHost *host, const char *json, size_t length, char *out, size_t capacity);
// The microseconds a frame adds to the simulation clock at the run's timescale.
unsigned harness_scaled_time(const Combat *game, unsigned elapsed);
// Creates the queue folders under root.
bool harness_open(const char *root);
// Answers up to HARNESS_POLL_BUDGET queued commands and returns how many it moved out of commands/.
unsigned harness_poll(const char *root, const HarnessHost *host);

#endif
