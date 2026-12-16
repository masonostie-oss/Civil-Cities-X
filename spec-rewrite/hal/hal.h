#ifndef HAL_H
#define HAL_H
/* OW-HAL: everything the game needs from the platform. Implemented by hal_sdl3.c (PC) and hal_dsi.c (DSi). */
#include <stdint.h>
#include <stddef.h>
#include "input.h"
#if defined(PROFILE_DSI)
#  define OW_DATA_DIR "sd:/superior/data/"      /* fallback: nitro:/data/ */
#  define OW_SAVE_DIR "sd:/superior/saves/"
#else
#  define OW_DATA_DIR "data/"
#  define OW_SAVE_DIR "saves/"
#endif
typedef enum { OW_DISP_CANONICAL_2_1 = 0, OW_DISP_FLUID_FILL = 1 } HalDispMode;
typedef struct { int width, height; int dual_screen; HalDispMode mode; } HalDisplayInfo;

int      hal_init(void);
void     hal_shutdown(void);
int      hal_poll(OwlInput *in);          /* returns 0 when the player asked to quit; look_* are deltas since last poll */
uint32_t hal_ticks_ms(void);
void     hal_swap(void);                  /* present the frame (vsync on DSi) */
void     hal_display_info(HalDisplayInfo *out);
void     hal_log(const char *msg);
/* files: paths are relative to OW_SAVE_DIR / OW_DATA_DIR by the caller */
int      hal_file_read(const char *path, void *buf, size_t max);   /* bytes read or -1 */
int      hal_file_write(const char *path, const void *buf, size_t len);   /* 0 ok */
int      hal_file_flush(void);
int      hal_file_remove(const char *path);
int      hal_mkdirs(const char *dir);
#endif
