#include <math.h>
#include "vr/vr_gfx.h"
#include "scene.h"

typedef struct {
    float x, y, z, w;
    uint8_t rgba[4];
} Vertex;

static int diamond(const vr_render_state *state, float x, float y, float r, int marker)
{
    static const vr_vertex_layout layout = {
        2, sizeof(Vertex), {{VR_ATTR_POSITION_T, VR_ATTR_FLOAT4, 0},
                            {VR_ATTR_COLOR0, VR_ATTR_UBYTE4_RGBA, 16}}
    };
    uint8_t red = marker ? 255 : 48, blue = marker ? 48 : 255;
    Vertex vertices[] = {
        {x, y-r, 0.5f, 1, {red, 255, blue, 255}},
        {x-r, y, 0.5f, 1, {red, 190, blue, 255}},
        {x+r, y, 0.5f, 1, {red, 190, blue, 255}},
        {x, y+r, 0.5f, 1, {red, 96, blue, 255}}
    };
    vr_draw_desc draw = {.primitive = VR_PRIM_TRIANGLE_STRIP, .layout = &layout,
                         .vertex_data = vertices, .vertex_count = 4, .state = state};
    return vr_gfx_draw(&draw) != VR_OK;
}

int draw_scene(unsigned tick)
{
    const float sky[] = {0.035f, 0.06f, 0.14f, 1};
    vr_render_state state;
    vr_render_state_default(&state);
    state.cull = VR_CULL_NONE;
    state.stages[0].color_op = VR_TOP_SELECT_ARG1;
    state.stages[0].color_arg1 = VR_TARG_DIFFUSE;
    state.stages[0].alpha_arg1 = VR_TARG_DIFFUSE;
    vr_gfx_begin_frame();
    vr_gfx_clear(VR_CLEAR_COLOR | VR_CLEAR_DEPTH, sky, 1);
    unsigned phase = tick % 240;
    float x = 120 + 6 * (phase <= 120 ? phase : 240 - phase);
    int failed = diamond(&state, x, 272, 36, 1);
    for (int i = 0; i < 12 && !failed; ++i) {
        float angle = (phase + 20 * i) * 0.02617994f;
        failed = diamond(&state, x + 94 * cosf(angle), 272 + 94 * sinf(angle), 5 + i, 0);
    }
    vr_gfx_end_frame();
    return failed;
}
