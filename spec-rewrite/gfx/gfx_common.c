#include "gfx.h"
/* unit cube: x,y,z in +-0.5 (4.12 => +-2048); vertex colour = grey shade of the face */
#define H 2048
#define V(x, y, z, s) { x, y, z, OW_RGB555(s, s, s), 0, 0 }
static const GfxVertex CUBE_V[20] = {
    V(-H, H,-H,31), V(-H, H, H,31), V( H, H, H,31), V( H, H,-H,31),     /* top   */
    V(-H,-H, H,23), V( H,-H, H,23), V( H, H, H,23), V(-H, H, H,23),     /* +z    */
    V( H,-H,-H,23), V(-H,-H,-H,23), V(-H, H,-H,23), V( H, H,-H,23),     /* -z    */
    V( H,-H, H,19), V( H,-H,-H,19), V( H, H,-H,19), V( H, H, H,19),     /* +x    */
    V(-H,-H,-H,19), V(-H,-H, H,19), V(-H, H, H,19), V(-H, H,-H,19),     /* -x    */
};
static const uint16_t CUBE_I[30] = {
    0,1,2, 0,2,3,  4,5,6, 4,6,7,  8,9,10, 8,10,11,  12,13,14, 12,14,15,  16,17,18, 16,18,19
};
const GfxMesh GFX_MESH_CUBE = { CUBE_V, CUBE_I, 20, 10 };

static int g_tris_this_frame, g_dropped;
int gfx_budget_take(int tris) {
    if (g_tris_this_frame + tris > GFX_TRI_CAP) { g_dropped += tris; return 0; }
    g_tris_this_frame += tris; return 1;
}
void gfx_budget_reset(void) { g_tris_this_frame = 0; g_dropped = 0; }
int gfx_tri_count(void) { return g_tris_this_frame; }
int gfx_tris_dropped(void) { return g_dropped; }
uint16_t gfx_shade(uint16_t c, int n8) {
    return OW_RGB555(OW_R5(c) * n8 / 8, OW_G5(c) * n8 / 8, OW_B5(c) * n8 / 8);
}
void gfx_draw_box(fx32 px, fx32 py, fx32 pz, int yaw, const fx32 off[3], const fx32 size[3], uint16_t color) {
    fx32 s = fx_sin(yaw), c = fx_cos(yaw);
    fx32 pos[3];
    /* local +X maps to world right (c, s); local +Z maps to world back (-s, c) */
    pos[0] = px + fx_mul(off[0], c) - fx_mul(off[2], s);
    pos[1] = py + off[1];
    pos[2] = pz + fx_mul(off[0], s) + fx_mul(off[2], c);
    gfx_draw_mesh(&GFX_MESH_CUBE, pos, yaw, size, color);
}
