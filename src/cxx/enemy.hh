#ifndef CXX_ENEMY_HH
#define CXX_ENEMY_HH
/*
 * What all enemies share: where they came from, who has hold of them, and how
 * they go away. Files using Puff need the Particle @symbol line.
 */
#include "game.hh"
#include "events.hh"

/* 100: attacker is the homing shot that has picked this one as its target. */
#define FOE_FIELDS SpawnDef *spawn; u16 timer; u8 hit, gone; Entity *attacker;
/* harm goes with EV_HURT when it touches the player; 2 = harmless. */
#define HARM_FIELDS u8 harm, hasDebris, p10E[2]; /* 10C */
/* 110: an ordinary walking skull. A hot one hurts while it glows. */
#define WALKER_FIELDS \
    u8 steps, waitOneLoop, wait, p113; u32 *images; /* 110, 114 */ \
    u8 canLook, hot, heat, phase, phaseLeft, sparkWait, blue; /* 118 */
/* 110: follows a path, buzzing. */
#define FLYER_FIELDS \
    Point home; Point *points; s16 count, along; /* 110 */ \
    u8 p11C, touchHarm, stuns; u32 *images; u16 stunned; /* 11C, 120, 124 */ \
    s32 voice; u8 closed, turns;            /* 128 */

struct Foe : Entity {
    FOE_FIELDS
    /* What being shot, stomped or picked as a target does to most of them. */
    s32 TakeEvent(u16 ev, Entity *from) {
        s32 result = 0;
        switch (ev) {
        case EV_SHOT:
            hit = 1;
            if (from == attacker) attacker = 0;
            result = (s32)this;
            break;
        case EV_STOMPED:
            hit = 1;
            break;
        case EV_CLAIM:
            if (!attacker) {
                attacker = from;
                result = 1;
            }
            break;
        }
        return result;
    }
    void LetGo() { if (attacker) attacker->Send(EV_GONE, 0, this); }
    void FreeSpawn() {
        if (spawn && (spawn->once & 1)) {
            spawn->flags &= ~1;
            spawn = 0;
        }
    }
    void Remove() { g_pGameState->Send(EV_GAME, 0, this); }
    void Puff(u32 image, s16 up) {
        Point pos;
        pos.x = x;
        pos.y = y - up;
        Particle *puff = new Particle(image, pos, flipX, baseScaleX, 0x3D4, 0);
        puff->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, puff);
    }
};
#endif
