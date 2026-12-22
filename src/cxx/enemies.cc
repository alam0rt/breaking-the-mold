/*
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 */
/*
 * @const PlatformShowAndActivate D_800A5AF0
 */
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

extern "C" void CollectibleTickCallback(Entity *e);

struct Sparkle : Entity {
    u8 p100[0xC], glowing, p10D[0xC];       /* 10C */
    u8 on, level, phase, timer, spawn;      /* 119-11D */
};

/* phase: 0 fade in, 1 lit, 2 fade out, 3 dark */
extern "C" void CollectibleSparkleTickCallback(Sparkle *e) {
    CollectibleTickCallback(e);
    if (e->on) {
        if (e->phase == 1) {
            if (--e->spawn == 0) {
                Point pos; s32 r = rand() & 0x1F; s16 px = e->x - 0x10; pos.x = px + r; pos.y = e->y - (rand() & 0x1F);
                Particle *q = new Particle(0x5822C080, pos, e->flipX, e->baseScaleX, 0x3D4, 0);
                q->ctx->SetBlend(1);
                AddEntityToSortedRenderList(g_pGameState, q);
                e->spawn = (rand() & 7) + 4;
            }
        }
        if (e->phase == 0) e->level += 0xC; else if (e->phase == 2) e->level -= 0xC; else if (e->phase == 1) e->level = 0xBF; else e->level = 0;
        e->ctx->SetColour(e->level + 0x40, 0x40, 0x40);
        if (--e->timer == 0) {
            if (e->phase == 0) { e->glowing = 1; e->phase = 1; e->timer = 0x3C; }
            else if (e->phase == 1) { e->phase = 2; e->glowing = 0; e->timer = 0xA; }
            else if (e->phase == 2) { e->phase = 3; e->timer = 0x1E; }
            else { e->phase = 0; e->timer = 0xA; }
        }
    }
}

struct TimedPlatformDef { s32 p00[3], group; };             /* 0C */
struct TimedPlatform : Entity {
    u8 shown, expired, p102[2];             /* 100 */
    TimedPlatformDef *def;                  /* 104 */
    void ShowAndActivate() asm("PlatformShowAndActivate");
};
struct PathShot : Entity { u8 step; };      /* 100 */
struct SoundInfo { u8 p00[0x16], flags; };
struct SoundEmitter : EntityBase { SoundInfo *info; s32 voice; s16 x; }; /* 1C, 20, 24 */

extern "C" {
void CheckAndDisableSpawnRefOffscreen(Entity *e);
extern Point D_8009B634[];                  /* per-frame offsets */
void SpawnProjectileEntityDef(Entity *e);
void SetVoicePanning(s32 voice, s32 pan);
u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *info);
void CalculateEntityRenderBounds(Entity *e, Rect *r);
}

extern "C" {
void PlatformTimerTickCallback(TimedPlatform *e) {
    if (e->shown) {
        if (e->expired) g_pGameState->Send(3, 0, e);
    } else if (g_pGameState->level[0x88] == e->def->group) EntitySetState(e, (TickFn)&TimedPlatform::ShowAndActivate);
    EntityUpdateCallback(e);
    CheckAndDisableSpawnRefOffscreen(e);
}

void ProjectilePathFollowerTick(PathShot *e) {
    e->x += D_8009B634[e->step].x;
    e->y += D_8009B634[e->step].y;
    if (++e->step >= 20) {
        SpawnProjectileEntityDef(e);
        g_pGameState->Send(3, 0, e);
    }
}

void SoundEmitterWithPanningTick(SoundEmitter *e) {
    s32 x = e->x;
    x -= g_pGameState->camX;
    SetVoicePanning(e->voice, x);
    if (e->info && IsEntityOffScreen_EntityLoop(g_pGameState, e->info)) {
        e->info->flags &= 0xFE;
        e->info = 0;
        g_pGameState->Send(3, 1, (Entity *)e);
    }
}

s32 CheckEntityBehindCamera(Entity *e) {
    Rect r;
    CalculateEntityRenderBounds(e, &r);
    s16 cam;
    if (e->parallax == 0x10000) cam = g_pGameState->camX;
    else cam = (u32)(g_pGameState->camX * e->parallax) >> 16;
    return e->ToWorldX(r.r) - cam < -0x140;
}
}
