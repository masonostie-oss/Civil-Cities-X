#include "game.h"
#include "gfx.h"
#include <string.h>
#define C(r, g, b) OW_RGB555(r, g, b)
const uint16_t PAL_SKIN[8] = { C(30,24,19), C(28,20,15), C(24,16,11), C(19,12,8), C(14,8,5), C(10,6,4), C(31,26,22), C(26,22,17) };
const uint16_t PAL_HAIR[16] = { C(3,2,2), C(8,5,3), C(14,9,4), C(22,16,6), C(28,24,10), C(26,8,4), C(24,24,24), C(6,6,8),
                                C(4,8,20), C(20,6,20), C(4,18,10), C(30,12,18), C(16,10,6), C(30,28,16), C(10,10,12), C(31,31,31) };
const uint16_t PAL_GENERAL[16] = { C(31,31,31), C(4,4,5), C(26,5,4), C(28,16,3), C(30,27,5), C(6,22,8), C(4,22,22), C(6,12,26),
                                   C(14,6,24), C(26,8,20), C(12,12,13), C(22,22,23), C(16,10,5), C(8,14,8), C(10,10,22), C(30,22,22) };
void player_defaults(Player *p) {
    memset(p, 0, sizeof *p);
    p->vehicle = -1; p->stamina = STAMINA_MAX;
    PlayerAppearance *a = &p->look;
    a->skin_pal = 2; a->face_style = 0; a->hair_mesh = 1; a->hair_pal = 3; a->hat_mesh = 0;
    a->top_mesh = 0; a->top_pal_a = 7; a->top_pal_b = 0; a->bottom_mesh = 0; a->bottom_pal = 14;
    a->shoe_mesh = 0; a->shoe_pal = 11; a->back_bling = 1; a->back_pal = 3;
    a->emote_slots[0] = 0; a->emote_slots[1] = 1; a->emote_slots[2] = 2; a->emote_slots[3] = 3;
}
void player_snapshot(Player *p) { p->px = p->x; p->py = p->y; p->pz = p->z; p->pyaw = p->yaw; }

static int grounded(const Game *g) {
    const Player *p = &g->pl;
    return p->y <= world_ground(&g->world, p->x, p->z, PL_R, p->y) + 8;
}
void player_tick(Game *g, uint16_t b, uint16_t pressed, int look_dx, int look_dy) {
    Player *p = &g->pl; World *w = &g->world;
    if (p->state == PS_DRIVING) {
        Vehicle *v = &g->veh[p->vehicle];
        vehicle_drive(v, b, w, game_is_raining(g));
        p->x = v->x; p->y = v->y; p->z = v->z; p->yaw = v->yaw;
        return;
    }
    p->yaw = (p->yaw + look_dx) & ANG_MASK;
    p->pitch = FX_CLAMP(p->pitch + look_dy, -6000, 6000);
    fx32 s = fx_sin(p->yaw), c = fx_cos(p->yaw);
    p->crouch = (b & OWL_BTN_B) != 0;
    if (p->state == PS_CLIMBING) {
        const AABB *box = world_find_climbable(w, p->x, p->y, p->z, PL_R, s, -c, FX_FRAC(3, 5));
        fx32 drain = 12 * FX_ONE / TPS;
        if (game_is_raining(g)) drain *= 2;
        if (p->buff > 0) drain /= 2;
        p->stamina -= drain;
        if (!(b & OWL_BTN_R) || p->stamina <= 0 || !box) { p->state = PS_FOOT; if (p->stamina < 0) p->stamina = 0; return; }
        int up = ((b & OWL_BTN_UP) ? 1 : 0) - ((b & OWL_BTN_DOWN) ? 1 : 0);
        p->y += up * FX_FRAC(3, 40);
        if ((pressed & OWL_BTN_A) && p->stamina >= 20 * FX_ONE) { p->stamina -= 20 * FX_ONE; p->y += FX_FRAC(6, 5); }
        if (p->y <= world_ground(w, p->x, p->z, PL_R, p->y)) { p->state = PS_FOOT; return; }
        if (p->y + FX_FRAC(3, 2) >= box->max_y) {          /* ledge reached: auto-mantle onto the roof */
            fx32 d = PL_R + FX_FRAC(3, 5) + FX_FRAC(2, 5);
            p->x += fx_mul(s, d); p->z -= fx_mul(c, d); p->y = box->max_y; p->vy = 0; p->state = PS_FOOT;
        }
        return;
    }
    int fwd = ((b & OWL_BTN_UP) ? 1 : 0) - ((b & OWL_BTN_DOWN) ? 1 : 0);
    int side = ((b & OWL_BTN_RIGHT) ? 1 : 0) - ((b & OWL_BTN_LEFT) ? 1 : 0);
    if ((b & OWL_BTN_R) && p->stamina > 0 && !p->crouch &&
        world_find_climbable(w, p->x, p->y, p->z, PL_R, s, -c, FX_FRAC(3, 5))) {
        p->state = PS_CLIMBING; p->vy = 0; return;
    }
    fx32 spd = (b & OWL_BTN_R) ? FX_FRAC(7, 20) : FX_FRAC(1, 5);
    if (p->crouch) spd /= 2;
    if (fwd && side) spd = spd * 3 / 4;
    fx32 dx = fx_mul(s * fwd + c * side, spd), dz = fx_mul(-c * fwd + s * side, spd);
    int was_ground = grounded(g);
    if (was_ground && (pressed & OWL_BTN_A)) p->vy = FX_FRAC(1, 3);
    p->vy -= FX_FRAC(1, 20);
    if (p->vy < -FX_FRAC(3, 5)) p->vy = -FX_FRAC(3, 5);
    int hit = world_move(w, &p->x, &p->y, &p->z, PL_R, PL_H, dx, p->vy, dz);
    if ((hit & 4) && p->vy < 0) p->vy = 0;
    if (fwd || side) p->walk += (int)(spd >> 6);
    if (grounded(g)) { p->stamina += FX_ONE; if (p->stamina > STAMINA_MAX) p->stamina = STAMINA_MAX; }
}
