/*
 * The effects' simpler ticks and event handlers, some constructors, and their
 * destructors.
 *
 * @symbol _._6Entity              DestroyEntityAndFreeMemory
 * @symbol _._6Placed              FreeWithCallback
 * @symbol _._13SpriteContext      FreeTextureResource
 * @symbol _vt.10EntityBase        D_80010BC8
 * @symbol _vt.10FrameDrift        D_80010B78
 * @symbol _._10FrameDrift         DestroyEntityWithData
 * @symbol _vt.4Rope               D_80010B00
 * @symbol _._4Rope                DestroyPathFollowEntity
 * @symbol _vt.6Ribbon             D_80010AE8
 * @symbol _._6Ribbon              EntityDestructor_WithTextureAndMemory
 * @symbol _vt.8RopeBack           D_80010AD8
 * @symbol __8RopeBacks            InitEntityWithCallbackVtable
 * @symbol _vt.10PathEntity        D_80010AB8
 * @symbol _._10PathEntity         DestroyCompoundEntity
 * @symbol _vt.5Shade              D_80010AA8
 * @symbol __5ShadeUcUcUcUcs       InitColoredOverlayEntity
 * @symbol __12OverlayShapePUisssUc InitLayerScrollContext
 * @symbol _._12OverlayShape       FreeResourceType4
 * @symbol _vt.6Splash             D_80010A88
 * @symbol __6SplashPUiG5PointsUc  InitScrollingLayerEntity
 * @symbol _._6Splash              EntityDestroyResourceType4
 * @symbol __10AfterimageP6Entity  CreatePlayerParticleEntity
 * @symbol _vt.10Afterimage        D_800109F0
 * @symbol _._10Afterimage         EntityDestroyWithFreeCallback1
 * @symbol _vt.5Ghost              D_800109D0
 * @symbol __5GhostP6Entity        InitPlayerDeathParticle
 * @symbol _._5Ghost               EntityDestroyWithFreeCallback2
 * @symbol _._5Spark               EntityDestroyWithFreeCallback3
 * @symbol _vt.6Ripple             D_800109A0
 * @symbol __6RippleUc             InitRippleExpandEffect
 * @symbol _vt.9SmokeRing          D_80010980
 * @symbol _._9SmokeRing           DestroyRippleExpandEffect
 * @symbol _vt.4Beam               D_80010970
 * @symbol __4Beam                 InitMenuItemEntity
 * @symbol _vt.10EnemaTrail        D_80010950
 * @symbol _._10EnemaTrail         DestroySpotlightBeamEffect
 * @symbol _vt.9EnemaFade          D_80010910
 * @symbol _._9EnemaFade           DestroyOscillatingScaleEntity
 * @symbol _vt.8FadeDown           D_800108D0
 * @symbol _._8FadeDown            DestroyTimedFadeEntity
 * @symbol _vt.8Particle           D_80010BA8
 * @symbol _._10EnemaShock         EntityDestroyCallback_Vt80010BA8
 * @symbol _._4Ring                EntityDestroyCallback_Vt80010BA8_80038510
 * @symbol _._8Particle            EntityDestroyCallback_Vt80010BA8_80038904
 * @symbol _vt.7TileSet            D_80010A10
 * @symbol _._7TileSet             EntityDestroyWithFreeCallback4
 * @symbol _vt.5Chunk              D_80010A48
 * @symbol _._5Chunk               EntityDestroyCallback_Vt80010A48
 * @symbol _vt.8Shrapnel           D_80010A68
 * @symbol _._8Shrapnel            DestroyShrapnel
 * @symbol _vt.7SignTop            D_80010B28
 * @symbol _._7SignTop             EntityDestroyCallback_Vt80010B28
 * @symbol _vt.5Plain              D_80010BC8
 * @symbol _._5Plain               EntityDestroyCallback_Vt80010BC8
 * @symbol __dl__5PlainPvUi        FreeEntityNoTeardown_800389ac
 */
#include "game.hh"
#include "events.hh"
#include "effects.hh"

extern "C" {
void FlushDepthBuckets(GameState *gs);
u8 IsEntityOffScreenY(Placed *e);
void EntityTimerTickAndNotify(Entity *e);
void UpdateEntityRender(Entity *e);
void UploadEntityTextureIfDirty(Entity *e);
}

static inline s32 CamY() { return g_pGameState->camY; }

extern "C" s32 DecorHandleCallback(Particle *e, u16 ev) {
    if (ev == EV_ANIM_END && !e->left) e->done = 1;
    return 0;
}

FrameDrift::~FrameDrift() { FreeFromHeap(g_pBlbHeapBase, effect, 0, 0); }

extern "C" {
void EntityRenderCallbackUpdateScreenPos(PasswordSign *e) {
    UpdateEntityRender(e);
    e->overlay->drawX = e->x - g_pGameState->CamX();
    e->overlay->drawY = e->y - CamY();
}
s32 MultiPartEntityMessageHandler(SignTop *e, u16 ev) {
    switch (ev) {
    case EV_GONE:
        e->gone = 1;
        break;
    case EV_DISAPPEAR:
        e->ctx->visible = 0;
        break;
    case EV_APPEAR:
        e->ctx->visible = 1;
        break;
    }
    return 0;
}
}

Rope::~Rope() {
    FreeFromHeap(g_pBlbHeapBase, quads[0], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, quads[1], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, lengths, 0, 0);
}
Ribbon::~Ribbon() {
    FreeFromHeap(g_pBlbHeapBase, quads[0], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, quads[1], 0, 0);
}
RopeBack::RopeBack(s16 z) : PlainObject(z) { }
extern "C" void FlushDepthBucketsGlobal(void) { FlushDepthBuckets(g_pGameState); }

PathEntity::~PathEntity() {
    if (back) {
        RemoveFromRenderList(g_pGameState, back);
        FreeFromHeap(g_pBlbHeapBase, back, 0, 0);
    }
}
extern "C" {
void EntityTickWithSpawnBoundsCheck(PathEntity *e) {
    EntityUpdateCallback(e);
    if (e->Outside()) {
        e->def->shown = 0;
        e->def = 0;
        e->ctx->visible = 0;
        e->gone = 1;
    }
}
void EntityTick_UploadTextureWithCallback(PathEntity *e) {
    UploadEntityTextureIfDirty(e);
    if (e->gone) g_pGameState->Send(EV_GAME, 0, e);
}
}

Shade::Shade(u8 red, u8 green, u8 blue, u8 k, s16 z) : PlainObject(z) {
    SetColour(red, green, blue);
    blend = k;
}

/* game.hh's LayerSprite, from the inside. */
struct OverlayShape : EntityBase {
    s32 p1C; Drawable *strip; u8 p24[0x10]; /* 20 */
    OverlayShape(u32 *sprites, s16 z, s16 x, s16 y, u8 flag);
    ~OverlayShape();
};
struct Splash : OverlayShape {
    u8 done;                                /* 34 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("OverlayEntityCallback");
    Splash(u32 *sprites, Point pos, s16 z, u8 flag);
    ~Splash();
};
Splash::Splash(u32 *sprites, Point pos, s16 z, u8 flag) : OverlayShape(sprites, z, pos.x, pos.y, flag) {
    allocSize = 1100;
    SetEvent((EventFn)&Splash::OnEvent);
    done = 0;
}
s32 Splash::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) {
        strip->visible = 0;
        done = 1;
    }
    return 0;
}
extern "C" void DispatchGsEventOnFlag34(Splash *e) { if (e->done) g_pGameState->Send(EV_GAME, (s32)e->strip, (Entity *)e); }
extern "C" void DebrisParticleTickCallback(Entity *e) {
    EntityUpdateCallback(e);
    if (IsEntityOffScreenY(e)) g_pGameState->Send(EV_GAME, 0, e);
}

extern "C" {
void EntityDespawnIfFlagSet(TileSet *e) { if (e->gone) g_pGameState->Send(EV_GAME, 0, (Entity *)e); }
void EntityTimerDespawnCallback(Afterimage *e) { if (e->life && --e->life == 0) g_pGameState->Send(EV_GAME, 0, (Entity *)e); }
}

Ripple::Ripple(u8 size) : PlainObject(0x3CA) {
    moving = 0;
    radius = size;
    speed = size;
    growth = size;
    seed = g_pGameState->frame;
}
SmokeRing::~SmokeRing() {
    RemoveFromRenderList(g_pGameState, ring);
    FreeFromHeap(g_pBlbHeapBase, ring, 0, 0);
}
extern "C" {
void CountdownTimerTickCallback(SmokeRing *e) {
    if (--e->left == 0) {
        e->done = 1;
        e->ring->visible = 0;
    }
}
void RippleEffectRenderCallback(SmokeRing *e) {
    e->ring->drawX = e->at.x - g_pGameState->CamX();
    e->ring->drawY = e->at.y - CamY();
    e->ring->moving = 1;
}
void ExpiredEntityDespawnEvent(SmokeRing *e) { if (e->done) g_pGameState->Send(EV_GAME, 1, (Entity *)e); }
}

Beam::Beam() : PlainObject(3000) { }
EnemaTrail::~EnemaTrail() {
    RemoveFromRenderList(g_pGameState, beam);
    FreeFromHeap(g_pBlbHeapBase, beam, 0, 0);
}
extern "C" {
void BeamEffectTickWithRotation(EnemaTrail *e) {
    e->angle += e->spin;
    if (--e->left == 0) {
        e->beam->visible = 0;
        e->done = 1;
    }
}
void BeamEffectRenderCallback(EnemaTrail *e) {
    e->beam->drawX = e->at.x - g_pGameState->CamX();
    e->beam->drawY = e->at.y - CamY();
    e->beam->angle = e->angle;
}
void BeamEffectDespawnEvent(EnemaTrail *e) { if (e->done) g_pGameState->Send(EV_GAME, 1, (Entity *)e); }
}

EnemaFade::~EnemaFade() {
    RemoveFromRenderList(g_pGameState, shade);
    FreeFromHeap(g_pBlbHeapBase, shade, 0, 0);
}
extern "C" {
void FadeAndExpireEntityTick(EnemaFade *e) {
    if (--e->left < 30) {
        e->level -= 8;
        if (e->level < 0) e->level = 0;
        e->shade->SetColour(e->level, e->level, e->level);
    }
    if (e->left == 0) {
        e->shade->visible = 0;
        e->done = 1;
    }
}
void FadeExpireEntityDespawnEvent(EnemaFade *e) { if (e->done) g_pGameState->Send(EV_GAME, 1, (Entity *)e); }
s32 HandleCollisionEvent0x1018(EnemaFade *e, u16 ev) {
    if (ev == EV_ENEMA) e->done = 1;
    return 0;
}
void ZOrderChangeAndTimerTick(EnemaShock *e) {
    if (e->raiseIn && --e->raiseIn == 0) ChangeRenderZOrder(g_pGameState, e->ctx, 0x3D4);
    EntityTimerTickAndNotify(e);
}
}

FadeDown::~FadeDown() {
    RemoveFromRenderList(g_pGameState, shade);
    FreeFromHeap(g_pBlbHeapBase, shade, 0, 0);
}
extern "C" void EntityFadeInTickCallback(FadeDown *e) {
    e->level += 8;
    if (e->level >= 0x100) e->level = 0xFF;
    e->shade->SetColour(e->level, e->level, e->level);
}

/* Destructors with nothing of their own to do, and setters. */
Particle::~Particle() { }
EnemaShock::~EnemaShock() { }
Ring::~Ring() { }
extern "C" {
void SetEffectWord90(Beam *b, s16 angle) { b->angle = angle; }
void SetRippleExpandPhase(Ripple *r, u8 on) { r->moving = on; }
}
Afterimage::~Afterimage() { }
Ghost::~Ghost() { }
Spark::~Spark() { }
TileSet::~TileSet() { }
Chunk::~Chunk() { }
Shrapnel::~Shrapnel() { }
Splash::~Splash() { }
extern "C" {
void SetColoredOverlayRGB(Shade *s, u8 r, u8 g, u8 b) { s->SetColour(r, g, b); }
void SetEffectByte58Value58(Ribbon *r, u8 on) { r->lit = on; }
void SetEntityHitboxHeight(Ribbon *r, s16 y) { r->backY = y; }
void SetEntityHitboxWidth(Ribbon *r, s16 x) { r->backX = x; }
void SetEffectByte58Value5D(Rope *r, u8 on) { r->lit = on; }
void SetEntityHitboxHeight_80038870(Rope *r, s16 y) { r->backY = y; }
void SetEntityHitboxWidth_80038878(Rope *r, s16 x) { r->backX = x; }
void SetLargeEffectValue1E7(Star *s, u8 on) { s->moving = on; }
void ArmLargeEffectValue1E0(Star *s) { s->size = 0x20; }
}
SignTop::~SignTop() { }
extern "C" void *GetEntityRenderMarker_800388F8(FrameDrift *e) { return e->effect; }
extern "C" void NopStub_80038968(void) { }
extern "C" void NopStub_80038970(void) { }

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
