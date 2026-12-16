#ifndef SAVE_H
#define SAVE_H
#include <stdint.h>
#include <stddef.h>
#include "game.h"
/* city.owc: 3,600 bytes, little-endian, explicit field order (never fwrite structs). See DEVIATIONS.md for the 3,584 vs 3,600 note. */
#define SAVE_SIZE 3600
#define SAVE_OFF_HEADER 0
#define SAVE_OFF_APPEARANCE 64
#define SAVE_OFF_VEHICLES 128
#define SAVE_OFF_DECOR 384
#define SAVE_OFF_FLAGS 464
#define SAVE_OFF_NPC 528
#define SAVE_OFF_CREATURES 1552
#define SAVE_OFF_CRC 60
void save_serialize(const Game *g, uint8_t out[SAVE_SIZE]);
int  save_deserialize(Game *g, const uint8_t in[SAVE_SIZE]);        /* 0 ok, <0 bad magic/version/crc/range */
int  save_write(const Game *g);                                      /* journal -> flush -> commit city.owc; 0 ok */
int  save_load(Game *g);                                             /* city.owc, falling back to a valid journal; 0 ok */
#endif
