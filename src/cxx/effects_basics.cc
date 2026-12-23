/*
 * The effects' simpler ticks and event handlers, some constructors, and their
 * destructors.
 *
 * @symbol _._6Entity               DestroyEntityAndFreeMemory
 * @symbol _._6Placed               FreeWithCallback
 * @symbol _._13SpriteContext       FreeTextureResource
 * @symbol _vt.10EntityBase         D_80010BC8
 * @symbol _vt.10FrameDrift         D_80010B78
 * @symbol _._10FrameDrift          DestroyEntityWithData
 * @symbol _vt.4Rope                D_80010B00
 * @symbol _._4Rope                 DestroyPathFollowEntity
 * @symbol _vt.6Ribbon              D_80010AE8
 * @symbol _._6Ribbon               EntityDestructor_WithTextureAndMemory
 * @symbol _vt.8RopeBack            D_80010AD8
 * @symbol __8RopeBacks             InitEntityWithCallbackVtable
 * @symbol _vt.10PathEntity         D_80010AB8
 * @symbol _._10PathEntity          DestroyCompoundEntity
 * @symbol _vt.5Shade               D_80010AA8
 * @symbol __5ShadeUcUcUcUcs        InitColoredOverlayEntity
 * @symbol __12OverlayShapePUisssUc InitLayerScrollContext
 * @symbol _._12OverlayShape        FreeResourceType4
 * @symbol _vt.6Splash              D_80010A88
 * @symbol __6SplashPUiG5PointsUc   InitScrollingLayerEntity
 * @symbol _._6Splash               EntityDestroyResourceType4
 * @symbol __10AfterimageP6Entity   CreatePlayerParticleEntity
 * @symbol _vt.10Afterimage         D_800109F0
 * @symbol _._10Afterimage          EntityDestroyWithFreeCallback1
 * @symbol _vt.5Ghost               D_800109D0
 * @symbol __5GhostP6Entity         InitPlayerDeathParticle
 * @symbol _._5Ghost                EntityDestroyWithFreeCallback2
 * @symbol _._5Spark                EntityDestroyWithFreeCallback3
 * @symbol _vt.6Ripple              D_800109A0
 * @symbol __6RippleUc              InitRippleExpandEffect
 * @symbol _vt.9SmokeRing           D_80010980
 * @symbol _._9SmokeRing            DestroyRippleExpandEffect
 * @symbol _vt.4Beam                D_80010970
 * @symbol __4Beam                  InitMenuItemEntity
 * @symbol _vt.10EnemaTrail         D_80010950
 * @symbol _._10EnemaTrail          DestroySpotlightBeamEffect
 * @symbol _vt.9EnemaFade           D_80010910
 * @symbol _._9EnemaFade            DestroyOscillatingScaleEntity
 * @symbol _vt.8FadeDown            D_800108D0
 * @symbol _._8FadeDown             DestroyTimedFadeEntity
 * @symbol _vt.8Particle            D_80010BA8
 * @symbol _._10EnemaShock          EntityDestroyCallback_Vt80010BA8
 * @symbol _._4Ring                 EntityDestroyCallback_Vt80010BA8_80038510
 * @symbol _._8Particle             EntityDestroyCallback_Vt80010BA8_80038904
 * @symbol _vt.7TileSet             D_80010A10
 * @symbol _._7TileSet              EntityDestroyWithFreeCallback4
 * @symbol _vt.5Chunk               D_80010A48
 * @symbol _._5Chunk                EntityDestroyCallback_Vt80010A48
 * @symbol _vt.8Shrapnel            D_80010A68
 * @symbol _._8Shrapnel             DestroyShrapnel
 * @symbol _vt.7SignTop             D_80010B28
 * @symbol _._7SignTop              EntityDestroyCallback_Vt80010B28
 * @symbol _vt.5Plain               D_80010BC8
 * @symbol _._5Plain                EntityDestroyCallback_Vt80010BC8
 * @symbol __dl__5PlainPvUi         FreeEntityNoTeardown_800389ac
 */
#include "game.hh"
#include "events.hh"
#include "effects.hh"


s32 Particle::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END && !left) done = 1;
    return 0;
}

FrameDrift::~FrameDrift() { FreeFromHeap(g_pBlbHeapBase, effect, 0, 0); }

void PasswordSign::Place() {
    Entity::Place();
    overlay->drawX = x - g_pGameState->CamX();
    overlay->drawY = y - g_pGameState->CamY();
}
s32 SignTop::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_GONE:
        gone = 1;
        break;
    case EV_DISAPPEAR:
        ctx->visible = 0;
        break;
    case EV_APPEAR:
        ctx->visible = 1;
        break;
    }
    return 0;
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
extern "C" void FlushDepthBucketsGlobal(void) { g_pGameState->DrawPolygons(); }

PathEntity::~PathEntity() {
    if (back) {
        g_pGameState->RemoveDrawing(back);
        FreeFromHeap(g_pBlbHeapBase, back, 0, 0);
    }
}
void PathEntity::Tick() {
    Update();
    if (Outside()) {
        def->shown = 0;
        def = 0;
        ctx->visible = 0;
        gone = 1;
    }
}
void PathEntity::Flush() {
    Entity::Flush();
    if (gone) g_pGameState->Send(EV_REMOVE, 0, this);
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
    void RemoveWhenDone() asm("LayerSprite_RemoveWhenDone");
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
void Splash::RemoveWhenDone() { if (done) g_pGameState->Send(EV_REMOVE, (s32)strip, (Entity *)this); }
extern "C" void DebrisParticleTickCallback(Entity *e) {
    e->Update();
    if (e->IsOffY()) g_pGameState->Send(EV_REMOVE, 0, e);
}

void TileSet::RemoveWhenDone() { if (gone) g_pGameState->Send(EV_REMOVE, 0, (Entity *)this); }
void Afterimage::Tick() { if (life && --life == 0) g_pGameState->Send(EV_REMOVE, 0, (Entity *)this); }

Ripple::Ripple(u8 size) : PlainObject(0x3CA) {
    moving = 0;
    radius = size;
    speed = size;
    growth = size;
    seed = g_pGameState->frame;
}
SmokeRing::~SmokeRing() {
    g_pGameState->RemoveDrawing(ring);
    FreeFromHeap(g_pBlbHeapBase, ring, 0, 0);
}
void SmokeRing::Tick() {
    if (--left == 0) {
        done = 1;
        ring->visible = 0;
    }
}
void SmokeRing::Show() {
    ring->drawX = at.x - g_pGameState->CamX();
    ring->drawY = at.y - g_pGameState->CamY();
    ring->moving = 1;
}
void SmokeRing::RemoveWhenDone() { if (done) g_pGameState->Send(EV_REMOVE, 1, (Entity *)this); }

Beam::Beam() : PlainObject(3000) { }
EnemaTrail::~EnemaTrail() {
    g_pGameState->RemoveDrawing(beam);
    FreeFromHeap(g_pBlbHeapBase, beam, 0, 0);
}
void EnemaTrail::Tick() {
    angle += spin;
    if (--left == 0) {
        beam->visible = 0;
        done = 1;
    }
}
void EnemaTrail::Show() {
    beam->drawX = at.x - g_pGameState->CamX();
    beam->drawY = at.y - g_pGameState->CamY();
    beam->angle = angle;
}
void EnemaTrail::RemoveWhenDone() { if (done) g_pGameState->Send(EV_REMOVE, 1, (Entity *)this); }

EnemaFade::~EnemaFade() {
    g_pGameState->RemoveDrawing(shade);
    FreeFromHeap(g_pBlbHeapBase, shade, 0, 0);
}
void EnemaFade::Tick() {
    if (--left < 30) {
        level -= 8;
        if (level < 0) level = 0;
        shade->SetColour(level, level, level);
    }
    if (left == 0) {
        shade->visible = 0;
        done = 1;
    }
}
void EnemaFade::RemoveWhenDone() { if (done) g_pGameState->Send(EV_REMOVE, 1, (Entity *)this); }
s32 EnemaFade::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ENEMA) done = 1;
    return 0;
}
void EnemaShock::Tick() {
    if (raiseIn && --raiseIn == 0) g_pGameState->ChangeDepth(ctx, 0x3D4);
    Particle::Tick();
}

FadeDown::~FadeDown() {
    g_pGameState->RemoveDrawing(shade);
    FreeFromHeap(g_pBlbHeapBase, shade, 0, 0);
}
void FadeDown::Tick() {
    level += 8;
    if (level >= 0x100) level = 0xFF;
    shade->SetColour(level, level, level);
}

/* Destructors with nothing of their own to do, and setters. */
Particle::~Particle() { }
EnemaShock::~EnemaShock() { }
Ring::~Ring() { }
void Beam::SetAngle(s16 angle) { this->angle = angle; }
void Ripple::SetGrowing(u8 on) { moving = on; }
Afterimage::~Afterimage() { }
Ghost::~Ghost() { }
Spark::~Spark() { }
TileSet::~TileSet() { }
Chunk::~Chunk() { }
Shrapnel::~Shrapnel() { }
Splash::~Splash() { }
void Shade::SetColourTo(u8 r, u8 g, u8 b) { SetColour(r, g, b); }
void Ribbon::SetLit(u8 on) { lit = on; }
void Ribbon::SetBackY(s16 y) { backY = y; }
void Ribbon::SetBackX(s16 x) { backX = x; }
void Rope::SetLit(u8 on) { lit = on; }
void Rope::SetBackY(s16 y) { backY = y; }
void Rope::SetBackX(s16 x) { backX = x; }
void Star::SetMoving(u8 on) { moving = on; }
void Star::Start() { size = 0x20; }
SignTop::~SignTop() { }
void *FrameDrift::Effect() { return effect; }
extern "C" void NopStub_80038968(void) { }
extern "C" void NopStub_80038970(void) { }

#include "plain.hh"
