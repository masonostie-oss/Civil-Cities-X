#include "world.h"
#include <string.h>

void world_init(World *w) { memset(w, 0, sizeof *w); map_build(w); }

int world_add_box(World *w, fx32 x0, fx32 y0, fx32 z0, fx32 x1, fx32 y1, fx32 z1, uint8_t flags, uint16_t color, int hidden) {
    int bx = FX_CLAMP(FX_TO_INT((x0 + x1) / 2) / BLOCK_M, 0, WORLD_BLOCKS - 1);
    int bz = FX_CLAMP(FX_TO_INT((z0 + z1) / 2) / BLOCK_M, 0, WORLD_BLOCKS - 1);
    Block *b = &w->blk[bz][bx];
    if (b->count >= BLOCK_MAX_AABB) { w->dropped_boxes++; return 0; }
    AABB *a = &b->box[b->count++];
    a->min_x = x0; a->min_y = y0; a->min_z = z0; a->max_x = x1; a->max_y = y1; a->max_z = z1;
    a->flags = flags; a->color = color; a->hidden = (uint8_t)hidden;
    return 1;
}
int world_add_trigger(World *w, int id, fx32 cx, fx32 cz, fx32 hx, fx32 hz, fx32 radius) {
    if (w->ntrig >= WORLD_MAX_TRIG) return 0;
    Trigger *t = &w->trig[w->ntrig++];
    t->id = (uint8_t)id; t->cx = cx; t->cz = cz; t->hx = hx; t->hz = hz; t->radius = radius;
    return 1;
}
int world_on_river(fx32 x, fx32 z) {
    (void)x; return z > FX_FROM_INT(148) && z < FX_FROM_INT(176);
}
static int on_bridge(fx32 x, fx32 z) {
    return x > FX_FROM_INT(90) && x < FX_FROM_INT(102) && z > FX_FROM_INT(146) && z < FX_FROM_INT(178);
}
fx32 world_terrain(const World *w, fx32 x, fx32 z) {
    if (w->in_interior) return w->floor_y;
    if (on_bridge(x, z)) return FX_FRAC(1, 2);
    fx32 dx = fx_abs(x - FX_FROM_INT(96)), dz = fx_abs(z - FX_FROM_INT(96));
    /* arteries are 12 m wide (|d| < 6) flanked by 3 m sidewalks (6..9) at Y = 0.2 */
    if (((dx < FX_FROM_INT(9)) || (dz < FX_FROM_INT(9))) && dx > FX_FROM_INT(6) && dz > FX_FROM_INT(6)) return FX_FRAC(1, 5);
    return 0;
}
int world_is_paved(const World *w, fx32 x, fx32 z) {
    if (w->in_interior) return 1;
    fx32 dx = fx_abs(x - FX_FROM_INT(96)), dz = fx_abs(z - FX_FROM_INT(96));
    if (z > FX_FROM_INT(146) && z < FX_FROM_INT(178)) return on_bridge(x, z);
    return dx < FX_FROM_INT(9) || dz < FX_FROM_INT(9);
}
/* big boxes (river banks, long buildings) belong to one block by centre, so queries scan all 9 blocks (<= 288 boxes) */
static int gather_wide(const World *w, const Block *out[9]) {
    if (w->in_interior) { out[0] = &w->interior; return 1; }
    int n = 0;
    for (int bz = 0; bz < WORLD_BLOCKS; bz++) for (int bx = 0; bx < WORLD_BLOCKS; bx++) out[n++] = &w->blk[bz][bx];
    return n;
}
static int overlap(const AABB *b, fx32 x, fx32 y, fx32 z, fx32 r, fx32 h) {
    return x + r > b->min_x && x - r < b->max_x && z + r > b->min_z && z - r < b->max_z &&
           y + h > b->min_y && y < b->max_y;
}
static int blocked_at(const World *w, fx32 x, fx32 y, fx32 z, fx32 r, fx32 h) {
    if (!w->in_interior && (x < r || z < r || x > FX_FROM_INT(WORLD_M) - r || z > FX_FROM_INT(WORLD_M) - r)) return 1;
    const Block *bl[9]; int n = gather_wide(w, bl);
    for (int i = 0; i < n; i++)
        for (int k = 0; k < bl[i]->count; k++) {
            const AABB *b = &bl[i]->box[k];
            if (!(b->flags & AABB_SOLID)) continue;
            if (b->max_y <= y + STEP_HEIGHT) continue;                  /* low enough to step over */
            if (overlap(b, x, y + STEP_HEIGHT, z, r, h - STEP_HEIGHT)) return 1;
        }
    return 0;
}
fx32 world_ground(const World *w, fx32 x, fx32 z, fx32 r, fx32 y) {
    fx32 g = world_terrain(w, x, z);
    const Block *bl[9]; int n = gather_wide(w, bl);
    for (int i = 0; i < n; i++)
        for (int k = 0; k < bl[i]->count; k++) {
            const AABB *b = &bl[i]->box[k];
            if (!(b->flags & AABB_SOLID)) continue;
            if (b->max_y > y + STEP_HEIGHT || b->max_y <= g) continue;
            if (x + r > b->min_x && x - r < b->max_x && z + r > b->min_z && z - r < b->max_z) g = b->max_y;
        }
    return g;
}
int world_move(const World *w, fx32 *x, fx32 *y, fx32 *z, fx32 r, fx32 h, fx32 dx, fx32 dy, fx32 dz) {
    int hit = 0;
    if (dx) { if (!blocked_at(w, *x + dx, *y, *z, r, h)) *x += dx; else hit |= 1; }
    if (dz) { if (!blocked_at(w, *x, *y, *z + dz, r, h)) *z += dz; else hit |= 2; }
    if (dy) {
        fx32 ny = *y + dy;
        fx32 g = world_ground(w, *x, *z, r, *y);
        if (ny <= g) { ny = g; hit |= 4; }
        *y = ny;
    }
    return hit;
}
const AABB *world_find_climbable(const World *w, fx32 x, fx32 y, fx32 z, fx32 r, fx32 dirx, fx32 dirz, fx32 reach) {
    fx32 px = x + fx_mul(dirx, r + reach), pz = z + fx_mul(dirz, r + reach), e = FX_FRAC(1, 8);
    const Block *bl[9]; int n = gather_wide(w, bl);
    for (int i = 0; i < n; i++)
        for (int k = 0; k < bl[i]->count; k++) {
            const AABB *b = &bl[i]->box[k];
            if ((b->flags & (AABB_SOLID | AABB_CLIMBABLE)) != (AABB_SOLID | AABB_CLIMBABLE)) continue;
            if (b->max_y <= y + STEP_HEIGHT) continue;
            if (px + e > b->min_x && px - e < b->max_x && pz + e > b->min_z && pz - e < b->max_z) return b;
        }
    return 0;
}
static int in_trig(const Trigger *t, fx32 x, fx32 z) {
    if (t->radius > 0) { fx32 d = fx_dist(x - t->cx, z - t->cz); return d < t->radius; }
    return fx_abs(x - t->cx) <= t->hx && fx_abs(z - t->cz) <= t->hz;
}
int world_trigger_at(const World *w, fx32 x, fx32 z) {
    for (int i = 0; i < w->ntrig; i++) if (w->trig[i].radius == 0 && in_trig(&w->trig[i], x, z)) return w->trig[i].id;
    return 0;
}
int world_in_trigger(const World *w, int id, fx32 x, fx32 z) {
    for (int i = 0; i < w->ntrig; i++) if (w->trig[i].id == id && in_trig(&w->trig[i], x, z)) return 1;
    return 0;
}
void world_each_box(const World *w, WorldBoxFn fn, void *user) {
    const Block *bl[9]; int n = gather_wide(w, bl);
    for (int i = 0; i < n; i++) for (int k = 0; k < bl[i]->count; k++) fn(&bl[i]->box[k], user);
}
