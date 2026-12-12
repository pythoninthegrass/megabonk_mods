#include <stdio.h>
#include "vr/vr_gfx.h"
#include "scene.h"

static int amber(int x)
{
    unsigned char pixel[4];
    if (vr_gfx_read_pixels(x, 272, 1, 1, pixel) != VR_OK)
        return -1;
    return pixel[0] > 220 && pixel[1] > 120 && pixel[2] < 100;
}

int main(void)
{
    vr_gfx_desc screen = {960, 544, 0};
    if (vr_gfx_init(&screen) != VR_OK)
        return 1;
    for (unsigned tick = 0; tick <= 240; tick += 60) {
        int x = 120 + 6 * (tick <= 120 ? tick : 240 - tick);
        if (draw_scene(tick) || amber(x) != 1 || amber(x == 120 ? 480 : 120) != 0) {
            fprintf(stderr, "Unexpected marker at tick %u\n", tick);
            return 1;
        }
    }
    vr_gfx_shutdown();
    return 0;
}
