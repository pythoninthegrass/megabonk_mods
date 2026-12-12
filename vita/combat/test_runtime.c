#include <assert.h>
#include "runtime.h"

int main(void)
{
    vr_input_state pad = {.left_x = -0.5f, .left_y = 0.75f, .right_x = 1, .right_y = -1,
                          .buttons = VR_BTN_CROSS | VR_BTN_START | VR_BTN_UP};
    CombatInput input = runtime_input(&pad);
    assert(input.move.x == -0.5f && input.move.z == 0.75f);
    assert(input.aim.x == 1 && input.aim.z == -1);
    assert(runtime_pressed(&pad, VR_BTN_START) == (VR_BTN_CROSS | VR_BTN_UP));
    assert(runtime_pressed(&pad, pad.buttons) == 0);
    return 0;
}
