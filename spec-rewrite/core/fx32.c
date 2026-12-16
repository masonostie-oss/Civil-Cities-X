#include "fx32.h"
#include "fx32_lut.inc"
fx32 fx_mul(fx32 a, fx32 b) { return (fx32)(((int64_t)a * b) >> FX_SHIFT); }
fx32 fx_div(fx32 a, fx32 b) { return b ? (fx32)(((int64_t)a * FX_ONE) / b) : 0; }
fx32 fx_abs(fx32 v) { return v < 0 ? -v : v; }
fx32 fx_sin(int ang) {
    int a = ang & ANG_MASK, q = a >> 14, x = a & 0x3FFF;
    if (q & 1) x = 0x4000 - x;
    int i = x >> 4, f = x & 15;
    int v = SIN_LUT[i] + (((SIN_LUT[i + 1] - SIN_LUT[i]) * f) >> 4);
    return q > 1 ? -v : v;
}
fx32 fx_cos(int ang) { return fx_sin(ang + ANG_QUARTER); }
uint32_t fx_isqrt(uint32_t v) {
    uint32_t r = 0, bit = 1u << 30;
    while (bit > v) bit >>= 2;
    while (bit) { if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; } else r >>= 1; bit >>= 2; }
    return r;
}
fx32 fx_dist(fx32 dx, fx32 dz) {
    /* work in 1/64 m units so the square fits 32 bits, then scale back */
    int64_t a = dx >> 6, b = dz >> 6;
    uint64_t s = (uint64_t)(a * a + b * b);
    if (s > 0xFFFFFFFFu) s = 0xFFFFFFFFu;
    return (fx32)(fx_isqrt((uint32_t)s) << 6);
}
int ang_diff(int from, int to) {
    int d = (to - from) & ANG_MASK;
    return d > ANG_HALF ? d - ANG_TURN : d;
}
