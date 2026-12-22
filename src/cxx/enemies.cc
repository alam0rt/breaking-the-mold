#include "game.hh"

extern "C" void WalkerState_Idle(Entity *e);

struct Teleporter : Entity {
    s32 p100, savedScale;                   /* 104 */
    Entity *child;                          /* 108 */
    void Update() asm("EntityUpdateCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("TeleporterPortalEventHandler");
};

struct WalkerDef { u8 p00[0x10]; u32 idleSprite; };
struct Walker : Entity {
    u8 p100[6], hit, p107;                  /* 106 */
    Entity *collider;                       /* 108 */
    s32 p10C;
    u8 countdown, p111, idleTimer, p113;    /* 110, 112 */
    WalkerDef *def;                         /* 114 */
    s32 OnEventRandomWalk(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithRandomWalk");
    s32 OnEventWalk(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    void IdleTick() asm("TimedSparkleCollectibleTick");

    s32 OnEventBase(u16 ev, s32 arg, Entity *from) {
        s32 result = 0;
        switch (ev) {
        case 0x1002:
            hit = 1;
            if (from == collider) collider = 0;
            result = (s32)this;
            break;
        case 0x1001:
            hit = 1;
            break;
        case 0x1008:
            if (!collider) {
                collider = from;
                result = 1;
            }
            break;
        }
        return result;
    }
};

extern "C" {
void TeleporterExitState(Teleporter *e) {
    if (e->child) e->child->ctx->visible = 0;
    e->baseScaleX = e->savedScale;
    e->baseScaleY = e->savedScale;
    e->SetTick((TickFn)&Teleporter::Update);
    e->SetEvent((EventFn)&Teleporter::OnEvent);
    SetEntitySpriteId(e, 0x1A2AB594, 1);
    EntitySetRenderFlags(e, 0);
}
void WalkerState_IdleBob(Walker *e) {
    if (rand() & 1) e->SetEvent((EventFn)&Walker::OnEventRandomWalk);
    else e->SetEvent((EventFn)&Walker::OnEventWalk);
    e->SetRender(0);
    e->SetTick((TickFn)&Walker::IdleTick);
    SetEntitySpriteId(e, e->def->idleSprite, 1);
}
s32 EntityEventHandler0x1001_1002_1008(Walker *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEventBase(ev, arg, from);
    if (ev == 2 && e->countdown) {
        if (--e->countdown == 0) EntityProcessCallbackQueue(e);
        else if (e->countdown == 1) SetAnimationTargetFrameIndex(e, -1);
    }
    return result;
}
s32 EntityEventHandlerWithDelayedWalk(Walker *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEventBase(ev, arg, from);
    if (ev == 2) {
        if (e->countdown) {
            if (--e->countdown == 0) SetAnimationTargetFrameIndex(e, -1);
        } else {
            e->idleTimer = (rand() & 0xF) + 8;
            WalkerState_Idle(e);
        }
    }
    return result;
}
}
