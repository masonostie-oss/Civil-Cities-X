#ifndef CREATURE_H
#define CREATURE_H
#include "fx32.h"
#include <stdint.h>
typedef struct {
    uint16_t species_id;
    uint8_t  level;
    uint8_t  pal_variant;
    uint8_t  stats[6];       /* HP ATK DEF SPD SP_ATK STAMINA */
    uint8_t  moves[4];
    uint8_t  loyalty;
    uint8_t  accessory_id;
    char     nickname[12];
    uint32_t genome_seed;
} CreatureGenome;
_Static_assert(sizeof(CreatureGenome) == 32, "CreatureGenome must be 32 bytes");
enum { SP_PINEKIT = 0, SP_RIVULET = 1, SP_CINDERPUG = 2, SP_SPARKJAY = 3, SP_COUNT = 4 };
#define MAX_WILD 16
#define MAX_BOX  64
typedef struct { fx32 x, z, hx, hz; uint8_t species, alive, state; uint16_t timer; int yaw; } WildCreature;
extern const char *SPECIES_NAME[SP_COUNT];
struct Game;
void creature_make(CreatureGenome *c, int species, uint32_t seed);
void creature_init(struct Game *g);
void creature_tick(struct Game *g);
int  creature_try_catch(struct Game *g, fx32 x, fx32 z);   /* 1 caught, 0 escaped, -1 none nearby */
#endif
