#ifndef VEHICLE_H
#define VEHICLE_H
#include "fx32.h"
#include "input.h"
#include <stdint.h>
struct World;
#define MAX_VEHICLES 16
#define NUM_MODELS 6
typedef struct {
    const char *brand, *name;
    uint8_t top_ms;            /* top speed m/s (spec table) */
    uint8_t accel;             /* m/s^2: Med 6, High 9, V.High 12 */
    uint8_t grip;              /* 0..16 lateral grip per tick (dry) */
    uint8_t seats, offroad;    /* offroad=1: no dirt penalty (Timberline) */
    uint16_t w, h, l;          /* centimetres, spec section 5 */
    uint16_t color;            /* default paint */
} VehicleSpec;
extern const VehicleSpec VEHICLE_SPEC[NUM_MODELS];
enum { VF_ACTIVE = 1, VF_OWNED = 2, VF_GARAGED = 4, VF_POLICE = 8 };
typedef struct {
    fx32 x, y, z; int yaw;
    fx32 vx, vz, speed;
    uint8_t model, paint, flags, wheel;
} Vehicle;
void vehicle_spawn(Vehicle *v, int model, fx32 x, fx32 z, int yaw, int flags);
void vehicle_drive(Vehicle *v, uint16_t buttons, const struct World *w, int rain);
#endif
