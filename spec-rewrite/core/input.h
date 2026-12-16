#ifndef INPUT_H
#define INPUT_H
#include <stdint.h>
/* OWL_BTN_*: one logical button set shared by hal_sdl3.c and hal_dsi.c (mapping table in spec section 2) */
enum {
    OWL_BTN_UP = 1 << 0, OWL_BTN_DOWN = 1 << 1, OWL_BTN_LEFT = 1 << 2, OWL_BTN_RIGHT = 1 << 3,
    OWL_BTN_A = 1 << 4, OWL_BTN_B = 1 << 5, OWL_BTN_X = 1 << 6, OWL_BTN_Y = 1 << 7,
    OWL_BTN_L = 1 << 8, OWL_BTN_R = 1 << 9, OWL_BTN_START = 1 << 10, OWL_BTN_SELECT = 1 << 11
};
typedef struct {
    uint16_t buttons;
    int16_t  look_dx, look_dy;   /* camera/aim delta for this tick, in 16-bit binary angle units */
} OwlInput;
#endif
