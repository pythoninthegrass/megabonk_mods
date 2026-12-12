#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include "vr/vr_gfx.h"
#include "vr/vr_input.h"
#include "vr/vr_platform.h"
#include "scene.h"
#ifdef ORBIT_GXM
#include <vita2d.h>
#endif

unsigned int _newlib_heap_size_user = 12 * 1024 * 1024;

int main(void)
{
#ifdef ORBIT_GXM
    vr_platform_desc platform = {"orbit-gxm", NULL};
    if (vr_platform_init(&platform) != VR_OK ||
        vita2d_init_advanced_with_msaa(2 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE) < 0)
        return 1;
    vita2d_set_clear_color(0xff240f09);
#else
    vr_platform_desc platform = {"runtime-orbit", NULL};
    vr_gfx_desc screen = {WIDTH, HEIGHT, 0};
    if (vr_platform_init(&platform) != VR_OK || vr_gfx_init(&screen) != VR_OK)
        return 1;
    void *buffers = NULL;
    SceUID block = sceKernelAllocMemBlock("orbit", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,
                                          4 * 1024 * 1024, NULL);
    if (block < 0 || sceKernelGetMemBlockBase(block, &buffers) < 0)
        return 1;
#endif

    vr_log(VR_LOG_INFO, "Orbit start");
    unsigned tick = 0;
    for (unsigned frame = 0; ; ++frame) {
        vr_input_state pad;
        vr_input_poll(&pad);
        if (pad.buttons & VR_BTN_START)
            break;
        int sample = frame <= 240 && frame % 60 == 0;
#ifdef ORBIT_GXM
        if (draw_scene(tick))
            return 1;
        vita2d_swap_buffers();
        if (sample)
            vita2d_wait_rendering_done();
        const uint32_t *pixels = vita2d_get_current_fb();
#else
        uint32_t *pixels = (uint32_t *)buffers + (frame % 2) * WIDTH * HEIGHT;
        if (draw_scene(tick) || vr_gfx_read_pixels(0, 0, WIDTH, HEIGHT, pixels) != VR_OK)
            return 1;
        SceDisplayFrameBuf display = {
            .size = sizeof(display), .base = pixels, .pitch = WIDTH,
            .pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8, .width = WIDTH, .height = HEIGHT
        };
        if (sceDisplaySetFrameBuf(&display, SCE_DISPLAY_SETBUF_NEXTFRAME) < 0 ||
            sceDisplayWaitVblankStart() < 0)
            return 1;
#endif
        if (sample) {
            const uint32_t *row = pixels + 272 * WIDTH;
            vr_log(VR_LOG_INFO, "frame=%u tick=%u left=%08x center=%08x right=%08x",
                   frame, tick, (unsigned)row[120], (unsigned)row[480], (unsigned)row[840]);
        }
        if (!(pad.buttons & VR_BTN_CROSS))
            ++tick;
    }
#ifdef ORBIT_GXM
    vita2d_wait_rendering_done();
    vita2d_fini();
#else
    vr_gfx_shutdown();
#endif
    vr_platform_shutdown();
    return 0;
}
