#include "vehicle.h"
#include "world.h"
#include "gfx.h"
#include <string.h>
const VehicleSpec VEHICLE_SPEC[NUM_MODELS] = {
    { "OWA",       "Cube-E",   22,  9, 10, 4, 0, 180, 160, 380, OW_RGB555(4, 24, 22)  },
    { "Huron",     "Saginaw",  25,  6,  8, 4, 0, 190, 150, 460, OW_RGB555(12, 16, 26) },
    { "Brimmer",   "E300",     29,  9,  5, 4, 0, 185, 140, 440, OW_RGB555(22, 22, 24) },
    { "Tanuki",    "Civic-R",  28,  9, 10, 2, 0, 175, 135, 400, OW_RGB555(30, 14, 3)  },
    { "Timberline","250",      23,  6, 10, 2, 1, 210, 190, 520, OW_RGB555(6, 18, 8)   },
    { "Bellini",   "Cuneo",    38, 12, 11, 2, 0, 200, 115, 430, OW_RGB555(30, 27, 3)  },
};
void vehicle_spawn(Vehicle *v, int model, fx32 x, fx32 z, int yaw, int flags) {
    memset(v, 0, sizeof *v);
    v->model = (uint8_t)model; v->x = x; v->z = z; v->yaw = yaw; v->flags = (uint8_t)(flags | VF_ACTIVE);
    v->paint = 255;                       /* 255 = model default colour */
}
void vehicle_drive(Vehicle *v, uint16_t b, const World *w, int rain) {
    const VehicleSpec *s = &VEHICLE_SPEC[v->model];
    fx32 top = s->top_ms * FX_ONE / 20;
    fx32 acc = s->accel * FX_ONE / (20 * 20);
    int paved = world_is_paved(w, v->x, v->z);
    if (!paved && !s->offroad) top = top * 3 / 4;
    int gas = (b & (OWL_BTN_A | OWL_BTN_UP)) != 0, brk = (b & (OWL_BTN_B | OWL_BTN_DOWN)) != 0;
    if (gas && !brk) { if (v->speed < top) v->speed += acc; }
    else if (brk) { v->speed -= v->speed > 0 ? acc * 2 : acc; if (v->speed < -top / 3) v->speed = -top / 3; }
    else { if (v->speed > acc / 2) v->speed -= acc / 2; else if (v->speed < -acc / 2) v->speed += acc / 2; else v->speed = 0; }
    if (v->speed > top) v->speed -= acc;
    int dir = ((b & OWL_BTN_RIGHT) ? 1 : 0) - ((b & OWL_BTN_LEFT) ? 1 : 0);
    fx32 k = FX_CLAMP(fx_div(v->speed, top / 3), -FX_ONE, FX_ONE);
    v->yaw = (v->yaw + dir * ((1100 * k) >> FX_SHIFT)) & ANG_MASK;
    int grip = s->grip;
    if (rain) grip = grip * 2 / 3; else if (!paved && !s->offroad) grip = grip * 3 / 4;
    fx32 sn = fx_sin(v->yaw), cs = fx_cos(v->yaw);
    fx32 tx = fx_mul(sn, v->speed), tz = -fx_mul(cs, v->speed);
    v->vx += (tx - v->vx) * grip / 16; v->vz += (tz - v->vz) * grip / 16;
    fx32 r = FX_FRAC(11, 10), h = (fx32)s->h * FX_ONE / 100, y = v->y;
    int hit = world_move(w, &v->x, &y, &v->z, r, h, v->vx, 0, v->vz);
    if (hit & 3) { v->speed /= 4; v->vx /= 4; v->vz /= 4; }
    v->y = world_ground(w, v->x, v->z, 0, v->y + STEP_HEIGHT);
    v->wheel = (uint8_t)(v->wheel + (v->speed >> 9));
}
