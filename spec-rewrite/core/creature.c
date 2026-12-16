#include "game.h"
#include <string.h>
const char *SPECIES_NAME[SP_COUNT] = { "Pinekit", "Rivulet", "Cinderpug", "Sparkjay" };
static const uint8_t BASE[SP_COUNT][6] = { {32,24,20,40,22,36}, {40,20,28,24,30,30}, {38,36,30,22,18,28}, {24,18,16,38,34,32} };
void creature_make(CreatureGenome *c, int sp, uint32_t seed) {
    memset(c, 0, sizeof *c);
    c->species_id = (uint16_t)sp; c->level = (uint8_t)(5 + seed % 6);
    c->pal_variant = (uint8_t)(((seed >> 12) & 31) == 0 ? 1 : (seed >> 20) % 4 == 0 ? 2 + (seed >> 22) % 6 : 0);
    for (int i = 0; i < 6; i++) c->stats[i] = (uint8_t)(BASE[sp][i] + ((seed >> (i * 4)) & 7));
    for (int i = 0; i < 4; i++) c->moves[i] = (uint8_t)(1 + sp * 4 + i);
    c->loyalty = 30; c->genome_seed = seed;
    strncpy(c->nickname, SPECIES_NAME[sp], sizeof c->nickname - 1);
}
static const int SPAWN[8][3] = { {SP_PINEKIT,30,136}, {SP_PINEKIT,50,138}, {SP_RIVULET,170,142}, {SP_RIVULET,180,140},
                                  {SP_CINDERPUG,162,76}, {SP_CINDERPUG,162,82}, {SP_SPARKJAY,30,30}, {SP_SPARKJAY,44,28} };
void creature_init(Game *g) {
    memset(g->wild, 0, sizeof g->wild);
    for (int i = 0; i < 8; i++) {
        WildCreature *w = &g->wild[i];
        w->species = (uint8_t)SPAWN[i][0]; w->hx = w->x = FX_FROM_INT(SPAWN[i][1]); w->hz = w->z = FX_FROM_INT(SPAWN[i][2]); w->alive = 1;
    }
}
void creature_tick(Game *g) {
    for (int i = 0; i < MAX_WILD; i++) {
        WildCreature *w = &g->wild[i];
        if (!w->alive) { if (w->hx || w->hz) { if (w->timer && --w->timer == 0) { w->alive = 1; w->x = w->hx; w->z = w->hz; w->state = 0; } } continue; }
        if (w->timer) w->timer--;
        if (w->state == 1) {                                    /* fled after a failed catch: dash away from the player */
            fx32 dx = w->x - g->pl.x, dz = w->z - g->pl.z, d = fx_dist(dx, dz);
            if (d > 0 && d < FX_FROM_INT(12)) { w->x += dx * 3 / 100 * 1; w->z += dz * 3 / 100 * 1; w->x += fx_div(dx, d) / 12; w->z += fx_div(dz, d) / 12; }
            if (w->timer == 0) w->state = 0;
        } else if (g->tick % 40 == (uint32_t)i) {                /* idle: shuffle around home */
            w->x = w->hx + (fx32)((int)(game_rand(g) % 7) - 3) * FX_ONE / 2;
            w->z = w->hz + (fx32)((int)(game_rand(g) % 7) - 3) * FX_ONE / 2;
            w->yaw = (int)(game_rand(g) & ANG_MASK);
        }
    }
}
int creature_try_catch(Game *g, fx32 x, fx32 z) {
    int best = -1; fx32 bd = FX_FROM_INT(3);
    for (int i = 0; i < MAX_WILD; i++) {
        if (!g->wild[i].alive) continue;
        fx32 d = fx_dist(g->wild[i].x - x, g->wild[i].z - z);
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0) return -1;
    WildCreature *w = &g->wild[best];
    if (g->box_n >= MAX_BOX) return 0;
    if (game_rand(g) % 100 < 60) {
        creature_make(&g->box[g->box_n++], w->species, game_rand(g));
        g->flags[MF_CAUGHT] |= (uint8_t)(1u << w->species);
        w->alive = 0; w->timer = (uint16_t)(DAY_TICKS / 4);
        return 1;
    }
    w->state = 1; w->timer = 80;
    return 0;
}
