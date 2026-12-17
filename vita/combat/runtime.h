#pragma once

#include "combat.h"
#include <vr/vr_input.h>

static inline CombatInput runtime_input(const vr_input_state *pad)
{
    return (CombatInput){.move = {pad->left_x, pad->left_y}, .aim = {pad->right_x, pad->right_y}};
}

static inline uint32_t runtime_pressed(const vr_input_state *pad, uint32_t previous)
{
    return pad->buttons & ~previous;
}
