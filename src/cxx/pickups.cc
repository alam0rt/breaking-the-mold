/* @const DecorPlaySoundAndAnimate D_800A59D8 */
/*
 * @const DecorSetRandomTimer D_800A59C8
 * @symbol __6EntityUisssUc         InitEntitySprite
 * @symbol __6EntityPUisss         InitEntityWithSprite
 * @symbol _vt.10PathPickup        D_80010870
 * @symbol _vt.7Hamster            D_80010690
 * @symbol __7HamsterP9SpawnInfo   InitHamsterCollectible
 * @symbol _vt.9PhartHead          D_80010770
 * @symbol __9PhartHeadP9SpawnInfo InitPhartHeadCollectible
 * @symbol _._6Entity              DestroyEntityAndFreeMemory
 * @symbol _vt.14CheckpointFlag    D_800107D0
 * @symbol __14CheckpointFlagP9SpawnInfo InitCheckpointFlag
 * @const CheckpointFlagState_Checked D_800A59A8
 * @const CheckpointFlagState_Unchecked D_800A59B0
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" void DecorEntityTickWithOffscreenCheck(Entity *e);
extern "C" void SpawnDecorParticleEffect(Entity *e);
extern "C" void SpawnEntityOrTriggerZone(Entity *e);

struct Pickup : Entity {
    u8 p100[0x1D], taken;                   /* 11D */
    void PlaySoundAndAnimate() asm("DecorPlaySoundAndAnimate");

    s32 OnEventBase(u16 ev, s32 arg, Entity *from) {
        s32 result = 0;
        if (ev == EV_TAKE) {
            taken = 1;
            mask = 0;
            result = (s32)this;
        }
        return result;
    }
    s32 OnEvent(u16 ev, s32 arg, Entity *from) {
        s32 result = OnEventBase(ev, arg, from);
        switch (ev) {
        case EV_STOMPED:
            EntitySetState(this, (TickFn)&Pickup::PlaySoundAndAnimate);
            break;
        case EV_ANIM_CUE:
            if (arg == 0x10022814) SpawnEntityOrTriggerZone(this);
            break;
        }
        return result;
    }
};

extern "C" {
void CollectibleYellowBirdTickCallback(Pickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        g_pPlayerState->powerups |= 2;
        g_pGameState->Send(EV_GAME, 0, e);
        SpawnDecorParticleEffect(e);
        PlayEntityPositionSound(e, FX_PICKUP_GLIDEY);
    }
}
s32 DecorEntityCollisionHandler(Pickup *e, u16 ev, s32 arg, Entity *from) {
    return e->OnEvent(ev, arg, from);
}
s32 DecorEntityCollisionHandlerExt(Pickup *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return result;
}
void DecorEntityDestroyWithParticles(Entity *e) {
    g_pGameState->Send(EV_GAME, 0, e);
    SpawnDecorParticleEffect(e);
}
}

extern "C" u32 D_8009B228;

struct SpawnInfo { u8 p00[8]; s16 x, y; };

/* A pickup that can follow a path. */
struct PathPickup : Entity {
    SpawnInfo *info;                        /* 100 */
    u8 p104[0x1C];
    void InitPath(SpawnInfo *i, s32 flag) asm("InitPathFollowingDecorEntity");
    void Update() asm("EntityUpdateCallback");
    PathPickup(u32 sprite, SpawnInfo *i, s32 flag) : Entity(sprite, 0x3DE, i->x, i->y, flag) { InitPath(i, 0); }
    PathPickup(u32 *sprites, SpawnInfo *i) : Entity(sprites, 0x3DE, i->x, i->y) { InitPath(i, 0); }
};

struct Hamster : PathPickup {
    u8 timer;                               /* 120 */
    void Tick() asm("CollectibleHamsterTickCallback");
    void SetRandomTimer() asm("DecorSetRandomTimer");
    Hamster(SpawnInfo *i);
};
Hamster::Hamster(SpawnInfo *i) : PathPickup(&D_8009B228, i) {
    SetTick((TickFn)&Hamster::Tick);
    EntitySetState(this, (TickFn)&Hamster::SetRandomTimer);
    timer = (rand() & 0x3F) + 8;
}

struct PhartHead : PathPickup {
    PathPickup *second;                     /* 120 */
    void Tick() asm("CollectiblePhartHeadTickCallback");
    PhartHead(SpawnInfo *i);
};
PhartHead::PhartHead(SpawnInfo *i) : PathPickup(SPR_PREFIX_FARTHEAD, i, 0) {
    SetTick((TickFn)&PhartHead::Tick);
    ctx->SetColour(0x20, 0x60, 0x30);
    ctx->SetBlend(3);
    second = new PathPickup(SPR_PREFIX_ONE_UP, info, 0);
    second->x = x - 8;
    second->y = y - 0x10;
    second->pF6 = 0;
    second->SetTick((TickFn)&PathPickup::Update);
    second->ctx->Setup(0, 0x20, 0x60, 0x30, 0x3E0);
    AddEntityToSortedRenderList(g_pGameState, second);
}

extern "C" { u8 EntityApplyMovementCallbacks(Entity *e, s16 x, s16 y); extern u32 D_8009B214[]; }

/* Stands on the ground, and is already reached if the player last restarted here. */
struct CheckpointFlag : PathPickup {
    u8 reached, p121;                       /* 120 */
    void Tick() asm("CheckpointSwampTickCallback");
    void Reached() asm("CheckpointFlagState_Checked");
    void Waiting() asm("CheckpointFlagState_Unchecked");
    CheckpointFlag(SpawnInfo *i);
};
CheckpointFlag::CheckpointFlag(SpawnInfo *i) : PathPickup(D_8009B214, i) {
    mask = 0;
    x = Unscale(info->x + 8, scaleX);
    y = Unscale(info->y + 0x10, scaleY);
    SetTick((TickFn)&CheckpointFlag::Tick);
    u8 t = EntityApplyMovementCallbacks(this, x, y + 2);
    if (t != 0 && t < 0x3C) {
        s16 wy = ToWorldY(y + 2);
        y = Unscale((wy | 0xF) - GetSlopeHeightAtSubpixel(g_pGameState, t, WorldX()), scaleY);
        if (scaleX == 0xC000 && ((y & 3) == 1 || (y & 3) == 2)) y++;
    }
    Point at = g_pGameState->spawnPoint;
    reached = at.x == ToWorldX(x) && at.y == ToWorldY(y);
    p121 = 1;
    if (reached) EntitySetState(this, (TickFn)&CheckpointFlag::Reached);
    else EntitySetState(this, (TickFn)&CheckpointFlag::Waiting);
}
