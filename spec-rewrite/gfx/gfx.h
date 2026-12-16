#ifndef GFX_H
#define GFX_H
/* Hardware-neutral renderer API. Backends: gfx_gl.c (OpenGL 3.3), gfx_ds.c (BlocksDS 3D GX), tests/gfx_soft.c (host tests). */
#include <stdint.h>
#include "fx32.h"
/* BGR555 exactly as DS GX expects: bits 0-4 R, 5-9 G, 10-14 B, bit 15 set */
#define OW_RGB555(r, g, b) ((uint16_t)(0x8000u | ((r) & 31u) | (((g) & 31u) << 5) | (((b) & 31u) << 10)))
#define OW_R5(c) ((c) & 31)
#define OW_G5(c) (((c) >> 5) & 31)
#define OW_B5(c) (((c) >> 10) & 31)
#ifdef PROFILE_DSI
#  define GFX_TRI_CAP 1700          /* GX hardware cap is 2048 tris / 6144 verts; keep headroom */
#else
#  define GFX_TRI_CAP 60000
#endif
/* Mesh vertices live in local 4.12 space and must stay inside [-8.0, +7.999] (DS v16 limit). Anything bigger is
   drawn with a scale: a 64 m block is a +-0.5 unit cube with scale 64 m. */
typedef struct { int16_t x, y, z; uint16_t color; int16_t u, v; } GfxVertex;      /* 12 bytes */
_Static_assert(sizeof(GfxVertex) == 12, "GfxVertex must be 12 bytes");
typedef struct { const GfxVertex *verts; const uint16_t *idx; uint16_t nverts, ntris; } GfxMesh;
extern const GfxMesh GFX_MESH_CUBE;        /* unit cube, 5 faces (no bottom), per-face grey shading in vertex colour */

int  gfx_init(void);
void gfx_shutdown(void);
void gfx_begin_frame(uint16_t clear_color);
void gfx_set_camera(const fx32 eye[3], const fx32 at[3]);     /* render-origin-relative */
void gfx_draw_mesh(const GfxMesh *m, const fx32 pos[3], int yaw, const fx32 scale[3], uint16_t tint);
void gfx_text(int col, int row, const char *s);                /* 6x8 cell grid, 40 cols x 30 rows max */
void gfx_end_frame(void);
int  gfx_tri_count(void);                                      /* tris submitted this frame */
int  gfx_tris_dropped(void);                                   /* tris refused by GFX_TRI_CAP this frame */
/* shared helpers (gfx_common.c) */
void gfx_draw_box(fx32 px, fx32 py, fx32 pz, int yaw, const fx32 off[3], const fx32 size[3], uint16_t color);
uint16_t gfx_shade(uint16_t c, int n8);                       /* multiply colour by n8/8 */
int  gfx_budget_take(int tris);                                /* 1 if tris fit under GFX_TRI_CAP, else counts as dropped */
void gfx_budget_reset(void);                                   /* backends call this in gfx_begin_frame */
#endif
