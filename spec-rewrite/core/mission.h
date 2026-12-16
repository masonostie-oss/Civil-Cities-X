#ifndef MISSION_H
#define MISSION_H
#include "fx32.h"
#include <stdint.h>
enum { MS_NONE = 0, MS_DELIVERY, MS_RACE };
enum { VG_IDLE = 0, VG_SCENE, VG_DONE };
typedef struct {
    int active; int ticks, gate, lap, best;
    int vignette, vig_t, vig_veh;
} Mission;
struct Game;
void mission_init(struct Game *g);
void mission_tick(struct Game *g);
int  mission_interact(struct Game *g);     /* X pressed: handles window guy; 1 if consumed */
const char *mission_hint(const struct Game *g);
void mission_race_gate(int i, fx32 *x, fx32 *z);
#endif
