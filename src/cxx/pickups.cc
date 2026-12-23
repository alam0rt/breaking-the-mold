/*
 * Setting up the hamster, the Phart Head and the checkpoint flag.
 *
 * @const DecorPlaySoundAndAnimate D_800A59D8
 * @const DecorSetRandomTimer D_800A59C8
 * @symbol __6EntityUisssUc             InitEntitySprite
 * @symbol __6EntityPUisss              InitEntityWithSprite
 * @symbol _vt.6Pickup                  D_80010870
 * @symbol _vt.7Hamster                 D_80010690
 * @symbol __7HamsterP8SpawnDef         InitHamsterCollectible
 * @symbol _vt.9PhartHead               D_80010770
 * @symbol __9PhartHeadP8SpawnDef       InitPhartHeadCollectible
 * @symbol _._6Entity                   DestroyEntityAndFreeMemory
 * @symbol _vt.14CheckpointFlag         D_800107D0
 * @symbol __14CheckpointFlagP8SpawnDef InitCheckpointFlag
 * @const CheckpointFlagState_Checked D_800A59A8
 * @const CheckpointFlagState_Unchecked D_800A59B0
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "pickup.hh"

extern "C" {
void CollectibleYellowBirdTickCallback(YellowBird *e) {
    e->Pickup::Tick();
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        g_pPlayerState->powerups |= 2;
        g_pGameState->Send(EV_GAME, 0, e);
        e->Sparkle();
        PlayEntityPositionSound(e, FX_PICKUP_GLIDEY);
    }
}
s32 DecorEntityCollisionHandler(PresentBall *e, u16 ev, s32 arg, Entity *from) {
    return e->BurstEvent(ev, arg, from);
}
s32 DecorEntityCollisionHandlerExt(PresentBall *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->BurstEvent(ev, arg, from);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return result;
}
void DecorEntityDestroyWithParticles(PresentBall *e) {
    g_pGameState->Send(EV_GAME, 0, e);
    e->Sparkle();
}
}

extern "C" u32 D_8009B228;

inline Pickup::Pickup(SpawnDef *s, u32 image, u8 flag, u8 still) : Entity(image, 0x3DE, s->x, s->y, flag) { Setup(s, still); }
inline Pickup::Pickup(SpawnDef *s, u32 *images, u8 still) : Entity(images, 0x3DE, s->x, s->y) { Setup(s, still); }
Hamster::Hamster(SpawnDef *i) : Pickup(i, &D_8009B228, 0) {
    SetTick((TickFn)&Hamster::Tick);
    EntitySetState(this, (TickFn)&Hamster::Wait);
    timer = (rand() & 0x3F) + 8;
}

PhartHead::PhartHead(SpawnDef *i) : Pickup(i, SPR_PREFIX_FARTHEAD, 0, 0) {
    SetTick((TickFn)&PhartHead::Tick);
    ctx->SetColour(0x20, 0x60, 0x30);
    ctx->SetBlend(3);
    body = new Pickup(spawn, SPR_PREFIX_ONE_UP, 0, 0);
    body->x = x - 8;
    body->y = y - 0x10;
    body->pF6 = 0;
    body->SetTick((TickFn)&Pickup::PlainTick);
    body->ctx->Setup(0, 0x20, 0x60, 0x30, 0x3E0);
    AddEntityToSortedRenderList(g_pGameState, body);
}

extern "C" { u8 EntityApplyMovementCallbacks(Entity *e, s16 x, s16 y); extern u32 D_8009B214[]; }

CheckpointFlag::CheckpointFlag(SpawnDef *i) : Pickup(i, D_8009B214, 0) {
    mask = 0;
    x = Unscale(spawn->x + 8, scaleX);
    y = Unscale(spawn->y + 0x10, scaleY);
    SetTick((TickFn)&CheckpointFlag::Tick);
    u8 t = EntityApplyMovementCallbacks(this, x, y + 2);
    if (t != 0 && t < 0x3C) {
        s16 wy = ToWorldY(y + 2);
        y = Unscale((wy | 0xF) - GetSlopeHeightAtSubpixel(g_pGameState, t, WorldX()), scaleY);
        if (scaleX == 0xC000 && ((y & 3) == 1 || (y & 3) == 2)) y++;
    }
    Point at = g_pGameState->spawnPoint;
    reached = at.x == ToWorldX(x) && at.y == ToWorldY(y);
    armed = 1;
    if (reached) EntitySetState(this, (TickFn)&CheckpointFlag::Checked);
    else EntitySetState(this, (TickFn)&CheckpointFlag::Unchecked);
}
