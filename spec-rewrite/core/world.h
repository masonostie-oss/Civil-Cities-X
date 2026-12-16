#ifndef WORLD_H
#define WORLD_H
#include "fx32.h"
#include <stdint.h>
#define WORLD_BLOCKS     3
#define BLOCK_M          64
#define WORLD_M          192
#define BLOCK_MAX_AABB   32
#define WORLD_MAX_TRIG   16
#define STEP_HEIGHT      FX_FRAC(1, 2)         /* curbs / low props are walked over */
enum { AABB_SOLID = 1, AABB_CLIMBABLE = 2, AABB_WATER = 4, AABB_TRIGGER = 8 };
typedef struct {
    fx32 min_x, min_y, min_z, max_x, max_y, max_z;
    uint8_t flags, hidden;
    uint16_t color;
} AABB;
typedef struct { AABB box[BLOCK_MAX_AABB]; int count; } Block;

enum { TRIG_NONE = 0, TRIG_SAFEHOUSE_DOOR, TRIG_GARAGE_DOOR, TRIG_GROCERY_DOOR, TRIG_DRIVETHRU_LANE,
       TRIG_DRIVETHRU_GUY, TRIG_GAS_DOOR, TRIG_MACRO_DOOR, TRIG_RACE_MARKER, TRIG_CAFE_DOOR,
       TRIG_DELIVERY_MARKER, TRIG_COUNT };
typedef struct { uint8_t id; fx32 cx, cz, hx, hz; fx32 radius; } Trigger;   /* radius > 0: circular, else half-extents */

typedef struct World {
    Block blk[WORLD_BLOCKS][WORLD_BLOCKS];
    Trigger trig[WORLD_MAX_TRIG]; int ntrig;
    Block interior;            /* active pocket-room colliders (used when in_interior) */
    int in_interior; fx32 floor_y;
    int dropped_boxes;         /* boxes refused because a block was full; must stay 0 */
} World;

void world_init(World *w);                      /* builds the 3x3 starter map */
int  world_add_box(World *w, fx32 x0, fx32 y0, fx32 z0, fx32 x1, fx32 y1, fx32 z1, uint8_t flags, uint16_t color, int hidden);
int  world_add_trigger(World *w, int id, fx32 cx, fx32 cz, fx32 hx, fx32 hz, fx32 radius);
/* Terrain only (asphalt 0, sidewalk 0.2, bridge 0.5); interiors return floor_y. */
fx32 world_terrain(const World *w, fx32 x, fx32 z);
int  world_is_paved(const World *w, fx32 x, fx32 z);
int  world_on_river(fx32 x, fx32 z);
/* Highest walkable surface at (x,z) that is not above y + STEP_HEIGHT. */
fx32 world_ground(const World *w, fx32 x, fx32 z, fx32 r, fx32 y);
/* Moves a box (half-width r, height h) by dx,dy,dz resolving X, then Z, then Y separately. Returns hit flags: 1=X 2=Z 4=Y(landed) */
int  world_move(const World *w, fx32 *x, fx32 *y, fx32 *z, fx32 r, fx32 h, fx32 dx, fx32 dy, fx32 dz);
/* Finds a CLIMBABLE box whose face is within `reach` ahead of (x,z) in direction (dirx,dirz). */
const AABB *world_find_climbable(const World *w, fx32 x, fx32 y, fx32 z, fx32 r, fx32 dirx, fx32 dirz, fx32 reach);
int  world_trigger_at(const World *w, fx32 x, fx32 z);   /* first trigger containing the point (not the radius one), or 0 */
int  world_in_trigger(const World *w, int id, fx32 x, fx32 z);
/* iterate boxes near a point for drawing */
typedef void (*WorldBoxFn)(const AABB *b, void *user);
void world_each_box(const World *w, WorldBoxFn fn, void *user);
void map_build(World *w);   /* data/map_3x3.c */
#endif
