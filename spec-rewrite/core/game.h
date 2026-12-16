#ifndef GAME_H
#define GAME_H
#include "fx32.h"
#include "input.h"
#include "world.h"
#include "player.h"
#include "vehicle.h"
#include "npc.h"
#include "creature.h"
#include "mission.h"
#include "interior.h"
#define TPS 20
#define DAY_TICKS 24000u              /* 20 real minutes per in-game day */
enum { CAM_THIRD = 0, CAM_FIRST = 1, CAM_OVERHEAD = 2 };
enum { UI_NONE = 0, UI_PAUSE, UI_CREATOR, UI_PCBOX, UI_DECOR, UI_DRIVETHRU, UI_CLAW, UI_PDA };
/* mission/story + unlock flag bytes (64 B block in city.owc) */
enum { MF_HELPED = 0, MF_ROBBED = 1, MF_RACE_WON = 2, MF_BELLINI = 3, MF_VISOR = 4, MF_ESPRESSO_BOUGHT = 5,
       MF_BEST_RACE = 8 /* u32 LE at 8..11 */, MF_UNLOCKS = 12 /* u32 LE at 12..15 */, MF_DELIVERIES = 16, MF_CAUGHT = 17 };
enum { UNLOCK_RACCOON = 1, UNLOCK_FROG = 2, UNLOCK_ARCADE = 4, UNLOCK_PLUSH = 8, UNLOCK_VISOR = 16, UNLOCK_RACING = 32 };

struct Game {
    uint32_t tick, rng;
    int ai_tier;                         /* 1 = DSi FSM, 2 = PC utility AI (profile default; tests force 1) */
    int cash, heat, heat_timer;
    int cam, ui, ui_sel, ui_aux, paused;
    int interior; fx32 ret_x, ret_z; int ret_yaw;
    World world;
    Player pl;
    Vehicle veh[MAX_VEHICLES];
    NpcActor npc[MAX_NPC];
    NpcMemory mem[MAX_MEM];
    WildCreature wild[MAX_WILD];
    CreatureGenome box[MAX_BOX]; int box_n, active_cr;
    Mission m;
    uint8_t decor[80];
    uint8_t flags[64];
    uint16_t prev_buttons; int y_hold; int cam_pull;
    char bark[28]; int bark_t; char msg[32]; int msg_t;
    int draw_tris;                       /* last frame's tri budget (filled by renderer) */
};
typedef struct Game Game;

void game_init(Game *g);
void game_tick(Game *g, const OwlInput *in);                 /* one 20 Hz simulation step */
uint32_t game_rand(Game *g);
void game_toast(Game *g, const char *s);
int  game_hour(const Game *g);
int  game_is_raining(const Game *g);
uint16_t game_sky(const Game *g);
int  game_light8(const Game *g);                             /* 3..8 ambient light level */
int  game_near_vehicle(const Game *g, fx32 x, fx32 z, fx32 range);   /* index or -1 */
void game_enter_vehicle(Game *g, int vi);
void game_exit_vehicle(Game *g);
void game_add_cash(Game *g, int d);
void game_heat(Game *g, int stars);
uint32_t game_hash(const Game *g);                           /* CRC32 over every piece of sim state (determinism gate) */
uint32_t ow_crc32(uint32_t crc, const void *data, size_t len);
/* view state: interpolated between the last two ticks for smooth rendering */
typedef struct { fx32 x, y, z; int yaw; } GameView;
void game_view(const Game *g, int alpha4096, GameView *v);
void game_camera(const Game *g, const GameView *v, fx32 eye[3], fx32 at[3]);
void game_draw(const Game *g, const GameView *v);            /* uses gfx.h */
void game_hud(const Game *g);
#endif
