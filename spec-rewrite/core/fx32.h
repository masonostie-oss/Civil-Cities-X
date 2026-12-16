#ifndef FX32_H
#define FX32_H
/* 20.12 signed fixed point. No floats anywhere in core/. */
#include <stdint.h>
#include <stddef.h>
typedef int32_t fx32;
#define FX_SHIFT 12
#define FX_ONE   4096
#define FX_FROM_INT(n) ((fx32)(n) * FX_ONE)
#define FX_FRAC(n, d)  ((fx32)(((int64_t)(n) * FX_ONE) / (d)))   /* rational constant: FX_FRAC(3,2) = 1.5 */
#define FX_TO_INT(x)   ((int)((x) >> FX_SHIFT))
/* angles: 16-bit binary angle, 65536 = one full turn */
#define ANG_TURN    65536
#define ANG_HALF    32768
#define ANG_QUARTER 16384
#define ANG_MASK    65535
/* convention: yaw 0 faces -Z (north); forward = (sin, -cos); right = (cos, sin) */
fx32 fx_mul(fx32 a, fx32 b);
fx32 fx_div(fx32 a, fx32 b);
fx32 fx_sin(int ang);
fx32 fx_cos(int ang);
uint32_t fx_isqrt(uint32_t v);
fx32 fx_dist(fx32 dx, fx32 dz);          /* sqrt(dx^2 + dz^2) */
fx32 fx_abs(fx32 v);
int  ang_diff(int from, int to);         /* shortest signed difference to-from, in (-32768, 32768] */
#define FX_MIN(a, b) ((a) < (b) ? (a) : (b))
#define FX_MAX(a, b) ((a) > (b) ? (a) : (b))
#define FX_CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))
#endif
