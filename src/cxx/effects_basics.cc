/*
 * The effects' simpler ticks and event handlers, some constructors, and their
 * destructors.
 *
 * @symbol _._6Entity              DestroyEntityAndFreeMemory
 * @symbol _._10WithSprite         FreeWithCallback
 * @symbol _._13SpriteContext      FreeTextureResource
 * @symbol _vt.10EntityBase        D_80010BC8
 * @symbol _vt.10MenuSprite        D_80010B78
 * @symbol _._10MenuSprite         DestroyEntityWithData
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
 * @symbol _vt.5Burst              D_80010BA8
 * @symbol _._5Burst               EntityDestroyCallback_Vt80010BA8
 * @symbol _._6Burst1              EntityDestroyCallback_Vt80010BA8_80038510
 * @symbol _._6Burst2              EntityDestroyCallback_Vt80010BA8_80038904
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
#include "Game/entity_events.h"

extern "C" {
void FlushDepthBuckets(GameState *gs);
u8 IsEntityOutsideSpawnBounds(Entity *e);
u8 IsEntityOffScreenY(Placed *e);
void EntityTimerTickAndNotify(Entity *e);
void UpdateEntityRender(Entity *e);
void UploadEntityTextureIfDirty(Entity *e);
}

static inline s32 CamY() { return g_pGameState->camY; }
struct PlainObject : Drawable { PlainObject(s16 z) asm("InitBasicEntityWithVtable"); };

/* A one-shot sprite, gone when its animation or its timer ends. */
struct Burst : Entity { u16 left; u8 done, p103[5], raiseIn; ~Burst(); }; /* 100, 102, 108 */
extern "C" s32 DecorHandleCallback(Burst *e, u16 ev) {
    if (ev == EVT_ANIM_END && !e->left) e->done = 1;
    return 0;
}

struct MenuSprite : EntityBase { void *data; ~MenuSprite(); }; /* 1C */
MenuSprite::~MenuSprite() { FreeFromHeap(g_pBlbHeapBase, data, 0, 0); }

struct MultiPartEntity : Entity { u8 p100[8], released, p109[15]; Drawable *overlay; }; /* 108, 118 */
extern "C" {
void EntityRenderCallbackUpdateScreenPos(MultiPartEntity *e) {
    UpdateEntityRender(e);
    e->overlay->d00 = e->x - g_pGameState->CamX();
    e->overlay->d02 = e->y - CamY();
}
s32 MultiPartEntityMessageHandler(MultiPartEntity *e, u16 ev) {
    switch (ev) {
    case EVT_TOKEN_RELEASE:
        e->released = 1;
        break;
    case EVT_LEVEL_EXIT_TELEPORT:
        e->ctx->visible = 0;
        break;
    case EVT_ATTACH_TO_ENTITY:
        e->ctx->visible = 1;
        break;
    }
    return 0;
}
}

/* Strips of quads along a path. */
struct Rope : SpriteContext {
    void *quads[2]; s16 backX, backY; void *lengths; s32 p4C, p50; void *points; s16 count; u8 step, kind, measure, lit; /* 3C, 44, 48, 54, 58 */
    virtual ~Rope();
};
Rope::~Rope() {
    FreeFromHeap(g_pBlbHeapBase, quads[0], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, quads[1], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, lengths, 0, 0);
}
struct Ribbon : SpriteContext {
    void *quads[2]; s16 backX, backY; s32 p48, p4C; void *points; s16 count; u8 step, kind, plain; /* 3C, 44, 50, 54 */
    virtual ~Ribbon();
};
Ribbon::~Ribbon() {
    FreeFromHeap(g_pBlbHeapBase, quads[0], 0, 0);
    FreeFromHeap(g_pBlbHeapBase, quads[1], 0, 0);
}
/* Goes just behind a rope and draws everything queued up to there. */
struct RopeBack : PlainObject { RopeBack(s16 z); virtual void Draw(); };
RopeBack::RopeBack(s16 z) : PlainObject(z) { }
extern "C" void FlushDepthBucketsGlobal(void) { FlushDepthBuckets(g_pGameState); }

struct PathDef { u8 p00[0x3C]; s32 shown; };
struct PathEntity : Entity {
    PathDef *def; RopeBack *back; u8 hasBack, gone; /* 100, 104, 108 */
    ~PathEntity();
};
PathEntity::~PathEntity() {
    if (back) {
        RemoveFromRenderList(g_pGameState, back);
        FreeFromHeap(g_pBlbHeapBase, back, 0, 0);
    }
}
extern "C" {
void EntityTickWithSpawnBoundsCheck(PathEntity *e) {
    EntityUpdateCallback(e);
    if (IsEntityOutsideSpawnBounds(e)) {
        e->def->shown = 0;
        e->def = 0;
        e->ctx->visible = 0;
        e->gone = 1;
    }
}
void EntityTick_UploadTextureWithCallback(PathEntity *e) {
    UploadEntityTextureIfDirty(e);
    if (e->gone) g_pGameState->Send(EVT_GAME_NOTIFY, 0, e);
}
}

/* A colour over the whole screen. */
struct Shade : PlainObject {
    u8 p10[0x30], r, g, b, kind;            /* 40 */
    void SetColour(u8 red, u8 green, u8 blue) { r = red; g = green; b = blue; }
    Shade(u8 red, u8 green, u8 blue, u8 k, s16 z);
    virtual void Draw();
};
Shade::Shade(u8 red, u8 green, u8 blue, u8 k, s16 z) : PlainObject(z) {
    r = red;
    g = green;
    b = blue;
    kind = k;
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
    if (ev == EVT_ANIM_END) {
        strip->visible = 0;
        done = 1;
    }
    return 0;
}
extern "C" void DispatchGsEventOnFlag34(Splash *e) { if (e->done) g_pGameState->Send(EVT_GAME_NOTIFY, (s32)e->strip, (Entity *)e); }
extern "C" void DebrisParticleTickCallback(Entity *e) {
    EntityUpdateCallback(e);
    if (IsEntityOffScreenY(e)) g_pGameState->Send(EVT_GAME_NOTIFY, 0, e);
}

struct WithSprite : Placed { ~WithSprite(); };
struct TileSet : WithSprite { s32 p78; u8 done; ~TileSet(); }; /* 7C */
struct Afterimage : WithSprite {
    Entity *owner; u32 image; u8 life, solid, frame, p83, colour[3], p87; /* 78, 7C, 80 .. 84 */
    Afterimage(Entity *of);
    ~Afterimage();
};
extern "C" {
void EntityDespawnIfFlagSet(TileSet *e) { if (e->done) g_pGameState->Send(EVT_GAME_NOTIFY, 0, (Entity *)e); }
void EntityTimerDespawnCallback(Afterimage *e) { if (e->life && --e->life == 0) g_pGameState->Send(EVT_GAME_NOTIFY, 0, (Entity *)e); }
}
struct Ghost : Afterimage {
    void Tick() asm("EntityFadeOutTickCallback");
    Ghost(Entity *of);
    ~Ghost();
};

/* A ring of light that spreads out. */
struct Ripple : PlainObject {
    u8 p10[0x390]; s16 radius, speed, growth; u8 seed, moving; /* 3A0, 3A6 */
    Ripple(u8 size);
    virtual void Draw();
};
Ripple::Ripple(u8 size) : PlainObject(0x3CA) {
    moving = 0;
    radius = size;
    speed = size;
    growth = size;
    seed = g_pGameState->frame;
}
struct SmokeRing : EntityBase { s32 p1C; Ripple *ring; s16 x, y; u8 life, done; ~SmokeRing(); }; /* 20, 24, 28 */
SmokeRing::~SmokeRing() {
    RemoveFromRenderList(g_pGameState, ring);
    FreeFromHeap(g_pBlbHeapBase, ring, 0, 0);
}
extern "C" {
void CountdownTimerTickCallback(SmokeRing *e) {
    if (--e->life == 0) {
        e->done = 1;
        e->ring->visible = 0;
    }
}
void RippleEffectRenderCallback(SmokeRing *e) {
    e->ring->d00 = e->x - g_pGameState->CamX();
    e->ring->d02 = e->y - CamY();
    e->ring->moving = 1;
}
void ExpiredEntityDespawnEvent(SmokeRing *e) { if (e->done) g_pGameState->Send(EVT_GAME_NOTIFY, 1, (Entity *)e); }
}

struct Beam : PlainObject { u8 p10[0x80]; s16 angle; Beam(); virtual void Draw(); }; /* 90 */
Beam::Beam() : PlainObject(3000) { }
struct EnemaTrail : EntityBase { s16 spin; u8 done; Beam *beam; s16 x, y, angle, life; ~EnemaTrail(); }; /* 1C, 1E, 20, 24 */
EnemaTrail::~EnemaTrail() {
    RemoveFromRenderList(g_pGameState, beam);
    FreeFromHeap(g_pBlbHeapBase, beam, 0, 0);
}
extern "C" {
void BeamEffectTickWithRotation(EnemaTrail *e) {
    e->angle += e->spin;
    if (--e->life == 0) {
        e->beam->visible = 0;
        e->done = 1;
    }
}
void BeamEffectRenderCallback(EnemaTrail *e) {
    e->beam->d00 = e->x - g_pGameState->CamX();
    e->beam->d02 = e->y - CamY();
    e->beam->angle = e->angle;
}
void BeamEffectDespawnEvent(EnemaTrail *e) { if (e->done) g_pGameState->Send(EVT_GAME_NOTIFY, 1, (Entity *)e); }
}

struct EnemaFade : EntityBase { Shade *shade; s16 life, level; u8 done; ~EnemaFade(); }; /* 1C, 20, 24 */
EnemaFade::~EnemaFade() {
    RemoveFromRenderList(g_pGameState, shade);
    FreeFromHeap(g_pBlbHeapBase, shade, 0, 0);
}
extern "C" {
void FadeAndExpireEntityTick(EnemaFade *e) {
    if (--e->life < 30) {
        e->level -= 8;
        if (e->level < 0) e->level = 0;
        e->shade->SetColour(e->level, e->level, e->level);
    }
    if (e->life == 0) {
        e->shade->visible = 0;
        e->done = 1;
    }
}
void FadeExpireEntityDespawnEvent(EnemaFade *e) { if (e->done) g_pGameState->Send(EVT_GAME_NOTIFY, 1, (Entity *)e); }
s32 HandleCollisionEvent0x1018(EnemaFade *e, u16 ev) {
    if (ev == EVT_WORLD_FREEZE) e->done = 1;
    return 0;
}
void ZOrderChangeAndTimerTick(Burst *e) {
    if (e->raiseIn && --e->raiseIn == 0) ChangeRenderZOrder(g_pGameState, e->ctx, 0x3D4);
    EntityTimerTickAndNotify(e);
}
}

struct FadeDown : EntityBase { Shade *shade; s16 p20, level; ~FadeDown(); }; /* 1C, 22 */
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
Burst::~Burst() { }
struct Burst1 : Burst { ~Burst1(); };
Burst1::~Burst1() { }
extern "C" {
void SetEffectWord90(Beam *b, s16 angle) { b->angle = angle; }
void SetRippleExpandPhase(Ripple *r, u8 on) { r->moving = on; }
}
Afterimage::~Afterimage() { }
Ghost::~Ghost() { }
struct Spark : Afterimage { ~Spark(); };
Spark::~Spark() { }
TileSet::~TileSet() { }
struct Chunk : Entity { ~Chunk(); };
Chunk::~Chunk() { }
struct Shrapnel : Entity { ~Shrapnel(); };
Shrapnel::~Shrapnel() { }
Splash::~Splash() { }
struct Star : Drawable { u8 p10[0x1D0], size, p1E1[6], moving; }; /* 1E0, 1E7 */
extern "C" {
void SetColoredOverlayRGB(Shade *s, u8 r, u8 g, u8 b) { s->SetColour(r, g, b); }
void SetEffectByte58Value58(Ribbon *r, u8 on) { r->plain = on; }
void SetEntityHitboxHeight(Ribbon *r, s16 y) { r->backY = y; }
void SetEntityHitboxWidth(Ribbon *r, s16 x) { r->backX = x; }
void SetEffectByte58Value5D(Rope *r, u8 on) { r->lit = on; }
void SetEntityHitboxHeight_80038870(Rope *r, s16 y) { r->backY = y; }
void SetEntityHitboxWidth_80038878(Rope *r, s16 x) { r->backX = x; }
void SetLargeEffectValue1E7(Star *s, u8 on) { s->moving = on; }
void ArmLargeEffectValue1E0(Star *s) { s->size = 0x20; }
}
struct SignTop : Entity { ~SignTop(); };
SignTop::~SignTop() { }
extern "C" void *GetEntityRenderMarker_800388F8(MenuSprite *e) { return e->data; }
struct Burst2 : Burst { ~Burst2(); };
Burst2::~Burst2() { }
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
