#ifndef GAME_H
#define GAME_H
#include <stdint.h>
typedef int32_t fx32;
#define FX(n) ((fx32)((n)*4096))
#define OW(r,g,b) ((uint16_t)(0x8000u|(r)|((g)<<5)|((b)<<10)))
enum { K_UP=1, K_DOWN=2, K_LEFT=4, K_RIGHT=8, K_X=16, K_RUN=32, K_JUMP=64, K_CAM=128 };
typedef struct { fx32 x, z; } Vec;
typedef struct {
    Vec p, car[6], ped[8];
    fx32 y, vy, speed, vx, vz;
    int yaw, cyaw[6], cam, climbing, walk;
    int in_car, cash, job, job_ticks, helped, stamina, buff, caught, race, race_ticks, best, saved;
    unsigned prev;
} Game;
#define SAVE_SIZE 96
void game_init(Game *g);
void game_tick(Game *g, unsigned keys, int look);   /* 20 TPS, look = yaw delta (65536 = turn) */
void game_draw(const Game *g);
void game_camera(const Game *g, fx32 eye[3], fx32 at[3]);
void game_save(const Game *g, uint8_t *b);
int game_load(Game *g, const uint8_t *b);
const char *game_status(const Game *g);
/* box of size s, centred at offset o from p, turned by yaw about p */
void plat_box(fx32 px, fx32 py, fx32 pz, int yaw, const fx32 o[3], const fx32 s[3], uint16_t c);
/* five visible faces of a unit cube, shared by both renderers */
static const signed char CUBE[5][4][3] = {
 {{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1}},
 {{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}}, {{1,-1,-1},{-1,-1,-1},{-1,1,-1},{1,1,-1}},
 {{1,-1,1},{1,-1,-1},{1,1,-1},{1,1,1}}, {{-1,-1,-1},{-1,-1,1},{-1,1,1},{-1,1,-1}},
};
static const int SHADE[5] = {8,6,6,5,5};
static inline uint16_t ow_shade(uint16_t c, int n) { return OW((c&31)*n/8, ((c>>5)&31)*n/8, ((c>>10)&31)*n/8); }
#endif
