#ifndef NPC_H
#define NPC_H
#include "fx32.h"
#include <stdint.h>
#define NPC_FLAG_PUNCHED    (1u << 0)
#define NPC_FLAG_SAW_WEAPON (1u << 1)
#define NPC_FLAG_ROBBED     (1u << 2)
#define NPC_FLAG_HELPED     (1u << 3)
#define MAX_MEM 64
#define MAX_NPC 24
enum { NS_IDLE = 0, NS_WALK = 1, NS_FLEE = 2, NS_FIGHT = 3, NS_TALK = 4 };
typedef struct {
    uint16_t npc_id;
    int8_t   disposition;    /* -128 hostile .. +127 friendly */
    uint8_t  flags;
    uint16_t last_seen_day;
    uint8_t  hp;
    uint8_t  state;
    int16_t  last_x, last_z;
    uint32_t reserved;
} NpcMemory;
_Static_assert(sizeof(NpcMemory) == 16, "NpcMemory must be 16 bytes");
enum { NPC_PED_FIRST = 0, NPC_PED_COUNT = 12, NPC_ID_WINDOW_GUY = 40, NPC_ID_CASHIER = 41, NPC_ID_CLERK = 42 };
typedef struct {
    fx32 x, z, hx, hz; int yaw;
    uint8_t id, active, kind, state;       /* kind: 0 ped, 1 window guy, 2 cashier */
    uint8_t outfit, bark_stage; uint16_t timer; fx32 last_d;
} NpcActor;
struct Game;
void npc_init(struct Game *g);
void npc_tick(struct Game *g);
int  npc_punch(struct Game *g, fx32 x, fx32 z, int yaw);          /* returns npc index hit or -1 */
void npc_witness(struct Game *g, uint8_t flag, fx32 x, fx32 z);   /* nearby NPCs remember a crime/favour */
#endif
