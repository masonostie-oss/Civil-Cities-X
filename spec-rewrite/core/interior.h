#ifndef INTERIOR_H
#define INTERIOR_H
#include "fx32.h"
#include <stdint.h>
enum { INT_APARTMENT = 0, INT_MACRO, INT_COFFEE, INT_GAS, INT_GROCERY, INT_COUNT };
enum { IA_EXIT = 1, IA_BED, IA_MIRROR, IA_PCBOX, IA_DECOR, IA_TECH, IA_CLAW, IA_ESPRESSO, IA_SNACKS, IA_REGISTER, IA_CORK };
typedef struct { uint8_t x0, z0, x1, z1, h; uint16_t col; uint8_t solid; } IBox;   /* decimetres */
typedef struct { uint8_t kind, x, z; } IAct;
typedef struct { const char *name; uint8_t w, d, nbox, nact; const IBox *box; const IAct *act; } InteriorDef;
extern const InteriorDef INTERIORS[INT_COUNT];
struct Game;
void interior_enter(struct Game *g, int which);
void interior_exit(struct Game *g);
int  interior_interact(struct Game *g);          /* X pressed inside: 1 if consumed */
void interior_origin(int which, fx32 *x, fx32 *z);
const char *interior_prompt(const struct Game *g);
int  ui_tick(struct Game *g, uint16_t buttons, uint16_t pressed);   /* modal menus; 1 if input consumed */
void ui_open_drivethru(struct Game *g);
#endif
