/*
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @const MonkeyMageState_Die D_800A5B78
 * @const MonkeyMageState_Hit D_800A5B80
 * @symbol _vt.10MonkeyMage     D_80011308
 * @symbol _vt.14MonkeyMageBase D_80011388
 * @symbol _._10MonkeyMage      MonkeyMageDestroyCallback
 */
#include "game.hh"

extern "C" {
void EntitySetRenderFlags(Entity *e, s32 flags);
void SetAnimationLoopFrame(Entity *e, u32 cue);
void SetAnimationSpriteCallback(Entity *e, u32 cue);
void SetAnimationFrameCallback(Entity *e, u32 cue);
void SetAnimationFrameIndex(Entity *e, s16 frame);
void EntitySwapChildPointer(Entity *e);
}

struct MonkeyMageBase : Entity { ~MonkeyMageBase() { } };
struct MonkeyMage : MonkeyMageBase {
    u8 p100[8]; Entity *collider;           /* 108 */
    u8 p10C[5], shielded, open, p113;       /* 111, 112 */
    Entity *parts[6];                       /* 114 */
    Entity *p12C, *staff;                   /* 130 */
    struct Shield : Entity { u8 off; } *shield; /* 134 */
    u8 p138[0xC];
    s32 voice;                              /* 144 */
    void Die() asm("MonkeyMageState_Die");
    void Hit() asm("MonkeyMageState_Hit");
    void TakeHit() {
        g_pPlayerState->bossHP--;
        if (g_pPlayerState->bossHP == 0) {
            EntitySetState(this, (TickFn)&MonkeyMage::Die);
            staff->Send(0x1016, 0, this);
        } else {
            EntitySetState(this, (TickFn)&MonkeyMage::Hit);
            staff->Send(0x1001, 0, this);
        }
    }
    s16 NumParts() { return 6; }
    ~MonkeyMage();
};
MonkeyMage::~MonkeyMage() {
    StopSPUVoice(voice);
    voice = -1;
    for (s16 i = 0; i < NumParts(); i++) {
        if (parts[i]) {
            RemoveFromTickList(g_pGameState, parts[i]);
            RemoveFromRenderList(g_pGameState, parts[i]->ctx);
            RemoveEntityFromUpdateQueue(g_pGameState, parts[i]);
            delete parts[i];
        }
    }
}

extern "C" s32 MonkeyMageEventHandler(MonkeyMage *e, u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case 0x1002:
        if (e->open) e->TakeHit();
        if (from == e->collider) e->collider = 0;
        result = (s32)e;
        break;
    case 0x1001:
        if (e->open) e->TakeHit();
        break;
    case 0x1008:
        if (!e->collider) {
            e->collider = from;
            result = 1;
        }
        break;
    case 0x1004:
        e->p12C = from;
        break;
    case 1:
        switch ((u32)arg) {
        case 0xB0C10420: {
            MonkeyMage::Shield *s = e->shield;
            s->off = 1;
            SetAnimationTargetFrameIndex(s, -1);
            SetAnimationFrameCallback(s, 0x02421405);
            e->open = 1;
            e->shielded = 0;
            break;
        }
        case 0x10D86282: {
            MonkeyMage::Shield *s = e->shield;
            s->ctx->visible = 1;
            s->off = 0;
            EntitySetRenderFlags(s, 1);
            SetAnimationLoopFrame(s, 0x01084280);
            SetAnimationSpriteCallback(s, 0x02421405);
            SetAnimationFrameIndex(s, 0);
            EntitySwapChildPointer(e);
            e->open = 0;
            e->shielded = 1;
            break;
        }
        case 0x8CAA1108:
            if (e->voice == -1) e->voice = PlayEntityPositionSound(e, 0xC0099011);
            break;
        }
        break;
    }
    return result;
}

struct TimedEffect : Entity { u8 p100, expired, timer; };   /* 101, 102 */

extern "C" {
void EntityTickWithTimer(TimedEffect *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateCallback(e);
    if (e->expired) g_pGameState->Send(3, 0, e);
}
}
