#ifndef PLAYER_H
#define PLAYER_H
#include "fx32.h"
#include <stdint.h>
typedef struct {
    uint8_t body_frame;      /* 0 masc, 1 fem, 2 neutral */
    uint8_t skin_pal;        /* 8-colour skin LUT */
    uint8_t face_style;      /* 0..7 */
    uint8_t hair_mesh;       /* 0..15 */
    uint8_t hair_pal;        /* 16-colour hair LUT */
    uint8_t hat_mesh;        /* 0 none, 1..15 */
    uint8_t hat_pal;
    uint8_t top_mesh;        /* 0..15 */
    uint8_t top_pal_a, top_pal_b;
    uint8_t bottom_mesh;     /* 0..15 */
    uint8_t bottom_pal;
    uint8_t shoe_mesh;       /* 0..7 */
    uint8_t shoe_pal;
    uint8_t back_bling;      /* 0 none, 1..15 */
    uint8_t back_pal;
    uint8_t glasses_mesh;    /* 0 none, 1..7 */
    uint8_t emote_slots[4];  /* Wave, Dance, Sit, High-Five */
    uint8_t reserved[43];
} PlayerAppearance;
_Static_assert(sizeof(PlayerAppearance) == 64, "PlayerAppearance must be 64 bytes");
typedef enum { PS_FOOT = 0, PS_CLIMBING = 1, PS_DRIVING = 2 } PlayerState;
#define PL_R      FX_FRAC(2, 5)       /* 0.4 m */
#define PL_H      FX_FRAC(9, 5)       /* 1.8 m */
#define STAMINA_MAX FX_FROM_INT(100)
typedef struct {
    fx32 x, y, z, vy; int yaw, pitch;
    fx32 stamina; int buff, walk, crouch;
    int emote, emote_t;
    int8_t vehicle; uint8_t state;
    PlayerAppearance look;
    fx32 px, py, pz; int pyaw;          /* previous tick, for render interpolation */
} Player;
struct Game;
void player_defaults(Player *p);
void player_tick(struct Game *g, uint16_t buttons, uint16_t pressed, int look_dx, int look_dy);
void player_snapshot(Player *p);
extern const uint16_t PAL_SKIN[8], PAL_HAIR[16], PAL_GENERAL[16];
#endif
