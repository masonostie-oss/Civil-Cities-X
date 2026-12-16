#include "game.h"
#include <string.h>
static void mem_reset(NpcMemory *m, int id) { memset(m, 0, sizeof *m); m->npc_id = (uint16_t)id; m->hp = 100; }
void npc_init(Game *g) {
    memset(g->npc, 0, sizeof g->npc);
    for (int i = 0; i < MAX_MEM; i++) mem_reset(&g->mem[i], i);
    for (int i = 0; i < NPC_PED_COUNT; i++) {
        NpcActor *a = &g->npc[i];
        a->id = (uint8_t)i; a->active = 1; a->state = NS_WALK; a->kind = 0; a->outfit = (uint8_t)(i * 5 % 16);
        int ew = i < 6, hi = i & 1;
        if (ew) { a->hz = FX_FROM_INT(hi ? 103 : 88) + FX_FRAC(1, 2); a->z = a->hz; a->x = FX_FROM_INT(10 + i * 28); a->yaw = hi ? 49152 : 16384; a->hx = 0; }
        else    { a->hx = FX_FROM_INT(hi ? 103 : 88) + FX_FRAC(1, 2); a->x = a->hx; a->z = FX_FROM_INT(10 + (i - 6) * 22); a->yaw = hi ? 0 : 32768; a->hz = 0; }
    }
}
static int is_ew(const NpcActor *a) { return (a->yaw & 0x7FFF) == ANG_QUARTER; }
static void say(Game *g, const char *s) { strncpy(g->bark, s, sizeof g->bark - 1); g->bark[sizeof g->bark - 1] = 0; g->bark_t = 40; }
void npc_witness(Game *g, uint8_t flag, fx32 x, fx32 z) {
    for (int i = 0; i < MAX_NPC; i++) {
        NpcActor *a = &g->npc[i];
        if (!a->active || fx_dist(a->x - x, a->z - z) > FX_FROM_INT(14)) continue;
        NpcMemory *m = &g->mem[a->id];
        m->flags |= flag;
        int d = m->disposition + ((flag & NPC_FLAG_HELPED) ? 25 : -20);
        m->disposition = (int8_t)FX_CLAMP(d, -128, 127);
    }
}
static void react(Game *g, NpcActor *a) {          /* called once when an NPC is punched / run over */
    NpcMemory *m = &g->mem[a->id];
    if (g->ai_tier == 1) {                          /* Tier 1: simple fight/flee FSM */
        a->state = (m->disposition >= 0 && m->hp >= 50) ? NS_FIGHT : NS_FLEE;
    } else {                                        /* Tier 2: utility scores */
        int flee = (100 - m->hp) + ((m->flags & NPC_FLAG_SAW_WEAPON) ? 100 : 0) + (m->disposition < 0 ? 20 : 0);
        int fight = m->hp / 2 + (-m->disposition) / 2;
        a->state = fight > flee ? NS_FIGHT : NS_FLEE;
        if (m->flags & NPC_FLAG_SAW_WEAPON) game_heat(g, 2);   /* flees and calls the police */
    }
    a->timer = 100; m->state = a->state;
}
int npc_punch(Game *g, fx32 x, fx32 z, int yaw) {
    fx32 s = fx_sin(yaw), c = fx_cos(yaw);
    for (int i = 0; i < MAX_NPC; i++) {
        NpcActor *a = &g->npc[i];
        if (!a->active || a->kind != 0) continue;
        fx32 dx = a->x - x, dz = a->z - z;
        if (fx_dist(dx, dz) > FX_FRAC(8, 5)) continue;
        if (fx_mul(dx, s) - fx_mul(dz, c) <= 0) continue;     /* must be in front */
        NpcMemory *m = &g->mem[a->id];
        m->flags |= NPC_FLAG_PUNCHED; m->hp = (uint8_t)(m->hp > 20 ? m->hp - 20 : 0);
        m->disposition = (int8_t)FX_CLAMP(m->disposition - 30, -128, 127);
        react(g, a); npc_witness(g, NPC_FLAG_PUNCHED, x, z); game_heat(g, 1);
        return i;
    }
    return -1;
}
void npc_tick(Game *g) {
    Player *p = &g->pl;
    int near_i = -1; fx32 near_d = FX_FROM_INT(4);
    int day = (int)(g->tick / DAY_TICKS);
    int stopped = fx_abs(p->x - p->px) + fx_abs(p->z - p->pz) < 100;
    for (int i = 0; i < MAX_NPC; i++) {
        NpcActor *a = &g->npc[i];
        if (!a->active) continue;
        NpcMemory *m = &g->mem[a->id];
        fx32 d = fx_dist(a->x - p->x, a->z - p->z);
        if (d < FX_FROM_INT(12) && !g->interior) { m->last_seen_day = (uint16_t)day; m->last_x = (int16_t)FX_TO_INT(a->x); m->last_z = (int16_t)FX_TO_INT(a->z); }
        if (g->tick % TPS == 0 && m->hp < 100) m->hp++;
        if (a->kind != 0) continue;                         /* window guy / cashier are scripted by mission.c */
        fx32 s = fx_sin(a->yaw), c = fx_cos(a->yaw);
        switch (a->state) {
        case NS_WALK:
            a->x += fx_mul(s, FX_FRAC(1, 20)); a->z -= fx_mul(c, FX_FRAC(1, 20));
            if (g->ai_tier == 2 && m->disposition < -60 && d < FX_FROM_INT(6)) { a->state = NS_FLEE; a->timer = 60; }   /* grudge */
            break;
        case NS_FLEE: {                                      /* run along the sidewalk, away from the player */
            fx32 away = fx_mul(a->x - p->x, s) - fx_mul(a->z - p->z, c);
            if (away < 0) a->yaw = (a->yaw + ANG_HALF) & ANG_MASK;
            s = fx_sin(a->yaw); c = fx_cos(a->yaw);
            a->x += fx_mul(s, FX_FRAC(4, 25)); a->z -= fx_mul(c, FX_FRAC(4, 25));
            if (a->timer && --a->timer == 0) a->state = NS_WALK;
            break; }
        case NS_FIGHT: {
            fx32 dx = p->x - a->x, dz = p->z - a->z;
            if (d > FX_FRAC(6, 5)) { a->x += dx / 40; a->z += dz / 40; }
            else if (g->tick % TPS == 0) game_add_cash(g, -3);
            if (a->timer && --a->timer == 0) a->state = NS_WALK;
            break; }
        default: break;
        }
        if (a->state == NS_WALK) {                           /* snap back onto the sidewalk line and wrap */
            if (is_ew(a)) { a->z = a->hz; if (a->x > FX_FROM_INT(186)) a->x = FX_FROM_INT(6); if (a->x < FX_FROM_INT(6)) a->x = FX_FROM_INT(186); }
            else { a->x = a->hx; if (a->z > FX_FROM_INT(140)) a->z = FX_FROM_INT(6); if (a->z < FX_FROM_INT(6)) a->z = FX_FROM_INT(140); }
        }
        if (p->state == PS_DRIVING && p->vehicle >= 0 && g->veh[p->vehicle].speed > FX_FRAC(3, 20) &&
            d < FX_FRAC(3, 2) && !(m->flags & NPC_FLAG_PUNCHED && a->state == NS_FLEE)) {    /* hit and run */
            m->flags |= NPC_FLAG_PUNCHED; m->hp = (uint8_t)(m->hp > 30 ? m->hp - 30 : 0);
            a->state = NS_FLEE; a->timer = 80; game_heat(g, 1);
        }
        if (p->state != PS_DRIVING && !g->interior && d < near_d && a->state == NS_WALK) { near_d = d; near_i = i; }
    }
    /* 3-step passing barks on the nearest pedestrian */
    if (near_i >= 0) {
        NpcActor *a = &g->npc[near_i];
        fx32 d = near_d;
        if (a->bark_stage == 0) { a->bark_stage = 1; a->timer = 0; say(g, "Oh hey"); }
        else if (a->bark_stage == 1 && ++a->timer > 25) {
            if (stopped) { a->bark_stage = 4; say(g, "What's up?"); }
            else if (d > a->last_d) { a->bark_stage = 2; say(g, "Hey..."); }
        } else if (a->bark_stage == 2 && d > FX_FROM_INT(3)) { a->bark_stage = 3; say(g, "Have a good one!"); }
        else if (a->bark_stage == 0 || a->bark_stage == 3) { }
        if (g->ai_tier == 2 && a->bark_stage == 1 && a->timer == 12) {          /* Tier 2: outfit / weather / creature chatter */
            switch (game_rand(g) % 3) {
            case 0: say(g, "Nice outfit!"); break;
            case 1: say(g, game_is_raining(g) ? "Ugh, this rain." : "Great weather."); break;
            default: say(g, g->box_n ? "Cute creature!" : "Seen any critters?"); break;
            }
        }
        a->last_d = d;
    }
    for (int i = 0; i < MAX_NPC; i++) {                      /* cooldown so a ped can bark again later */
        NpcActor *a = &g->npc[i];
        if (a->active && a->bark_stage && fx_dist(a->x - p->x, a->z - p->z) > FX_FROM_INT(10)) a->bark_stage = 0;
    }
    if (g->bark_t > 0) g->bark_t--;
}
