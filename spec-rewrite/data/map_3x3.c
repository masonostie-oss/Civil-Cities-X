/* 3x3 Wright Ave x Superior St grey-box map. Blocks are 64 m; world X 0..192 (W->E), Z 0..192 (N->S).
   Every collider lives in the same AABB lists the renderer walks, so what you see is what you hit. */
#include "world.h"
#include "gfx.h"
#define M(n)   FX_FROM_INT(n)
#define MH(n)  FX_FRAC(n, 10)          /* tenths of a metre */
static void bld(World *w, int x0, int z0, int x1, int z1, int h, uint16_t c) {   /* climbable building */
    world_add_box(w, M(x0), 0, M(z0), M(x1), M(h), M(z1), AABB_SOLID | AABB_CLIMBABLE, c, 0);
}
static void prop(World *w, fx32 x0, fx32 z0, fx32 x1, fx32 z1, fx32 y0, fx32 y1, uint16_t c) {
    world_add_box(w, x0, y0, z0, x1, y1, z1, AABB_SOLID, c, 0);
}
void map_build(World *w) {
    const uint16_t BRICK = OW_RGB555(22, 9, 6), BRICK2 = OW_RGB555(20, 8, 6), TAN = OW_RGB555(20, 16, 11),
                   GREY = OW_RGB555(9, 13, 24), RED = OW_RGB555(28, 6, 4), ORANGE = OW_RGB555(31, 16, 2),
                   WOOD = OW_RGB555(12, 7, 3), LEAF = OW_RGB555(4, 15, 6), WHITE = OW_RGB555(28, 28, 28);
    /* (0,0) Campus Edge: two brick dorms with an alley between them */
    bld(w, 8, 8, 28, 22, 12, BRICK);
    bld(w, 36, 8, 56, 22, 12, BRICK2);
    /* (1,0) Wright Ave Strip: fast food + drive-thru lane, gas station + canopy */
    bld(w, 64, 8, 86, 26, 5, RED);
    world_add_box(w, M(111), 0, M(38), M(125), M(4), M(50), AABB_SOLID | AABB_CLIMBABLE, OW_RGB555(26, 26, 10), 0);
    world_add_box(w, M(105), M(4), M(38), M(109), FX_FROM_INT(4) + MH(3), M(50), AABB_SOLID, OW_RGB555(30, 30, 30), 0);   /* canopy */
    prop(w, M(106), M(41), M(106) + MH(8), M(41) + MH(8), 0, MH(13), RED);
    prop(w, M(106), M(46), M(106) + MH(8), M(46) + MH(8), 0, MH(13), RED);
    /* (2,0) Macro Center: big box + huge lot */
    bld(w, 136, 6, 184, 31, 8, GREY);
    /* (0,1) Superior St West: starter apartment, garage, grocery */
    bld(w, 12, 68, 30, 86, 10, TAN);
    bld(w, 31, 70, 44, 86, 4, OW_RGB555(14, 14, 16));
    bld(w, 40, 108, 62, 126, 6, OW_RGB555(9, 19, 11));
    /* (1,1) Main Crossroads: traffic-light poles + benches */
    for (int i = 0; i < 4; i++) {
        int x = i & 1 ? 106 : 86, z = i & 2 ? 106 : 86;
        prop(w, M(x), M(z), M(x) + MH(6), M(z) + MH(6), 0, M(4), OW_RGB555(6, 6, 6));
    }
    prop(w, M(91), M(103), M(94), M(103) + MH(8), 0, MH(5), WOOD);
    prop(w, M(98), M(103), M(101), M(103) + MH(8), 0, MH(5), WOOD);
    prop(w, M(91), M(88), M(94), M(88) + MH(8), 0, MH(5), WOOD);
    /* (2,1) Brick Downtown: coffee shop, three storefronts, alley between them */
    bld(w, 136, 68, 160, 87, 8, OW_RGB555(18, 9, 9));
    bld(w, 164, 68, 172, 87, 8, BRICK);
    bld(w, 173, 68, 181, 87, 7, BRICK2);
    bld(w, 182, 68, 190, 87, 9, BRICK);
    /* (0,2) Trailhead & Woods: 12 stylised trees (trunk collider; canopy is drawn on top by the model code) */
    for (int i = 0; i < 12; i++) {
        fx32 x = M(8 + (i % 6) * 10), z = M(i < 6 ? 131 : 142);
        world_add_box(w, x, 0, z, x + MH(6), M(3), z + MH(6), AABB_SOLID, WOOD, 0);
    }
    (void)LEAF;
    /* river: invisible bank colliders either side of the 12 m bridge corridor */
    world_add_box(w, 0, -M(3), M(148), M(90), M(3), M(176), AABB_SOLID | AABB_WATER, 0, 1);
    world_add_box(w, M(102), -M(3), M(148), M(192), M(3), M(176), AABB_SOLID | AABB_WATER, 0, 1);
    /* (1,2) River Bridge: 1 m guardrails */
    world_add_box(w, M(90), 0, M(146), M(90) + MH(4), M(1), M(178), AABB_SOLID, OW_RGB555(20, 20, 20), 0);
    world_add_box(w, M(102) - MH(4), 0, M(146), M(102), M(1), M(178), AABB_SOLID, OW_RGB555(20, 20, 20), 0);
    /* (2,2) Riverside Park: gazebo (4 posts + roof) and picnic tables */
    for (int i = 0; i < 4; i++) {
        fx32 x = M(i & 1 ? 157 : 150), z = M(i & 2 ? 137 : 130);
        prop(w, x, z, x + MH(4), z + MH(4), 0, M(3), WHITE);
    }
    world_add_box(w, M(149), M(3), M(129), M(158), M(3) + MH(3), M(138), AABB_SOLID, OW_RGB555(24, 8, 6), 0);
    for (int i = 0; i < 3; i++) prop(w, M(164 + i * 8), M(132), M(166) + M(i * 8), M(132) + MH(8), 0, MH(8), WOOD);
    /* perimeter: construction barricades + ROAD CLOSED signs at the four road exits */
    prop(w, 0, M(90), MH(6), M(102), 0, MH(11), ORANGE);
    prop(w, M(192) - MH(6), M(90), M(192), M(102), 0, MH(11), ORANGE);
    prop(w, M(90), 0, M(102), MH(6), 0, MH(11), ORANGE);
    prop(w, M(90), M(192) - MH(6), M(102), M(192), 0, MH(11), ORANGE);
    prop(w, MH(8), M(95), MH(12), M(97), MH(11), M(2), WHITE);
    prop(w, M(192) - MH(12), M(95), M(192) - MH(8), M(97), MH(11), M(2), WHITE);
    prop(w, M(95), MH(8), M(97), MH(12), MH(11), M(2), WHITE);
    prop(w, M(95), M(192) - MH(12), M(97), M(192) - MH(8), MH(11), M(2), WHITE);

    /* triggers (spec section 3; Z of the superior-st doors moved onto the building faces - see DEVIATIONS.md) */
    world_add_trigger(w, TRIG_SAFEHOUSE_DOOR,  M(22),  M(87),  M(1),  M(1), 0);
    world_add_trigger(w, TRIG_GARAGE_DOOR,     M(34),  M(87),  FX_FRAC(5, 2), M(2), 0);
    world_add_trigger(w, TRIG_GROCERY_DOOR,    M(48),  M(108), FX_FRAC(3, 2), M(1), 0);
    world_add_trigger(w, TRIG_DRIVETHRU_LANE,  M(82),  M(36),  M(2),  M(3), 0);
    world_add_trigger(w, TRIG_DRIVETHRU_GUY,   M(82),  M(36),  0, 0, M(80));
    world_add_trigger(w, TRIG_GAS_DOOR,        M(110), M(44),  M(1),  M(1), 0);
    world_add_trigger(w, TRIG_MACRO_DOOR,      M(160), M(32),  M(2),  M(1), 0);
    world_add_trigger(w, TRIG_RACE_MARKER,     M(156), M(52),  M(2),  M(2), 0);
    world_add_trigger(w, TRIG_CAFE_DOOR,       M(148), M(88),  M(1),  M(1), 0);
    world_add_trigger(w, TRIG_DELIVERY_MARKER, M(96),  M(96),  FX_FRAC(3, 2), FX_FRAC(3, 2), 0);
}
