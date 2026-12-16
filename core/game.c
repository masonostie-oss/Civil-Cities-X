#include <stdio.h>
#include "game.h"
static const struct { int x, z, w, d, h; uint16_t c; } bld[] = {
 {8,8,20,14,12,OW(22,9,6)}, {36,8,20,14,12,OW(20,8,6)}, {72,8,22,18,5,OW(28,6,4)},
 {108,40,16,10,4,OW(26,26,10)}, {140,6,44,24,8,OW(9,13,24)}, {12,72,20,16,10,OW(20,16,11)},
 {40,108,18,14,6,OW(9,19,11)}, {140,72,18,16,8,OW(15,10,7)}, {164,72,20,16,9,OW(22,11,8)},
 {140,108,44,14,7,OW(18,9,9)},
};
static const struct { const char *name; int top, acc, grip; uint16_t c; int w, h, l; } spec[6] = {
 {"OWA Cube-E",22,9,6,OW(6,28,20),18,16,38}, {"Huron Saginaw",25,6,4,OW(14,14,16),19,15,46},
 {"Brimmer E300",29,9,3,OW(5,5,14),18,14,44}, {"Tanuki Civic-R",28,9,6,OW(30,30,30),17,13,40},
 {"Timberline 250",23,6,5,OW(19,11,4),21,19,52}, {"Bellini Cuneo",38,12,6,OW(31,4,4),20,11,43},
};
static const int start[6][2] = {{36,100},{82,36},{66,97},{156,52},{40,140},{178,40}};
static const int wild[4][2] = {{30,170},{170,142},{186,100},{30,30}};
static const uint16_t wildc[4] = {OW(25,14,4),OW(4,20,31),OW(31,16,0),OW(31,31,8)};
static const int gate[4][2] = {{156,62},{96,62},{96,96},{156,96}};

static fx32 mul(fx32 a, fx32 b) { return (fx32)(((int64_t)a*b) >> 12); }
static fx32 fsin(int a) {
    static const int t[18] = {0,401,799,1189,1567,1931,2276,2598,2896,3166,3406,3612,3784,3920,4017,4076,4096,4096};
    int q = (a & 65535) >> 14, x = a & 16383;
    if (q & 1) x = 16384 - x;
    int i = x >> 10, v = t[i] + (((t[i+1]-t[i])*(x & 1023)) >> 10);
    return q > 1 ? -v : v;
}
static fx32 fcos(int a) { return fsin(a + 16384); }
static int in(fx32 x, fx32 z, fx32 r, int bx, int bz, int w, int d) {
    return x+r > FX(bx) && x-r < FX(bx+w) && z+r > FX(bz) && z-r < FX(bz+d);
}
static int bridge(fx32 x, fx32 z) { return x > FX(90) && x < FX(102) && z > FX(146) && z < FX(178); }
static int blocked(fx32 x, fx32 z, fx32 y, fx32 r) {
    if (x < r || z < r || x > FX(192)-r || z > FX(192)-r) return 1;
    if (z+r > FX(148) && z-r < FX(176) && (x-r < FX(90) || x+r > FX(102))) return 1; /* river */
    for (unsigned i = 0; i < sizeof bld/sizeof *bld; i++)
        if (FX(bld[i].h) > y+FX(1)/2 && in(x, z, r, bld[i].x, bld[i].z, bld[i].w, bld[i].d)) return 1;
    return 0;
}
static fx32 floor_at(fx32 x, fx32 z, fx32 y) {
    fx32 dx = x > FX(96) ? x-FX(96) : FX(96)-x, dz = z > FX(96) ? z-FX(96) : FX(96)-z;
    fx32 f = (dx < FX(9) || dz < FX(9)) && dx > FX(6) && dz > FX(6) ? FX(1)/4 : 0;
    if (bridge(x, z)) f = FX(1)/2;
    for (unsigned i = 0; i < sizeof bld/sizeof *bld; i++) {
        fx32 h = FX(bld[i].h);
        if (h <= y+FX(1)/2 && h > f && in(x, z, FX(1)/4, bld[i].x, bld[i].z, bld[i].w, bld[i].d)) f = h;
    }
    return f;
}
static int near(Vec a, fx32 x, fx32 z, int m) {
    fx32 dx = a.x-x, dz = a.z-z;
    return dx < FX(m) && dx > -FX(m) && dz < FX(m) && dz > -FX(m);
}
void game_init(Game *g) {
    *g = (Game){0};
    g->p.x = FX(26); g->p.z = FX(100); g->yaw = 16384; g->in_car = -1; g->stamina = 2000; g->race = -1;
    for (int i = 0; i < 8; i++) { g->ped[i].x = FX(i < 4 ? 30+i*40 : 88); g->ped[i].z = FX(i < 4 ? 88 : 20+(i-4)*35); }
    for (int i = 0; i < 6; i++) { g->car[i].x = FX(start[i][0]); g->car[i].z = FX(start[i][1]); g->cyaw[i] = 16384; }
}
static void interact(Game *g) {
    int c = -1;
    for (int i = 0; i < 4; i++) if (!(g->caught>>i & 1) && near(g->p, FX(wild[i][0]), FX(wild[i][1]), 4)) c = i;
    if (g->in_car >= 0) {
        if (g->race < 0 && near(g->p, FX(156), FX(52), 6)) { g->race = 0; g->race_ticks = 0; return; }
        for (int i = 0; i < 4; i++) {
            fx32 x = g->p.x + (i < 2 ? (i ? -FX(3) : FX(3)) : 0), z = g->p.z + (i > 1 ? (i == 2 ? FX(3) : -FX(3)) : 0);
            if (!blocked(x, z, 0, FX(1)/2)) { g->p.x = x; g->p.z = z; g->in_car = -1; g->speed = 0; return; }
        }
    } else if (c >= 0) g->caught |= 1<<c;
    else if (near(g->p, FX(149), FX(91), 4) && g->cash >= 5) { g->cash -= 5; g->buff = 180*20; g->stamina = 2000; }
    else if (!g->helped && near(g->p, FX(82), FX(29), 4)) { g->helped = 1; g->cash += 150; }
    else for (int i = 0; i < 6; i++)
        if (g->y < FX(1) && near(g->p, g->car[i].x, g->car[i].z, 3)) {
            g->in_car = i; g->p = g->car[i]; g->yaw = g->cyaw[i]; g->speed = g->vx = g->vz = 0; g->climbing = 0; return;
        }
}
static void drive(Game *g, unsigned k) {
    int c = g->in_car;
    fx32 acc = FX(spec[c].acc)/400, max = FX(spec[c].top)/20;
    if (c != 4 && !floor_at(g->p.x, g->p.z, 0) && !((g->p.x > FX(87) && g->p.x < FX(105)) || (g->p.z > FX(87) && g->p.z < FX(105))))
        max = max*3/4;                       /* only the Timberline ignores grass */
    if (k & K_UP) g->speed += acc; else if (k & K_DOWN) g->speed -= 2*acc; else g->speed -= g->speed/32;
    if (g->speed > max) g->speed = max;
    if (g->speed < -max/3) g->speed = -max/3;
    fx32 a = g->speed < 0 ? -g->speed : g->speed;
    if (a > FX(1)/2) a = FX(1)/2;
    int turn = (700*a) / (FX(1)/2) * (g->speed < 0 ? -1 : 1);
    g->yaw = (g->yaw + (k&K_RIGHT ? turn : 0) - (k&K_LEFT ? turn : 0)) & 65535;
    g->vx += (mul(fsin(g->yaw), g->speed) - g->vx) * spec[c].grip / 8;
    g->vz += (-mul(fcos(g->yaw), g->speed) - g->vz) * spec[c].grip / 8;
    if (!blocked(g->p.x+g->vx, g->p.z, 0, FX(3)/2)) g->p.x += g->vx; else { g->vx = 0; g->speed /= 2; }
    if (!blocked(g->p.x, g->p.z+g->vz, 0, FX(3)/2)) g->p.z += g->vz; else { g->vz = 0; g->speed /= 2; }
    g->y = floor_at(g->p.x, g->p.z, 0);
    g->car[c] = g->p; g->cyaw[c] = g->yaw;
}
static void walk(Game *g, unsigned k, unsigned hit) {
    fx32 s = fsin(g->yaw), c = fcos(g->yaw), r = FX(1)/2;
    fx32 wx = g->p.x + mul(s, FX(1)), wz = g->p.z - mul(c, FX(1)), top = 0;
    for (unsigned i = 0; i < sizeof bld/sizeof *bld; i++)
        if (in(wx, wz, FX(1)/8, bld[i].x, bld[i].z, bld[i].w, bld[i].d) && FX(bld[i].h) > g->y+FX(1)/2) top = FX(bld[i].h);
    g->climbing = (k & K_RUN) && top && g->stamina > 0;
    if (g->climbing) {
        g->vy = 0; g->stamina -= g->buff ? 6 : 12;
        if (k & K_UP) g->y += FX(2)/20;
        if ((k & K_DOWN) && g->y > 0) g->y -= FX(2)/20;
        if ((hit & K_JUMP) && g->stamina >= 400) { g->y += FX(3)/2; g->stamina -= 400; }
        if (g->y >= top-FX(1)/2) { g->y = top; g->p.x += mul(s, FX(3)/2); g->p.z -= mul(c, FX(3)/2); g->climbing = 0; }
        return;
    }
    int run = (k & K_RUN) && (k & 15) && g->stamina > 0;
    if (run) g->stamina -= g->buff ? 6 : 12; else if (g->stamina < 2000) g->stamina += 10;
    fx32 v = FX(run ? 8 : 4)/20;
    int f = !!(k&K_UP) - !!(k&K_DOWN), side = !!(k&K_RIGHT) - !!(k&K_LEFT);
    fx32 dx = mul(s, v)*f + mul(c, v)*side, dz = -mul(c, v)*f + mul(s, v)*side;
    if (!blocked(g->p.x+dx, g->p.z, g->y, r)) g->p.x += dx;
    if (!blocked(g->p.x, g->p.z+dz, g->y, r)) g->p.z += dz;
    g->walk = (k & 15) ? g->walk+1 : 0;
    fx32 ground = floor_at(g->p.x, g->p.z, g->y);
    if ((hit & K_JUMP) && g->y <= ground) g->vy = FX(1)/3;
    g->y += g->vy; g->vy -= FX(1)/20;
    if (g->y <= ground) { g->y = ground; g->vy = 0; }
}
void game_tick(Game *g, unsigned k, int look) {
    unsigned hit = k & ~g->prev; g->prev = k;
    if (g->buff) g->buff--;
    if (hit & K_CAM) g->cam = (g->cam+1) % 3;
    g->yaw = (g->yaw + look) & 65535;
    if (hit & K_X) interact(g);
    if (g->in_car >= 0) drive(g, k); else walk(g, k, hit);
    for (int i = 0; i < 8; i++) {
        fx32 st = g->in_car >= 0 && g->speed > FX(1)/2 && near(g->p, g->ped[i].x, g->ped[i].z, 6) ? FX(1)/3 : FX(1)/16;
        fx32 *q = i < 4 ? &g->ped[i].x : &g->ped[i].z;
        *q += st; if (*q > FX(i < 4 ? 190 : 145)) *q = FX(2);
    }
    if (g->race >= 0) {
        g->race_ticks++;
        if (g->in_car < 0 || g->race_ticks > 120*20) g->race = -1;
        else if (near(g->p, FX(gate[g->race%4][0]), FX(gate[g->race%4][1]), 8) && ++g->race == 12) {
            g->race = -1; g->cash += 500;
            if (!g->best || g->race_ticks < g->best) g->best = g->race_ticks;
        }
    }
    if (!g->job && g->y < FX(1) && near(g->p, FX(96), FX(96), 3)) { g->job = 1; g->job_ticks = 30*20; }
    else if (g->job) {
        if (near(g->p, FX(149), FX(92), 4)) { g->job = 0; g->cash += 60; }
        else if (--g->job_ticks <= 0) g->job = 0;
    }
}
void game_camera(const Game *g, fx32 eye[3], fx32 at[3]) {
    fx32 s = fsin(g->yaw), c = fcos(g->yaw);
    fx32 back = g->cam == 2 ? FX(10) : g->in_car >= 0 ? FX(7) : FX(7)/2;
    fx32 up = g->cam == 2 ? FX(18) : g->in_car >= 0 ? FX(3) : FX(8)/5;
    at[0] = 0; at[1] = g->y + FX(6)/5; at[2] = 0;
    eye[0] = -mul(s, back); eye[1] = at[1] + up; eye[2] = mul(c, back);
    if (g->cam == 1) {
        eye[0] = g->in_car >= 0 ? mul(s, FX(1)) : 0; eye[2] = g->in_car >= 0 ? -mul(c, FX(1)) : 0;
        eye[1] = g->y + FX(31)/20;
        at[0] = eye[0] + s; at[1] = eye[1]; at[2] = eye[2] - c;
    }
}
/* dimensions below are in decimetres */
static void part(const Game *g, fx32 x, fx32 y, fx32 z, int yaw, int ox, int oy, int oz, int w, int h, int d, uint16_t col) {
    fx32 o[3] = {FX(ox)/10, FX(oy)/10, FX(oz)/10}, s[3] = {FX(w)/10, FX(h)/10, FX(d)/10};
    fx32 rx = x-g->p.x, rz = z-g->p.z, reach = FX(70) + (s[0] > s[2] ? s[0] : s[2])/2;
    if (rx > reach || rx < -reach || rz > reach || rz < -reach) return;
    plat_box(rx, y, rz, yaw, o, s, col);
}
static void block(const Game *g, int x, int z, int w, int d, int y, int h, uint16_t col) {   /* metres, h/y in dm */
    part(g, FX(x)+FX(w)/2, 0, FX(z)+FX(d)/2, 0, 0, y+h/2, 0, w*10, h, d*10, col);
}
static void person(const Game *g, fx32 x, fx32 y, fx32 z, int yaw, uint16_t top, int swing) {
    part(g,x,y,z,yaw,-2,4,swing,  3,8,3,OW(5,7,14));  part(g,x,y,z,yaw,2,4,-swing, 3,8,3,OW(5,7,14));
    part(g,x,y,z,yaw,0,11,0,      7,7,4,top);         part(g,x,y,z,yaw,-5,11,-swing,2,7,2,top);
    part(g,x,y,z,yaw,5,11,swing,  2,7,2,top);         part(g,x,y,z,yaw,0,17,0,     5,5,5,OW(30,22,16));
    part(g,x,y,z,yaw,0,20,0,      6,2,6,OW(10,5,2));
}
void game_draw(const Game *g) {
    block(g,0,0,192,148,-10,10,OW(9,20,7));  block(g,0,176,192,16,-10,10,OW(9,20,7));
    block(g,0,148,192,28,-30,5,OW(4,13,25));                                   /* river */
    block(g,90,146,12,32,0,5,OW(20,20,20));                                    /* bridge */
    block(g,90,0,12,146,0,1,OW(7,7,8));      block(g,0,90,192,12,0,1,OW(7,7,8));
    for (int i = 0; i < 2; i++) {
        int e = i ? 102 : 87;
        block(g,0,e,87,3,0,2,OW(20,20,19));  block(g,105,e,87,3,0,2,OW(20,20,19));
        block(g,e,0,3,87,0,2,OW(20,20,19));  block(g,e,105,3,41,0,2,OW(20,20,19));
    }
    for (unsigned i = 0; i < sizeof bld/sizeof *bld; i++) {
        block(g,bld[i].x,bld[i].z,bld[i].w,bld[i].d,0,bld[i].h*10,bld[i].c);
        block(g,bld[i].x+1,bld[i].z+1,bld[i].w-2,bld[i].d-2,bld[i].h*10,3,ow_shade(bld[i].c,5));
    }
    for (int i = 0; i < 12; i++) {
        fx32 x = FX(8+(i%4)*18), z = FX(112+(i/4)*13);
        part(g,x,0,z,0,0,10,0,5,20,5,OW(12,7,3));  part(g,x,0,z,0,0,32,0,30,28,30,OW(4,15,6));
    }
    part(g,FX(96),0,FX(96),0,0,15,0,8,8,8,g->job ? OW(12,12,0) : OW(31,31,0));
    if (g->job) part(g,FX(149),0,FX(92),0,0,30,0,10,10,10,OW(31,31,0));
    if (!g->helped) person(g,FX(82),0,FX(29),0,OW(31,0,31),0);
    part(g,FX(149),0,FX(90),0,0,12,0,12,24,2,OW(16,8,2));                      /* cafe door */
    int ga = g->race >= 0 ? g->race%4 : 0;
    part(g,FX(g->race >= 0 ? gate[ga][0] : 156),0,FX(g->race >= 0 ? gate[ga][1] : 52),0,0,25,0,10,50,10,OW(0,31,31));
    for (int i = 0; i < 6; i++) {
        int w = spec[i].w, h = spec[i].h, l = spec[i].l, a = g->cyaw[i];
        fx32 x = g->car[i].x, z = g->car[i].z, y = floor_at(x, z, 0);
        part(g,x,y,z,a,0,3+h/4,0,w,h/2,l,spec[i].c);
        part(g,x,y,z,a,0,3+h*3/4,l/10,w-2,h/2,l/2,OW(12,20,26));
        for (int j = 0; j < 4; j++) part(g,x,y,z,a,(j&1?w:-w)/2,3,(j&2?l:-l)/3,3,6,6,OW(2,2,2));
    }
    for (int i = 0; i < 8; i++) person(g,g->ped[i].x,0,g->ped[i].z,i < 4 ? 16384 : 32768,OW(28,28,28),0);
    for (int i = 0; i < 4; i++) if (!(g->caught>>i & 1)) {
        part(g,FX(wild[i][0]),0,FX(wild[i][1]),0,0,3,0,6,5,9,wildc[i]);
        part(g,FX(wild[i][0]),0,FX(wild[i][1]),0,0,8,-4,5,5,5,wildc[i]);
    }
    if (g->in_car < 0 && g->cam != 1)
        person(g,g->p.x,g->y,g->p.z,g->yaw,OW(2,24,22),g->walk ? ((g->walk/4)&1 ? 3 : -3) : 0);
}
const char *game_status(const Game *g) {
    static char s[128]; int n = 0;
    for (int i = 0; i < 4; i++) n += g->caught>>i & 1;
    int l = snprintf(s, sizeof s, "$%d %s ST%d PET %d/4 %s", g->cash,
                     g->in_car >= 0 ? spec[g->in_car].name : "On foot", g->stamina/20, n, g->climbing ? "CLIMB " : "");
    if (g->race >= 0) snprintf(s+l, sizeof s-l, "GATE %d/12", g->race+1);
    else if (g->job) snprintf(s+l, sizeof s-l, "TO CAFE %d", g->job_ticks/20);
    else if (g->saved) snprintf(s+l, sizeof s-l, "SAVED");
    return s;
}
/* explicit little-endian, identical on PC and DSi */
static uint32_t sum(const uint8_t *b) { uint32_t h = 2166136261u; for (int i = 0; i < SAVE_SIZE-4; i++) h = (h ^ b[i]) * 16777619u; return h; }
static void put(uint8_t *b, uint32_t v) { for (int i = 0; i < 4; i++) b[i] = v >> (i*8); }
static uint32_t get(const uint8_t *b) { return b[0] | b[1]<<8 | b[2]<<16 | (uint32_t)b[3]<<24; }
void game_save(const Game *g, uint8_t *b) {
    for (int i = 0; i < SAVE_SIZE; i++) b[i] = 0;
    uint32_t v[8] = {0x3143574F, g->cash, g->p.x, g->p.z, g->in_car, g->helped, g->caught, g->best};
    for (int i = 0; i < 8; i++) put(b+i*4, v[i]);
    for (int i = 0; i < 6; i++) { put(b+32+i*8, g->car[i].x); put(b+36+i*8, g->car[i].z); }
    put(b+SAVE_SIZE-4, sum(b));
}
int game_load(Game *g, const uint8_t *b) {
    if (get(b) != 0x3143574F || get(b+SAVE_SIZE-4) != sum(b)) return 0;
    game_init(g);
    g->cash = get(b+4); g->p.x = get(b+8); g->p.z = get(b+12); g->in_car = (int)get(b+16);
    g->helped = get(b+20); g->caught = get(b+24); g->best = get(b+28);
    for (int i = 0; i < 6; i++) { g->car[i].x = get(b+32+i*8); g->car[i].z = get(b+36+i*8); }
    g->y = floor_at(g->p.x, g->p.z, FX(50));
    return 1;
}
